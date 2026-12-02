#include <string.h>
#include <stdio.h>

#include "ui.h"
#include "fuente.h"

static u16 lienzo[2][ANCHO * ALTO] __attribute__((aligned(32)));
static int sucio_y0[2] = { 0, 0 }, sucio_y1[2] = { ALTO, ALTO };
static u16 *dst = lienzo[0];
static int destino;

static u16 *vram(int p) { return p == ARRIBA ? BG_GFX : BG_GFX_SUB; }

void ui_iniciar(void)
{
	// Pantalla de arriba: motor principal, bitmap de 16 bits en el banco A; sprites (cursor) en el B
	// Pantalla de abajo: motor secundario, bitmap de 16 bits en el banco C
	videoSetMode(MODE_5_2D | DISPLAY_BG3_ACTIVE | DISPLAY_SPR_ACTIVE | DISPLAY_SPR_1D);
	videoSetModeSub(MODE_5_2D | DISPLAY_BG3_ACTIVE);
	vramSetBankA(VRAM_A_MAIN_BG);
	vramSetBankB(VRAM_B_MAIN_SPRITE);
	vramSetBankC(VRAM_C_SUB_BG);
	bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
	bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
	lcdMainOnTop();
	for (int p = 0; p < 2; p++) {
		for (int i = 0; i < ANCHO * ALTO; i++) lienzo[p][i] = C_CELESTE2;
		ui_sucio(p, 0, ALTO);
	}
	ui_presentar();
}

void ui_destino(int pantalla) { destino = pantalla; dst = lienzo[pantalla]; }
u16 *ui_lienzo(int pantalla) { return lienzo[pantalla]; }

void ui_sucio(int p, int y0, int y1)
{
	if (y0 < 0) y0 = 0;
	if (y1 > ALTO) y1 = ALTO;
	if (y0 >= y1) return;
	if (sucio_y1[p] <= sucio_y0[p]) { sucio_y0[p] = y0; sucio_y1[p] = y1; return; }
	if (y0 < sucio_y0[p]) sucio_y0[p] = y0;
	if (y1 > sucio_y1[p]) sucio_y1[p] = y1;
}

static void copiar_filas(int p, int y0, int y1)
{
	u16 *src = lienzo[p] + y0 * ANCHO;
	size_t n = (size_t)(y1 - y0) * ANCHO * 2;
	DC_FlushRange(src, n);
	dmaCopyWords(3, src, vram(p) + y0 * ANCHO, n);
}

bool ui_presentar(void)
{
	bool hay = false;
	for (int p = 0; p < 2; p++) if (sucio_y1[p] > sucio_y0[p]) hay = true;
	if (!hay) return false;
	swiWaitForVBlank();
	for (int p = 0; p < 2; p++) {
		if (sucio_y1[p] > sucio_y0[p]) copiar_filas(p, sucio_y0[p], sucio_y1[p]);
		sucio_y0[p] = sucio_y1[p] = 0;
	}
	return true;
}

void ui_copiar_ya(int p, int x, int y, int w, int h)
{
	if (x < 0) { w += x; x = 0; }
	if (y < 0) { h += y; y = 0; }
	if (x + w > ANCHO) w = ANCHO - x;
	if (y + h > ALTO) h = ALTO - y;
	if (w <= 0 || h <= 0) return;
	if (w == ANCHO) { copiar_filas(p, y, y + h); return; }
	DC_FlushRange(lienzo[p] + y * ANCHO, (size_t)h * ANCHO * 2);
	for (int j = y; j < y + h; j++) {
		// dos pixeles por palabra cuando se puede (x y w pares, como manda el JPEG por bloques)
		if (!(x & 1) && !(w & 1)) dmaCopyWords(3, lienzo[p] + j * ANCHO + x, vram(p) + j * ANCHO + x, w * 2);
		else dmaCopyHalfWords(3, lienzo[p] + j * ANCHO + x, vram(p) + j * ANCHO + x, w * 2);
	}
}

// ------------------------------------------------------------ figuras ----
void ui_rect(int x, int y, int w, int h, u16 c)
{
	if (x < 0) { w += x; x = 0; }
	if (y < 0) { h += y; y = 0; }
	if (x + w > ANCHO) w = ANCHO - x;
	if (y + h > ALTO) h = ALTO - y;
	if (w <= 0 || h <= 0) return;
	for (int j = y; j < y + h; j++) {
		u16 *p = dst + j * ANCHO + x;
		for (int i = 0; i < w; i++) p[i] = c;
	}
	ui_sucio(destino, y, y + h);
}

