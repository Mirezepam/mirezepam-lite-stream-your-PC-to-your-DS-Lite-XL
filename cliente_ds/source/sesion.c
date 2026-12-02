#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "pantallas.h"
#include "sesion.h"
#include "teclado.h"
#include "textos.h"
#include "ui.h"
#include "video.h"

// ---------------------------------------------------------- disposicion ----
#define BARRA_H  18                      // barra de estado
#define PAD_Y    (BARRA_H + 2)
#define PAD_H    140
#define RUEDA_W  22                      // franja de la derecha = rueda del raton
#define BOT_Y    (PAD_Y + PAD_H + 4)
#define BOT_H    26
#define STICK_RADIO 36

enum { B_TECLADO, B_ESC, B_MENOS, B_MAS, B_MODO, B_SALIR, N_BOTONES };
static const struct { int x, w; } BOT[N_BOTONES] = {
	{ 1, 44 }, { 47, 42 }, { 91, 30 }, { 123, 30 }, { 155, 68 }, { 225, 30 },
};

#define VK_BACK   0x08
#define VK_RETURN 0x0D
#define VK_ESCAPE 0x1B

// ---------------------------------------------------------------- estado ----
static Conexion *con;
static bool mando;               // modo mando (Xbox) en vez de raton
static bool teclado_abierto, confirmar;
static Teclado tec;
static char estado_pc[64], eco[40];
static int pulsado = -1;          // boton tocado
// tactil
static int zona;                  // 0 nada, 1 trackpad, 2 rueda, 3 boton, 4 teclado, 5 confirmar
static float fx, fy;
static int mov_total, stick_ox, stick_oy, stick_x, stick_y, acc_rueda;
static float acc_x, acc_y;
static u32 t_toque, t_ultimo_tap;
static bool arrastrando, derecho_hecho;
static int botones;               // botones del raton pulsados (1 izq, 2 der)
static u32 ultimas_teclas = 0xffffffff;
static int ultimo_cx, ultimo_cy, ultimo_sx, ultimo_sy;

// ------------------------------------------------------------- envios ----
static void enviar_cmd(int cmd)
{
	u8 m[2] = { M_CMD, (u8)cmd };
	con_enviar(con, m, 2);
}

static void enviar_combo(u8 vk)
{
	u8 m[3] = { M_COMBO, 1, vk };
	con_enviar(con, m, 3);
}

static void enviar_raton(int dx, int dy, int rueda, int bot)
{
	u8 m[7] = { M_RATON, (u8)dx, (u8)(dx >> 8), (u8)dy, (u8)(dy >> 8), (u8)(s8)rueda, (u8)bot };
	con_enviar(con, m, 7);
}

static void cambiar_botones(int b)
{
	botones = b;
	enviar_raton(0, 0, 0, b);
}

static void enviar_config(void)
{
	u8 flags = CFG_AUTO | CFG_RECORTES | CFG_CURSOR | CFG_GATILLOS | (mando ? CFG_MANDO : 0);
	u8 m[8] = { M_CONFIG, 0, 1, (u8)idioma_es(), 60, 15, 0, flags };   // ancho 256 (u16 LE)
	con_enviar(con, m, 8);
}

static void enviar_input(u32 teclas, int cx, int cy, int sx, int sy)
{
	u8 m[18];
	m[0] = M_INPUT;
	memcpy(m + 1, &teclas, 4);
	s16 v[4] = { (s16)cx, (s16)cy, (s16)sx, (s16)sy };
	memcpy(m + 5, v, 8);
	m[13] = 0;                   // tactil absoluto: no (en Lite la pantalla de abajo es siempre el panel)
	memset(m + 14, 0, 4);
	con_enviar(con, m, 18);
}

// --------------------------------------------------------------- dibujo ----
static void dibujar_barra(void)
{
	ui_destino(ABAJO);
	ui_rect(0, 0, ANCHO, BARRA_H, C_AZUL);
	char t[64];
#ifdef PRUEBA_NOMBRE
	ui_recortar(t, sizeof(t), PRUEBA_NOMBRE, 96);           // capturas sin el nombre real del PC
#else
	ui_recortar(t, sizeof(t), con->nombre_host[0] ? con->nombre_host : "PC", 96);
#endif
	ui_capsula(2, 2, 10, 14, 5, C_CIELO, C_BLANCO, C_MARINO, 1);
	ui_texto(16, 1, t, C_BLANCO);
	ui_recortar(t, sizeof(t), estado_pc, ANCHO - 124);
	ui_texto_der(ANCHO - 4, 1, t, C_CELESTE);
	ui_rect(0, BARRA_H, ANCHO, 2, C_AZUL_OSC);
}

