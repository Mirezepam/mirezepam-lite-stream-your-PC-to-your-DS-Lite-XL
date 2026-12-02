#include <string.h>

#include "tjpgd.h"
#include "ui.h"
#include "video.h"

// --------------------------------------------------------------- JPEG ----
typedef struct { const u8 *p; size_t n, pos; int x0, y0; u16 *lienzo; } Fuente;

static size_t entrada(JDEC *jd, u8 *buf, size_t n)
{
	Fuente *f = jd->device;
	if (n > f->n - f->pos) n = f->n - f->pos;
	if (buf) memcpy(buf, f->p + f->pos, n);
	f->pos += n;
	return n;
}

// TJpgDec entrega bloques (MCU) ya en el formato de color de la DS: se copian al bufer
static int salida(JDEC *jd, void *bm, JRECT *r)
{
	Fuente *f = jd->device;
	const u16 *src = bm;
	int w = r->right - r->left + 1;
	int x = f->x0 + r->left;
	if (x + w > ANCHO) w = ANCHO - x;
	for (int y = r->top; y <= r->bottom; y++) {
		int yy = f->y0 + y;
		if (yy < ALTO && w > 0) memcpy(f->lienzo + yy * ANCHO + x, src, w * 2);
		src += r->right - r->left + 1;
	}
	return 1;
}

static u8 pool[12 * 1024] __attribute__((aligned(4)));

bool video_trozo(int fila, int filas, int x0, int ancho, const u8 *jpeg, size_t n)
{
	if (fila < 0 || x0 < 0 || fila + filas > ALTO || x0 + ancho > ANCHO) return false;
	Fuente f = { jpeg, n, 0, x0, fila, ui_lienzo(ARRIBA) };
	JDEC jd;
	if (jd_prepare(&jd, entrada, pool, sizeof(pool), &f) != JDR_OK) return false;
	JRESULT r = jd_decomp(&jd, salida, 0);
	// se copia a la pantalla el trozo ya terminado (nunca se ve a medio pintar)
	ui_copiar_ya(ARRIBA, x0, fila, ancho, filas);
	return r == JDR_OK;
}

static volatile bool cur_pendiente, cur_oculto = true;
static volatile int cur_x, cur_y;

// En el VBlank (la pantalla no se esta dibujando): mover el sprite aqui = sin cortes
static void al_vblank(void)
{
	if (!cur_pendiente) return;
	if (!cur_oculto) oamSetXY(&oamMain, 0, cur_x, cur_y);
	oamSetHidden(&oamMain, 0, cur_oculto);
	oamUpdate(&oamMain);
	cur_pendiente = false;
}

void video_iniciar(void)
{
	ui_destino(ARRIBA);
	ui_rect(0, 0, ANCHO, ALTO, C_NEGRO);
	ui_presentar();
	// cursor: sprite de 16x16 de 256 colores (el hardware lo dibuja encima, gratis)
	static const char *const FLECHA[13] = {
		"B.......", "BB......", "BWB.....", "BWWB....", "BWWWB...", "BWWWWB..", "BWWWWWB.",
		"BWWWWWWB", "BWWWBBBB", "BWBWB...", "BB.BWB..", "B...BWB.", ".....BB.",
	};
	oamInit(&oamMain, SpriteMapping_1D_32, false);
	u16 *gfx = oamAllocateGfx(&oamMain, SpriteSize_16x16, SpriteColorFormat_256Color);
	SPRITE_PALETTE[1] = RGB(0x0b2a57);   // borde marino
	SPRITE_PALETTE[2] = RGB(0xffffff);
	// 256 colores: tiles de 8x8, 1 byte por pixel, el sprite de 16x16 son 4 tiles (1D)
	static u8 px[16 * 16];
	memset(px, 0, sizeof(px));
	for (int y = 0; y < 13; y++)
		for (int x = 0; x < 8; x++) {
			char c = FLECHA[y][x];
			int tile = (y / 8) * 2 + (x / 8);
			px[tile * 64 + (y % 8) * 8 + (x % 8)] = c == 'B' ? 1 : c == 'W' ? 2 : 0;
		}
	DC_FlushRange(px, sizeof(px));       // el DMA lee la RAM, no la cache
	dmaCopy(px, gfx, sizeof(px));
	oamSet(&oamMain, 0, 0, 0, 0, 0, SpriteSize_16x16, SpriteColorFormat_256Color, gfx, -1, false, true,
	       false, false, false);
	oamUpdate(&oamMain);
	irqSet(IRQ_VBLANK, al_vblank);
	irqEnable(IRQ_VBLANK);
}

void video_fin(void)
{
	cur_oculto = true;
	cur_pendiente = true;
}

void cursor_poner(int x, int y)
{
	bool oculto = x <= -1000 || x >= ANCHO || y >= ALTO || x < -16 || y < -16;
	cur_x = x;
	cur_y = y;
	cur_oculto = oculto;
	cur_pendiente = true;
}