void ui_borde(int x, int y, int w, int h, u16 c)
{
	ui_rect(x, y, w, 1, c);
	ui_rect(x, y + h - 1, w, 1, c);
	ui_rect(x, y, 1, h, c);
	ui_rect(x + w - 1, y, 1, h, c);
}

// cuanto se mete la esquina redondeada de radio r en la fila k (0 = la de arriba)
static int entrada(int r, int k)
{
	int d = r - k;
	int dentro = 0;
	while ((dentro + 1) * (dentro + 1) + d * d <= r * r + r) dentro++;
	return r - dentro;
}

void ui_redondeado(int x, int y, int w, int h, int r, u16 c)
{
	if (r * 2 > h) r = h / 2;
	if (r * 2 > w) r = w / 2;
	for (int j = 0; j < h; j++) {
		int m = 0;
		if (j < r) m = entrada(r, j);
		else if (j >= h - r) m = entrada(r, h - 1 - j);
		ui_rect(x + m, y + j, w - 2 * m, 1, c);
	}
}

// pastilla (extremos redondos) recortada a las columnas [x0, x1)
static void capsula_tramo(int x, int y, int w, int h, int x0, int x1, u16 c)
{
	int r = h / 2;
	for (int j = 0; j < h; j++) {
		int jj = j < r ? j : h - 1 - j;
		int m = jj < r ? entrada(r, jj) : 0;
		int a = x + m, b = x + w - m;
		if (a < x0) a = x0;
		if (b > x1) b = x1;
		if (b > a) ui_rect(a, y + j, b - a, 1, c);
	}
}

void ui_capsula(int x, int y, int w, int h, int parte, u16 ci, u16 cd, u16 borde, int g)
{
	capsula_tramo(x, y, w, h, x, x + w, borde);
	int xi = x + g, wi = w - 2 * g, yi = y + g, hi = h - 2 * g;
	int corte = x + parte;
	capsula_tramo(xi, yi, wi, hi, xi, corte, ci);
	capsula_tramo(xi, yi, wi, hi, corte, xi + wi, cd);
	if (ci != cd && parte > g && parte < w - g) ui_rect(corte - g / 2, y, g ? g : 1, h, borde);
}

static const char *const PASTILLA[10] = {
	"..OOOOOOOOOOOOOO..", ".OAAAAAAAAWWWWWWO.", "OAWWWAAAAWWWWWWWWO", "OAWAAAAAAWWWWWWWWO",
	"OAAAAAAAAWWWWWWWWO", "OAAAAAAAAWWWWWWWWO", "OAAAAAAAAWWWWWWWWO", "OAAAAAAAAWWWWWWWWO",
	".OAAAAAAAAWWWWWWO.", "..OOOOOOOOOOOOOO..",
};

void ui_pastilla_pixel(int x, int y, int e)
{
	for (int j = 0; j < 10; j++)
		for (int i = 0; i < 18; i++) {
			char ch = PASTILLA[j][i];
			if (ch == '.') continue;
			u16 c = ch == 'O' ? C_MARINO : ch == 'A' ? C_CIELO : C_BLANCO;
			ui_rect(x + i * e, y + j * e, e, e, c);
		}
}

void ui_franjas(int y, int alto)
{
	for (int i = 0; i < ANCHO; i += 16) {
		ui_rect(i, y, 8, alto, C_AZUL);
		ui_rect(i + 8, y, 8, alto, C_AZUL_CLARO);
	}
}

// -------------------------------------------------------------- texto ----
static u32 utf8(const char **s)
{
	const u8 *p = (const u8 *)*s;
	u32 c = *p++;
	if (c >= 0xF0)      { c = (c & 7) << 18 | (p[0] & 63) << 12 | (p[1] & 63) << 6 | (p[2] & 63); p += 3; }
	else if (c >= 0xE0) { c = (c & 15) << 12 | (p[0] & 63) << 6 | (p[1] & 63); p += 2; }
	else if (c >= 0xC0) { c = (c & 31) << 6 | (p[0] & 63); p += 1; }
	*s = (const char *)p;
	return c;
}

static int glifo(u32 cp)
{
	int a = 0, b = FUENTE_N - 1;
	while (a <= b) {
		int m = (a + b) / 2;
		if (fuente_cp[m] == cp) return m;
		if (fuente_cp[m] < cp) a = m + 1; else b = m - 1;
	}
	return -1;
}

