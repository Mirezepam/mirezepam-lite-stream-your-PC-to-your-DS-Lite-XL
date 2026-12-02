#include <string.h>
#include <stdio.h>

#include "teclado.h"
#include "textos.h"
#include "ui.h"

// Cada fila: teclas separadas por espacio. Especiales: \1 shift, \2 borrar, \3 OK/Enter, \4 cambiar capa, \5 espacio
// Un numero delante ("2:") = ancho en unidades (1 unidad = 25 px)
static const char *const CAPAS[3][5] = {
	{ "1 2 3 4 5 6 7 8 9 0", "q w e r t y u i o p", "a s d f g h j k l ñ", "\1 z x c v b n m - \2", "2:\4 4:\5 . 3:\3" },
	{ "1 2 3 4 5 6 7 8 9 0", "Q W E R T Y U I O P", "A S D F G H J K L Ñ", "\1 Z X C V B N M _ \2", "2:\4 4:\5 . 3:\3" },
	{ "1 2 3 4 5 6 7 8 9 0", "! @ # $ % & * ( ) /", "_ = + : ; ' \" ? , ~", "< > [ ] { } \\ | ^ \2", "2:\4 4:\5 . 3:\3" },
};
static const char *const NUMEROS[4] = { "1 2 3", "4 5 6", "7 8 9", ". 0 \2" };

#define UNIDAD 25
#define ALTO_T 22
#define PASO_Y 24

typedef struct { int x, y, w, h; char txt[8]; int codigo; } Tecla;

static int teclas_de(const Teclado *t, Tecla *out)
{
	int n = 0;
	if (t->capa == TEC_NUMEROS) {
		for (int f = 0; f < 4; f++) {
			const char *p = NUMEROS[f];
			for (int c = 0; c < 3; c++) {
				Tecla *k = &out[n++];
				k->x = 28 + c * 52; k->y = TEC_Y + f * PASO_Y; k->w = 48; k->h = ALTO_T;
				k->txt[0] = p[0]; k->txt[1] = 0;
				k->codigo = p[0] == '\2' ? K_BORRAR : p[0];
				p += 2;
			}
		}
		Tecla *ok = &out[n++];
		ok->x = 190; ok->y = TEC_Y; ok->w = 58; ok->h = PASO_Y * 4 - 2;
		ok->txt[0] = '\3'; ok->txt[1] = 0; ok->codigo = K_OK;
		return n;
	}
	const char *const *capa = CAPAS[t->capa];
	for (int f = 0; f < 5; f++) {
		const char *p = capa[f];
		int x = 3;
		while (*p) {
			int unidades = 1;
			if (p[1] == ':' && p[0] >= '1' && p[0] <= '9') { unidades = p[0] - '0'; p += 2; }
			const char *fin = strchr(p, ' ');
			size_t len = fin ? (size_t)(fin - p) : strlen(p);
			Tecla *k = &out[n++];
			k->x = x; k->y = TEC_Y + f * PASO_Y; k->w = unidades * UNIDAD - 1; k->h = ALTO_T;
			snprintf(k->txt, sizeof(k->txt), "%.*s", (int)len, p);
			switch (k->txt[0]) {
			case '\1': k->codigo = K_SHIFT; break;
			case '\2': k->codigo = K_BORRAR; break;
			case '\3': k->codigo = t->sesion ? K_ENTER : K_OK; break;
			case '\4': k->codigo = K_CAPA; break;
			case '\5': k->codigo = ' '; break;
			default:   k->codigo = 1; break;      // letra normal (el texto va en txt)
			}
			x += unidades * UNIDAD;
			p += len;
			while (*p == ' ') p++;
		}
	}
	return n;
}

void teclado_iniciar(Teclado *t, int capa, bool sesion)
{
	t->capa = capa;
	t->pulsada = -1;
	t->tocaba = false;
	t->sesion = sesion;
}