static void dibujar_pad(void)
{
	ui_destino(ABAJO);
	ui_rect(0, PAD_Y, ANCHO, PAD_H + 4, C_CELESTE2);
	ui_redondeado(4, PAD_Y + 2, ANCHO - 8, PAD_H - 2, 10, C_GRIS_CLARO);
	ui_redondeado(5, PAD_Y + 3, ANCHO - 10, PAD_H - 4, 9, C_BLANCO);
	if (mando) {
		int cx = (ANCHO - 8) / 2 + 4, cy = PAD_Y + PAD_H / 2;
		int kx = cx, ky = cy;
		if (zona == 1) { kx = stick_ox + stick_x * STICK_RADIO / 140; ky = stick_oy - stick_y * STICK_RADIO / 140; cx = stick_ox; cy = stick_oy; }
		ui_redondeado(cx - STICK_RADIO, cy - STICK_RADIO, STICK_RADIO * 2, STICK_RADIO * 2, STICK_RADIO, C_CELESTE);
		ui_redondeado(kx - 14, ky - 14, 28, 28, 14, zona == 1 ? C_AZUL : C_AZUL_CLARO);
		ui_texto_centrado(5, PAD_Y + PAD_H - 22, ANCHO - 10, 16, tr(T_STICK), C_GRIS);
	} else {
		// franja de la rueda
		int rx = ANCHO - 5 - RUEDA_W;
		ui_rect(rx, PAD_Y + 12, 1, PAD_H - 24, C_CELESTE);
		ui_texto_centrado(rx, PAD_Y + 8, RUEDA_W, 16, "▲", C_GRIS_CLARO);
		ui_texto_centrado(rx, PAD_Y + PAD_H / 2 - 8, RUEDA_W, 16, "≡", C_GRIS_CLARO);
		ui_texto_centrado(rx, PAD_Y + PAD_H - 24, RUEDA_W, 16, "▼", C_GRIS_CLARO);
		ui_parrafo(14, PAD_Y + PAD_H / 2 - 26, rx - 20, tr(T_TRACK), C_GRIS_CLARO, 3, 18, true);
	}
}

static void dibujar_boton(int i, bool p)
{
	static const char *const fijos[N_BOTONES] = { "ABC", "Esc", "−", "+", NULL, "×" };
	const char *txt = fijos[i] ? fijos[i] : (mando ? tr(T_MANDO) : tr(T_RATON));
	u16 fondo = C_BLANCO, tinta = C_AZUL_OSC, borde = C_AZUL_OSC;
	if (i == B_MODO) { fondo = mando ? C_AZUL : C_AZUL_CLARO; tinta = C_BLANCO; borde = C_MARINO; }
	if (i == B_SALIR) { fondo = C_ROJO; tinta = C_BLANCO; borde = C_ROJO_OSC; }
	if (i == B_TECLADO && teclado_abierto) { fondo = C_AZUL; tinta = C_BLANCO; }
	ui_destino(ABAJO);
	ui_rect(BOT[i].x, BOT_Y, BOT[i].w, BOT_H + 2, C_CELESTE2);
	ui_boton(BOT[i].x, BOT_Y, BOT[i].w, BOT_H, txt, fondo, tinta, borde, p);
}

static void dibujar_eco(void)
{
	ui_destino(ABAJO);
	ui_rect(0, PAD_Y, ANCHO, TEC_Y - 4 - PAD_Y, C_CELESTE2);
	ui_redondeado(4, PAD_Y + 4, ANCHO - 70, 22, 8, C_BLANCO);
	const char *v = eco;
	while (ui_ancho_texto(v) > ANCHO - 90) v++;
	while (((u8)*v & 0xC0) == 0x80) v++;
	ui_texto(12, PAD_Y + 7, v, C_TINTA);
	ui_rect(13 + ui_ancho_texto(v), PAD_Y + 9, 2, 13, C_AZUL_CLARO);
	ui_boton(ANCHO - 62, PAD_Y + 4, 58, 22, "×", C_ROJO, C_BLANCO, C_ROJO_OSC, false);
	ui_texto_centrado(0, PAD_Y + 30, ANCHO, 16, idioma_es() ? "Lo que escribes va al PC" : "Typing goes to the PC", C_GRIS);
}

