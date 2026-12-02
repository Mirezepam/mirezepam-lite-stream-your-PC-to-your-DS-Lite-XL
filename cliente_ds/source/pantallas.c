#include <stdio.h>
#include <string.h>

#include "pantallas.h"
#include "red.h"
#include "teclado.h"
#include "textos.h"
#include "ui.h"

#define CAB 22                   // alto de la cabecera de la pantalla de abajo

void leer_entrada(bool *toca, int *x, int *y)
{
	swiWaitForVBlank();
	scanKeys();
	touchPosition t;
	*toca = (keysHeld() & KEY_TOUCH) && touchRead(&t);
	*x = *toca ? t.px : 0;
	*y = *toca ? t.py : 0;
	if (*toca) entropia_mezclar(t.px << 16 | t.py);
	if (keysDown()) entropia_mezclar(keysDown());
}

// --------------------------------------------------------- arriba ----
void arriba_marca(const char *estado, const char *ayuda)
{
	ui_destino(ARRIBA);
	ui_rect(0, 0, ANCHO, ALTO, C_CELESTE2);
	ui_franjas(0, 6);
	ui_pastilla_pixel(ANCHO / 2 - 27, 12, 3);
	const char *titulo = "Mirezepam";
	int w = ui_ancho_texto(titulo) * 2;
	ui_texto_grande((ANCHO - w) / 2, 44, titulo, C_AZUL_OSC, 2);
	int pw = ui_ancho_texto("Lite") + 24;
	ui_capsula((ANCHO - pw) / 2, 77, pw, 20, pw / 2, C_CELESTE, C_CELESTE, C_AZUL_OSC, 2);
	ui_texto_centrado((ANCHO - pw) / 2 + 1, 78, pw, 18, "Lite", C_AZUL_OSC);
	ui_texto_centrado(0, 98, ANCHO, 16, tr(T_SUB), C_GRIS);
	if (estado || ayuda) {
		ui_redondeado(6, 122, ANCHO - 12, 66, 10, C_SOMBRA);
		ui_redondeado(6, 120, ANCHO - 12, 66, 10, C_BLANCO);
		int y = 123;
		if (estado) {
			char t[80];
			ui_recortar(t, sizeof(t), estado, ANCHO - 40);
			ui_texto_centrado(10, y, ANCHO - 20, 16, t, C_AZUL_OSC);
			y += 18;
		}
		if (ayuda) ui_parrafo(12, y, ANCHO - 24, ayuda, C_GRIS, estado ? 2 : 3, 20, true);
	}
	ui_texto_der(ANCHO - 4, 8, tr(T_VERSION), C_GRIS_CLARO);
	ui_presentar();
}

// ---------------------------------------------------------- abajo ----
static void cabecera(const char *titulo, bool volver)
{
	ui_destino(ABAJO);
	ui_rect(0, 0, ANCHO, CAB, C_AZUL);
	ui_rect(0, CAB, ANCHO, 2, C_AZUL_OSC);
	ui_rect(0, CAB + 2, ANCHO, ALTO - CAB - 2, C_CELESTE2);
	int x = 8;
	if (volver) {
		ui_capsula(3, 3, 68, 16, 34, C_BLANCO, C_BLANCO, C_AZUL_OSC, 1);
		ui_texto_centrado(3, 3, 68, 16, tr(T_VOLVER), C_AZUL_OSC);
		x = 78;
	}
	char t[64];
	ui_recortar(t, sizeof(t), titulo, ANCHO - x - 6);
	ui_texto(x, 3, t, C_BLANCO);
}

static bool en(int x, int y, int bx, int by, int bw, int bh)
{
	return x >= bx && x < bx + bw && y >= by && y < by + bh;
}

void abajo_mensaje(const char *texto, const char *boton)
{
	ui_destino(ABAJO);
	ui_rect(0, 0, ANCHO, ALTO, C_CELESTE2);
	ui_franjas(0, 4);
	int lineas = ui_parrafo(14, 0, ANCHO - 28, texto, C_TINTA, 0, 18, true);   // 0 lineas: solo medir
	(void)lineas;
	ui_parrafo(14, boton ? 44 : 70, ANCHO - 28, texto, C_TINTA, 5, 18, true);
	if (!boton) { ui_presentar(); return; }
	int bw = 140, bx = (ANCHO - bw) / 2, by = 146;
	ui_boton(bx, by, bw, 32, boton, C_AZUL, C_BLANCO, C_MARINO, false);
	ui_presentar();
	bool toca, dentro = false;
	int x, y;
	for (;;) {
		leer_entrada(&toca, &x, &y);
		if (keysDown() & (KEY_A | KEY_B | KEY_START)) return;
		if (toca && en(x, y, bx, by, bw, 34)) {
			if (!dentro) { ui_boton(bx, by, bw, 32, boton, C_AZUL, C_BLANCO, C_MARINO, true); ui_presentar(); }
			dentro = true;
		} else if (!toca && dentro) {
			return;
		} else if (toca) {
			dentro = false;
		}
	}
}