void ui_texto(int x, int y, const char *s, u16 c)
{
	while (*s) {
		int g = glifo(utf8(&s));
		if (g < 0) g = glifo('?');
		const u16 *f = fuente_bits[g];
		for (int j = 0; j < FUENTE_ALTO; j++) {
			int yy = y + j;
			if (yy < 0 || yy >= ALTO || !f[j]) continue;
			u16 *fila = dst + yy * ANCHO;
			for (int i = 0; i < 16; i++)
				if (f[j] & (0x8000 >> i)) {
					int xx = x + i;
					if (xx >= 0 && xx < ANCHO) fila[xx] = c;
				}
		}
		x += fuente_ancho[g];
	}
	ui_sucio(destino, y, y + FUENTE_ALTO);
}

void ui_texto_grande(int x, int y, const char *s, u16 c, int e)
{
	while (*s) {
		int g = glifo(utf8(&s));
		if (g < 0) g = glifo('?');
		const u16 *f = fuente_bits[g];
		for (int j = 0; j < FUENTE_ALTO; j++)
			for (int i = 0; i < 16; i++)
				if (f[j] & (0x8000 >> i)) ui_rect(x + i * e, y + j * e, e, e, c);
		x += fuente_ancho[g] * e;
	}
}

int ui_ancho_texto(const char *s)
{
	int w = 0;
	while (*s) {
		int g = glifo(utf8(&s));
		if (g < 0) g = glifo('?');
		w += fuente_ancho[g];
	}
	return w;
}

void ui_texto_centrado(int x, int y, int w, int h, const char *s, u16 c)
{
	ui_texto(x + (w - ui_ancho_texto(s)) / 2, y + (h - FUENTE_ALTO) / 2, s, c);
}

void ui_texto_der(int xder, int y, const char *s, u16 c)
{
	ui_texto(xder - ui_ancho_texto(s), y, s, c);
}

int ui_parrafo(int x, int y, int w, const char *s, u16 c, int max_lineas, int inter, bool centrado)
{
	char linea[160];
	int lineas = 0;
	while (*s && lineas < max_lineas) {
		// meter palabras mientras quepan
		size_t n = 0, corte = 0;
		const char *p = s;
		while (*p && *p != '\n') {
			const char *q = p;
			utf8(&q);
			size_t len = q - p;
			if (n + len >= sizeof(linea)) break;
			memcpy(linea + n, p, len);
			linea[n + len] = 0;
			if (ui_ancho_texto(linea) > w) break;
			n += len;
			if (*p == ' ') corte = n;
			p = q;
		}
		if (*p && *p != '\n' && corte) { n = corte; p = s + corte; }
		else if (*p && *p != '\n' && n == 0) { n = 1; p = s + 1; }
		linea[n] = 0;
		while (n && linea[n - 1] == ' ') linea[--n] = 0;
		if (lineas == max_lineas - 1 && *p && *p != '\n') {
			char r[160];
			snprintf(r, sizeof(r), "%s…", linea);
			ui_recortar(linea, sizeof(linea), r, w);
		}
		if (centrado) ui_texto_centrado(x, y + lineas * inter, w, FUENTE_ALTO, linea, c);
		else ui_texto(x, y + lineas * inter, linea, c);
		lineas++;
		while (*p == ' ') p++;
		if (*p == '\n') p++;
		s = p;
	}
	return lineas;
}

void ui_recortar(char *d, size_t n, const char *s, int w)
{
	snprintf(d, n, "%s", s);
	if (ui_ancho_texto(d) <= w) return;
	size_t len = strlen(d);
	while (len > 0) {
		len--;
		while (len > 0 && ((u8)d[len] & 0xC0) == 0x80) len--;
		char tmp[160];
		snprintf(tmp, sizeof(tmp), "%.*s…", (int)len, s);
		if (ui_ancho_texto(tmp) <= w) { snprintf(d, n, "%s", tmp); return; }
	}
	d[0] = 0;
}

void ui_boton(int x, int y, int w, int h, const char *texto, u16 fondo, u16 tinta, u16 borde, bool pulsado)
{
	if (!pulsado) ui_capsula(x, y + 2, w, h, w / 2, C_SOMBRA, C_SOMBRA, C_SOMBRA, 0);   // relieve
	int dy = pulsado ? 2 : 0;
	ui_capsula(x, y + dy, w, h, w / 2, fondo, fondo, borde, 2);
	char t[64];
	ui_recortar(t, sizeof(t), texto, w - 6);
	ui_texto_centrado(x, y + dy, w, h, t, tinta);
}