static void dibujar_confirmar(void)
{
	ui_destino(ABAJO);
	ui_redondeado(26, 52, ANCHO - 52, 92, 12, C_MARINO);
	ui_redondeado(28, 54, ANCHO - 56, 88, 11, C_BLANCO);
	ui_parrafo(36, 60, ANCHO - 72, tr(T_SALIR_Q), C_TINTA, 2, 17, true);
	ui_boton(44, 100, 76, 30, tr(T_SI), C_ROJO, C_BLANCO, C_ROJO_OSC, false);
	ui_boton(136, 100, 76, 30, tr(T_NO), C_AZUL, C_BLANCO, C_MARINO, false);
}

static void dibujar_todo(void)
{
	ui_destino(ABAJO);
	ui_rect(0, 0, ANCHO, ALTO, C_CELESTE2);
	dibujar_barra();
	if (teclado_abierto) {
		dibujar_eco();
		teclado_dibujar(&tec);
	} else {
		dibujar_pad();
		for (int i = 0; i < N_BOTONES; i++) dibujar_boton(i, false);
	}
	if (confirmar) dibujar_confirmar();
}

// ---------------------------------------------------------------- tactil ----
static bool en(int x, int y, int bx, int by, int bw, int bh) { return x >= bx && x < bx + bw && y >= by && y < by + bh; }

static int boton_en(int x, int y)
{
	if (y < BOT_Y || y >= BOT_Y + BOT_H + 2) return -1;
	for (int i = 0; i < N_BOTONES; i++) if (x >= BOT[i].x && x < BOT[i].x + BOT[i].w) return i;
	return -1;
}

// devuelve true si hay que salir
static bool pulsar_boton(int i)
{
	switch (i) {
	case B_TECLADO: teclado_abierto = true; teclado_iniciar(&tec, TEC_LETRAS, true); dibujar_todo(); break;
	case B_ESC:     enviar_combo(VK_ESCAPE); break;
	case B_MENOS:   enviar_cmd(CMD_ZOOM_MENOS); break;
	case B_MAS:     enviar_cmd(CMD_ZOOM_MAS); break;
	case B_MODO:
		mando = !mando;
		cfg.mando = mando;
		enviar_cmd(CMD_MODO);        // el PC confirma el modo en su estado (si no hay ViGEm se queda en raton)
		stick_x = stick_y = 0;
		dibujar_pad();
		dibujar_boton(B_MODO, false);
		break;
	case B_SALIR:   confirmar = true; dibujar_confirmar(); break;
	}
	return false;
}

static void eco_anadir(const char *s)
{
	size_t n = strlen(eco), m = strlen(s);
	while (n + m >= sizeof(eco) - 1) {           // quitar del principio (sin partir letras)
		size_t k = 1;
		while (k < n && ((u8)eco[k] & 0xC0) == 0x80) k++;
		memmove(eco, eco + k, n - k + 1);
		n -= k;
	}
	strcat(eco, s);
}