// ---------------------------------------------------------- lista ----
#define FILA_Y   (CAB + 6)
#define FILA_H   32
#define VISIBLES 4

int elegir_lista(const char *titulo, const char *const *items, const char *const *detalles, int n,
                 const char *extra1, const char *extra2, const char *vacio)
{
	int sel = 0, arriba = 0, pulsado = -100;
	bool redibujar = true, tocaba = false;
	int bx1 = 4, bx2 = 130, by = ALTO - 30, bw = 122;
	if (!extra2) bw = ANCHO - 8;
	for (;;) {
		if (redibujar) {
			cabecera(titulo, true);
			for (int i = 0; i < VISIBLES && arriba + i < n; i++) {
				int k = arriba + i, y = FILA_Y + i * FILA_H;
				bool s = k == sel, p = k == pulsado;
				ui_redondeado(6, y + 2, ANCHO - 12, FILA_H - 4, 8, C_SOMBRA);
				ui_redondeado(6, y + (p ? 2 : 0), ANCHO - 12, FILA_H - 4, 8, s ? C_AZUL : C_BLANCO);
				char t[64];
				int wdet = detalles && detalles[k] ? ui_ancho_texto(detalles[k]) + 12 : 0;
				ui_recortar(t, sizeof(t), items[k], ANCHO - 36 - wdet);
				ui_texto(16, y + 6 + (p ? 2 : 0), t, s ? C_BLANCO : C_TINTA);
				if (wdet) ui_texto_der(ANCHO - 16, y + 6 + (p ? 2 : 0), detalles[k], s ? C_CELESTE : C_GRIS);
			}
			if (n == 0 && vacio) ui_parrafo(14, FILA_Y + 20, ANCHO - 28, vacio, C_GRIS, 4, 18, true);
			if (n > VISIBLES) {        // flechas de desplazamiento
				if (arriba > 0) ui_texto_der(ANCHO - 4, CAB + 2, "▲", C_AZUL);
				if (arriba + VISIBLES < n) ui_texto_der(ANCHO - 4, FILA_Y + VISIBLES * FILA_H - 14, "▼", C_AZUL);
			}
			if (extra1) ui_boton(bx1, by, bw, 26, extra1, C_BLANCO, C_AZUL_OSC, C_AZUL_OSC, pulsado == -2);
			if (extra2) ui_boton(bx2, by, bw, 26, extra2, C_BLANCO, C_AZUL_OSC, C_AZUL_OSC, pulsado == -3);
			ui_presentar();
			redibujar = false;
		}
		bool toca; int x, y;
		leer_entrada(&toca, &x, &y);
		u32 k = keysDown();
		if (k & KEY_B) return -1;
		if ((k & KEY_A) && n > 0) return sel;
		if (k & (KEY_UP | KEY_DOWN)) {
			sel += (k & KEY_DOWN) ? 1 : -1;
			if (sel < 0) sel = 0;
			if (sel >= n) sel = n - 1;
			if (sel < arriba) arriba = sel;
			if (sel >= arriba + VISIBLES) arriba = sel - VISIBLES + 1;
			redibujar = true;
		}
		if (toca && !tocaba) {
			pulsado = -100;
			if (en(x, y, 0, 0, 74, 22)) pulsado = -1;
			else if (extra1 && en(x, y, bx1, by, bw, 28)) pulsado = -2;
			else if (extra2 && en(x, y, bx2, by, bw, 28)) pulsado = -3;
			else if (y >= FILA_Y && y < FILA_Y + VISIBLES * FILA_H) {
				int i = arriba + (y - FILA_Y) / FILA_H;
				if (i < n) { pulsado = i; sel = i; }
			}
			redibujar = pulsado != -100;
		} else if (!toca && tocaba && pulsado != -100) {
			int r = pulsado;
			pulsado = -100;
			if (r >= 0 || r <= -1) return r;
		}
		// desplazar con el dedo: tocar las flechas
		if (toca && !tocaba && n > VISIBLES && x > ANCHO - 20) {
			if (y < FILA_Y + 20 && arriba > 0) { arriba--; redibujar = true; }
			else if (y > FILA_Y + VISIBLES * FILA_H - 24 && arriba + VISIBLES < n) { arriba++; redibujar = true; }
		}
		tocaba = toca;
	}
}

// ------------------------------------------------------ pedir texto ----
static void dibujar_campo(const char *titulo, const char *buf)
{
	ui_destino(ABAJO);
	ui_rect(0, CAB + 2, ANCHO, TEC_Y - 4 - CAB - 2, C_CELESTE2);
	char t[64];
	ui_recortar(t, sizeof(t), titulo, ANCHO - 16);
	ui_texto(8, CAB + 6, t, C_GRIS);
	ui_redondeado(6, CAB + 24, ANCHO - 12, 22, 8, C_AZUL_OSC);
	ui_redondeado(8, CAB + 26, ANCHO - 16, 18, 7, C_BLANCO);
	// se ve el final del texto si es largo
	const char *v = buf;
	while (ui_ancho_texto(v) > ANCHO - 34) v++;
	while (((u8)*v & 0xC0) == 0x80) v++;
	int w = ui_ancho_texto(v);
	ui_texto(14, CAB + 27, v, C_TINTA);
	ui_rect(15 + w, CAB + 29, 2, 13, C_AZUL_CLARO);          // cursor
}