static void dibujar_tecla(const Teclado *t, const Tecla *k, bool p)
{
	bool especial = k->codigo <= 0 || k->txt[0] == '\5';
	u16 fondo = p ? C_AZUL : especial ? C_CELESTE : C_BLANCO;
	u16 tinta = p ? C_BLANCO : C_TINTA;
	if (k->codigo == K_OK || k->codigo == K_ENTER) { fondo = p ? C_VERDE_OSC : C_VERDE; tinta = C_BLANCO; }
	if (k->codigo == K_SHIFT && t->capa == TEC_MAYUS) { fondo = C_AZUL_CLARO; tinta = C_BLANCO; }
	ui_rect(k->x, k->y, k->w, k->h + 2, C_CELESTE2);
	if (!p) ui_redondeado(k->x, k->y + 2, k->w, k->h, 5, C_SOMBRA);
	ui_redondeado(k->x, k->y + (p ? 2 : 0), k->w, k->h, 5, fondo);
	const char *txt = k->txt;
	switch (k->txt[0]) {
	case '\1': txt = "⇧"; break;
	case '\2': txt = "←"; break;
	case '\3': txt = k->codigo == K_ENTER ? "Enter" : tr(T_LISTO); break;
	case '\4': txt = t->capa == TEC_SIMBOLOS ? "abc" : "#+="; break;
	case '\5': txt = tr(T_ESPACIO); break;
	}
	ui_texto_centrado(k->x, k->y + (p ? 2 : 0), k->w, k->h, txt, tinta);
}

void teclado_dibujar(Teclado *t)
{
	ui_destino(ABAJO);
	ui_rect(0, TEC_Y - 4, ANCHO, ALTO - (TEC_Y - 4), C_CELESTE2);
	Tecla ks[64];
	int n = teclas_de(t, ks);
	for (int i = 0; i < n; i++) dibujar_tecla(t, &ks[i], i == t->pulsada);
}

static int tecla_en(const Tecla *ks, int n, int x, int y)
{
	for (int i = 0; i < n; i++)
		if (x >= ks[i].x && x < ks[i].x + ks[i].w + 1 && y >= ks[i].y && y < ks[i].y + ks[i].h + 2) return i;
	return -1;
}

int teclado_toque(Teclado *t, bool toca, int x, int y, char letra[8])
{
	Tecla ks[64];
	int n = teclas_de(t, ks);
	int res = K_NADA;
	letra[0] = 0;
	ui_destino(ABAJO);
	if (toca) {
		int i = tecla_en(ks, n, x, y);
		if (!t->tocaba) {
			t->pulsada = i;
			if (i >= 0) dibujar_tecla(t, &ks[i], true);
		} else if (t->pulsada >= 0 && i != t->pulsada) {      // el dedo se salio: se cancela
			dibujar_tecla(t, &ks[t->pulsada], false);
			t->pulsada = -1;
		}
	} else if (t->tocaba && t->pulsada >= 0) {
		Tecla *k = &ks[t->pulsada];
		res = k->codigo;
		t->pulsada = -1;
		if (res == 1) {
			snprintf(letra, 8, "%s", k->txt);
			if (t->capa == TEC_MAYUS) { t->capa = TEC_LETRAS; teclado_dibujar(t); }   // shift de un solo uso
			else dibujar_tecla(t, k, false);
		} else if (res == ' ') {
			letra[0] = ' '; letra[1] = 0; res = 1;
			dibujar_tecla(t, k, false);
		} else if (res == K_SHIFT) {
			t->capa = t->capa == TEC_MAYUS ? TEC_LETRAS : TEC_MAYUS;
			teclado_dibujar(t);
		} else if (res == K_CAPA) {
			t->capa = t->capa == TEC_SIMBOLOS ? TEC_LETRAS : TEC_SIMBOLOS;
			teclado_dibujar(t);
		} else if (res > 1) {                    // numeros del teclado numerico
			letra[0] = (char)res; letra[1] = 0; res = 1;
			dibujar_tecla(t, k, false);
		} else {
			dibujar_tecla(t, k, false);
		}
	}
	t->tocaba = toca;
	return res;
}