// procesa el tactil; devuelve true si el usuario confirmo salir
static bool tactil(bool toca, int x, int y)
{
	static bool tocaba;
	u32 ahora = reloj_ms();
	bool salir = false;

	if (confirmar) {
		if (!toca && tocaba) {
			if (en(x, y, 44, 98, 76, 34) || zona == 6) salir = true;
			else if (zona == 7) { confirmar = false; dibujar_todo(); }
			zona = 0;
		} else if (toca && !tocaba) {
			zona = en(x, y, 44, 98, 76, 34) ? 6 : en(x, y, 136, 98, 76, 34) ? 7 : 0;
		}
		tocaba = toca;
		return salir;
	}

	if (teclado_abierto) {
		if (toca && !tocaba && en(x, y, ANCHO - 62, PAD_Y + 4, 58, 24)) zona = 8;
		if (zona == 8) {
			if (!toca) { teclado_abierto = false; eco[0] = 0; zona = 0; dibujar_todo(); }
			tocaba = toca;
			return false;
		}
		char letra[8];
		int r = teclado_toque(&tec, toca, x, y, letra);
		if (r == 1) {
			u8 m[10] = { M_TEXTO, 0 };
			size_t n = strlen(letra);
			memcpy(m + 2, letra, n);
			con_enviar(con, m, 2 + n);
			eco_anadir(letra);
			dibujar_eco();
		} else if (r == K_BORRAR) {
			enviar_combo(VK_BACK);
			size_t n = strlen(eco);
			while (n > 0 && ((u8)eco[n - 1] & 0xC0) == 0x80) n--;
			if (n > 0) eco[n - 1] = 0;
			dibujar_eco();
		} else if (r == K_ENTER) {
			enviar_combo(VK_RETURN);
			eco[0] = 0;
			dibujar_eco();
		}
		tocaba = toca;
		return false;
	}

	if (toca && !tocaba) {                              // ---- dedo abajo
		fx = x; fy = y;
		mov_total = 0;
		t_toque = ahora;
		derecho_hecho = false;
		int b = boton_en(x, y);
		if (b >= 0) {
			zona = 3;
			pulsado = b;
			dibujar_boton(b, true);
		} else if (y >= PAD_Y && y < PAD_Y + PAD_H) {
			zona = (!mando && x >= ANCHO - 5 - RUEDA_W) ? 2 : 1;
			acc_rueda = 0;
			if (zona == 1 && mando) {
				stick_ox = x; stick_oy = y;
				stick_x = stick_y = 0;
				dibujar_pad();
			} else if (zona == 1 && ahora - t_ultimo_tap < 300) {
				arrastrando = true;                     // toque + toque y arrastrar = arrastrar
				cambiar_botones(botones | 1);
			}
		} else {
			zona = 0;
		}
	} else if (toca && tocaba) {                        // ---- dedo moviendose
		if (zona == 3 && pulsado >= 0 && boton_en(x, y) != pulsado) {
			dibujar_boton(pulsado, false);              // se salio del boton: cancelar
			pulsado = -1;
			zona = 0;
		}
		// la pantalla tactil de la DS tiembla: suavizado
		float nx = fx * 0.5f + x * 0.5f, ny = fy * 0.5f + y * 0.5f;
		float dx = nx - fx, dy = ny - fy;
		if (abs(x - (int)fx) > 40 || abs(y - (int)fy) > 40) { dx = dy = 0; nx = x; ny = y; }   // lectura falsa
		fx = nx; fy = ny;
		mov_total += abs((int)(dx * 2)) + abs((int)(dy * 2));
		if (zona == 1 && mando) {
			int sx = x - stick_ox, sy = y - stick_oy;
			int d2 = sx * sx + sy * sy;
			if (d2 > STICK_RADIO * STICK_RADIO) {
				float f = STICK_RADIO / sqrtf((float)d2);
				sx = (int)(sx * f); sy = (int)(sy * f);
			}
			int nsx = sx * 140 / STICK_RADIO, nsy = -sy * 140 / STICK_RADIO;
			if (abs(nsx - stick_x) + abs(nsy - stick_y) > 6) { stick_x = nsx; stick_y = nsy; dibujar_pad(); }
		} else if (zona == 1 && (mov_total > 4 || arrastrando)) {
			float v = fabsf(dx) + fabsf(dy);
			float f = 2.2f + 0.35f * (v > 20 ? 20 : v);   // dedo lento = precision, rapido = lejos
			acc_x += dx * f;
			acc_y += dy * f;
		} else if (zona == 1 && !derecho_hecho && !arrastrando && ahora - t_toque > 650 && mov_total <= 6) {
			cambiar_botones(botones | 2);               // mantener quieto = clic derecho
			cambiar_botones(botones & ~2);
			derecho_hecho = true;
		} else if (zona == 2) {
			acc_rueda += (int)dy;
			int r = 0;
			while (acc_rueda >= 8)  { r--; acc_rueda -= 8; }
			while (acc_rueda <= -8) { r++; acc_rueda += 8; }
			if (r) enviar_raton(0, 0, r, botones);
		}
	} else if (!toca && tocaba) {                       // ---- dedo arriba
		if (zona == 3 && pulsado >= 0) {
			int b = pulsado;
			pulsado = -1;
			dibujar_boton(b, false);
			pulsar_boton(b);
		} else if (zona == 1 && mando) {
			stick_x = stick_y = 0;                      // al soltar, el stick vuelve al centro
			zona = 0;
			dibujar_pad();
		} else if (zona == 1) {
			if (arrastrando) {
				arrastrando = false;
				t_ultimo_tap = 0;
				cambiar_botones(botones & ~1);
			} else if (!derecho_hecho && ahora - t_toque < 250 && mov_total <= 6) {
				cambiar_botones(botones | 1);           // toque = clic
				cambiar_botones(botones & ~1);
				t_ultimo_tap = ahora;
			}
		}
		zona = 0;
	}
	tocaba = toca;
	return salir;
}