bool pedir_texto(const char *cab, const char *titulo, char *buf, size_t tam, int modo)
{
	Teclado t;
	teclado_iniciar(&t, modo == 1 ? TEC_NUMEROS : TEC_LETRAS, false);
	cabecera(cab, true);
	dibujar_campo(titulo, buf);
	teclado_dibujar(&t);
	ui_presentar();
	bool volver_pulsado = false;
	for (;;) {
		bool toca; int x, y;
		leer_entrada(&toca, &x, &y);
		u32 k = keysDown();
		if (k & KEY_START) return buf[0] != 0;
		if (k & KEY_B) {                       // B = borrar (y si ya esta vacio, volver)
			size_t n = strlen(buf);
			if (!n) return false;
			while (n > 0 && ((u8)buf[n - 1] & 0xC0) == 0x80) n--;
			if (n > 0) n--;
			buf[n] = 0;
			dibujar_campo(titulo, buf);
			ui_presentar();
			continue;
		}
		if (toca && y < CAB) { volver_pulsado = en(x, y, 0, 0, 74, 22); continue; }
		if (!toca && volver_pulsado) return false;
		volver_pulsado = false;
		char letra[8];
		int r = teclado_toque(&t, toca, x, y, letra);
		bool cambio = false;
		if (r == 1 && strlen(buf) + strlen(letra) < tam) { strcat(buf, letra); cambio = true; }
		else if (r == K_BORRAR) {
			size_t n = strlen(buf);
			while (n > 0 && ((u8)buf[n - 1] & 0xC0) == 0x80) n--;
			if (n > 0) n--;
			buf[n] = 0;
			cambio = true;
		} else if (r == K_OK) {
			if (buf[0]) return true;
		}
		if (cambio) dibujar_campo(titulo, buf);
		ui_presentar();
	}
}

// ------------------------------------------------------ menu inicio ----
int menu_inicio(const char *pc, const char *wifi, const char *aviso)
{
	typedef struct { int x, y, w, h; const char *txt; u16 fondo, tinta, borde; int r; } B;
	char t_pc[64];
	B bs[4];
	int n = 0;
	if (pc && pc[0]) {
		snprintf(t_pc, sizeof(t_pc), tr(T_ULTIMO_PC), pc);
		bs[n++] = (B){ 10, 30, ANCHO - 20, 38, t_pc, C_VERDE, C_BLANCO, C_VERDE_OSC, 0 };
	}
	int y = n ? 78 : 40;
	bs[n++] = (B){ 10, y, ANCHO - 20, 32, tr(T_BUSCAR_PC), n ? C_BLANCO : C_AZUL, n ? C_AZUL_OSC : C_BLANCO,
	               n ? C_AZUL_OSC : C_MARINO, 1 };
	bs[n++] = (B){ 10, y + 42, 116, 30, tr(T_IP_MANUAL), C_BLANCO, C_AZUL_OSC, C_AZUL_OSC, 2 };
	bs[n++] = (B){ 130, y + 42, 116, 30, tr(T_CAMBIAR_WIFI), C_BLANCO, C_AZUL_OSC, C_AZUL_OSC, 3 };
	int pulsado = -1;
	bool redibujar = true, tocaba = false;
	for (;;) {
		if (redibujar) {
			cabecera("Mirezepam Lite", false);
			(void)wifi;
			for (int i = 0; i < n; i++)
				ui_boton(bs[i].x, bs[i].y, bs[i].w, bs[i].h, bs[i].txt, bs[i].fondo, bs[i].tinta, bs[i].borde, i == pulsado);
			if (aviso && aviso[0]) ui_parrafo(10, ALTO - 38, ANCHO - 20, aviso, C_ROJO_OSC, 2, 17, true);
			ui_presentar();
			redibujar = false;
		}
		bool toca; int x, yy;
		leer_entrada(&toca, &x, &yy);
		if (keysDown() & KEY_A) return bs[0].r;
		if (toca && !tocaba) {
			pulsado = -1;
			for (int i = 0; i < n; i++) if (en(x, yy, bs[i].x, bs[i].y, bs[i].w, bs[i].h + 2)) pulsado = i;
			redibujar = pulsado >= 0;
		} else if (toca && pulsado >= 0 && !en(x, yy, bs[pulsado].x, bs[pulsado].y, bs[pulsado].w, bs[pulsado].h + 2)) {
			pulsado = -1;
			redibujar = true;
		} else if (!toca && tocaba && pulsado >= 0) {
			return bs[pulsado].r;
		}
		tocaba = toca;
	}
}