// --------------------------------------------------------------- botones ----
static void botones_fisicos(void)
{
	u32 h = keysHeld(), d = keysDown();
	if (!mando) {
		if (d & KEY_SELECT) {                        // SELECT = abrir/cerrar el teclado
			teclado_abierto = !teclado_abierto;
			if (teclado_abierto) teclado_iniciar(&tec, TEC_LETRAS, true);
			else eco[0] = 0;
			dibujar_todo();
		}
		if (d & KEY_L) enviar_cmd(CMD_ZOOM_MENOS);
		if (d & KEY_R) enviar_cmd(CMD_ZOOM_MAS);
		u32 t = h & (KEY_A | KEY_B | KEY_X | KEY_Y | KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT | KEY_START);
		if (teclado_abierto) t &= ~(KEY_A | KEY_B | KEY_X | KEY_Y);
		if (t != ultimas_teclas) { enviar_input(t, 0, 0, 0, 0); ultimas_teclas = t; }
		return;
	}
	// modo mando: la cruceta es el stick izquierdo (la DS no tiene stick)
	if (d & KEY_SELECT) enviar_cmd(CMD_SELECT);
	int cx = (h & KEY_RIGHT) ? 150 : (h & KEY_LEFT) ? -150 : 0;
	int cy = (h & KEY_UP) ? 150 : (h & KEY_DOWN) ? -150 : 0;
	u32 t = h & (KEY_A | KEY_B | KEY_X | KEY_Y | KEY_L | KEY_R | KEY_START);
	// abajo + L/R = LB/RB: el PC necesita ver "abajo" para hacer de Shift
	if ((h & KEY_DOWN) && (h & (KEY_L | KEY_R))) { t |= KEY_DOWN; cy = 0; }
	if (cx && cy) { cx = cx * 106 / 150; cy = cy * 106 / 150; }   // diagonal: misma fuerza que recto
	if (t != ultimas_teclas || cx != ultimo_cx || cy != ultimo_cy || stick_x != ultimo_sx || stick_y != ultimo_sy) {
		enviar_input(t, cx, cy, stick_x, stick_y);
		ultimas_teclas = t; ultimo_cx = cx; ultimo_cy = cy; ultimo_sx = stick_x; ultimo_sy = stick_y;
	}
}

// ------------------------------------------------------------ mensajes ----
static u16 le16(const u8 *p) { return p[0] | p[1] << 8; }
static u32 le32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }

static void cuadro(const u8 *m, size_t n)
{
	if (n < 7) return;
	u32 id = le32(m + 1);
	int nb = m[5], flags = m[6];
	size_t off = 7, tam_cab = (flags & FR_RECORTES) ? 13 : 9;
	if (off + nb * tam_cab > n) return;
	const u8 *cab = m + off;
	off += nb * tam_cab;
	u32 t0 = reloj_ms();
	for (int i = 0; i < nb; i++, cab += tam_cab) {
		int pant = cab[0], fila = le16(cab + 1), filas = le16(cab + 3), x0 = 0, ancho = ANCHO;
		u32 largo;
		if (flags & FR_RECORTES) { x0 = le16(cab + 5); ancho = le16(cab + 7); largo = le32(cab + 9); }
		else largo = le32(cab + 5);
		if (off + largo > n) return;
		if (pant == 0) video_trozo(fila, filas, x0, ancho, m + off, largo);
		off += largo;
	}
	u32 ms = reloj_ms() - t0;
	u8 ack[7] = { M_ACK, (u8)id, (u8)(id >> 8), (u8)(id >> 16), (u8)(id >> 24), (u8)ms, (u8)(ms >> 8) };
	con_enviar(con, ack, 7);
}

static void mensaje(const u8 *m, size_t n)
{
	switch (m[0]) {
	case M_FRAME:
		cuadro(m, n);
		break;
	case M_CURSOR:
		if (n >= 5) cursor_poner((s16)le16(m + 1), (s16)le16(m + 3));
		break;
	case M_ESTADO: {
		size_t l = n - 1 < sizeof(estado_pc) - 1 ? n - 1 : sizeof(estado_pc) - 1;
		memcpy(estado_pc, m + 1, l);
		estado_pc[l] = 0;
		// el estado empieza por el modo de verdad del PC ("Ratón · x1 · ..." / "Mando · ...")
		bool es_mando = !strncmp(estado_pc, tr(T_MANDO), strlen(tr(T_MANDO)));
		bool es_raton = !strncmp(estado_pc, tr(T_RATON), strlen(tr(T_RATON)));
		if ((es_mando && !mando) || (es_raton && mando)) {
			mando = es_mando;
			cfg.mando = mando;
			stick_x = stick_y = 0;
			if (!teclado_abierto) { dibujar_pad(); dibujar_boton(B_MODO, false); }
			if (confirmar) dibujar_confirmar();
		}
		dibujar_barra();
		break;
	}
	}
}

// --------------------------------------------------------------- sesion ----
#ifdef PRUEBA_PANEL
static void prueba(u32 t)
{
	static int paso;
	if (paso == 0 && t > 5000) {
		paso = 1;
		if (PRUEBA_PANEL == 1) pulsar_boton(B_TECLADO);
		if (PRUEBA_PANEL == 2) pulsar_boton(B_MODO);
		if (PRUEBA_PANEL == 3) pulsar_boton(B_SALIR);
		if (PRUEBA_PANEL == 4) { pulsar_boton(B_TECLADO); u8 m[8] = { M_TEXTO, 0, 'h', 'o', 'l', 'a' }; con_enviar(con, m, 6); eco_anadir("hola"); dibujar_eco(); }
	}
}
#endif

const char *sesion_correr(Conexion *c)
{
	con = c;
	mando = cfg.mando;
	teclado_abierto = confirmar = false;
	estado_pc[0] = eco[0] = 0;
	zona = 0;
	pulsado = -1;
	botones = 0;
	ultimas_teclas = 0xffffffff;
	stick_x = stick_y = 0;
	video_iniciar();
	enviar_cmd(CMD_ABAJO_PANEL);
	enviar_config();
	dibujar_todo();
	ui_presentar();
	u32 inicio = reloj_ms();
	c->ultimo_dato = inicio;
	bool refresco_pedido = false;
	const char *motivo = NULL;

	while (pmMainLoop()) {
		scanKeys();
		touchPosition tp;
		bool toca = (keysHeld() & KEY_TOUCH) && touchRead(&tp);
		if (tactil(toca, toca ? tp.px : 0, toca ? tp.py : 0)) break;
		botones_fisicos();
		if (acc_x >= 1 || acc_x <= -1 || acc_y >= 1 || acc_y <= -1) {
			int dx = (int)acc_x, dy = (int)acc_y;
			acc_x -= dx; acc_y -= dy;
			enviar_raton(dx, dy, 0, botones);
		}
#ifdef PRUEBA_PANEL
		prueba(reloj_ms() - inicio);
#endif
		// mensajes del PC (como mucho 2 cuadros seguidos: asi el tactil nunca se queda sin atender)
		int cuadros = 0, r;
		u8 *m; size_t n;
		while (cuadros < 2 && (r = con_recibir(c, &m, &n)) == 1) {
			if (m[0] == M_FRAME) cuadros++;
			mensaje(m, n);
			refresco_pedido = false;
		}
		if (r < 0) { motivo = tr(T_E_PERDIDA); break; }
		u32 quieto = reloj_ms() - c->ultimo_dato;
		if (quieto > 8000 && !refresco_pedido) { enviar_cmd(CMD_REFRESCAR); refresco_pedido = true; }
		if (quieto > 25000) { motivo = tr(T_E_PERDIDA); break; }
		// sin nada que hacer: esperar al siguiente VBlank (no gastar pilas a lo tonto)
		if (!ui_presentar() && !cuadros) swiWaitForVBlank();
	}
	if (botones) cambiar_botones(0);
	video_fin();
	config_guardar();
	return motivo;
}
