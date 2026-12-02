#pragma once
// Dibujo por software para Mirezepam Lite. Todo se dibuja en un bufer en RAM y luego
// se copia a la pantalla de golpe durante el VBlank: nada de parpadeos ni lineas raras.
#include <nds.h>
#include <stdbool.h>

#define ANCHO 256
#define ALTO  192

// Colores 0xRRGGBB -> BGR555 de la DS (con el bit de opacidad)
#define RGB(c) ((u16)(0x8000 | ((((c) >> 19) & 31)) | ((((c) >> 11) & 31) << 5) | ((((c) >> 3) & 31) << 10)))

// Paleta "caja de medicamento" de Mirezepam
#define C_BLANCO     RGB(0xffffff)
#define C_AZUL       RGB(0x1e5aa8)
#define C_AZUL_OSC   RGB(0x123d78)
#define C_MARINO     RGB(0x0b2a57)
#define C_AZUL_CLARO RGB(0x3d8bd9)
#define C_CIELO      RGB(0x8ec1f2)
#define C_CELESTE    RGB(0xcfe3f8)
#define C_CELESTE2   RGB(0xeef3f9)
#define C_TINTA      RGB(0x14365f)
#define C_GRIS       RGB(0x5e7a9c)
#define C_GRIS_CLARO RGB(0xb4c3d6)
#define C_ROJO       RGB(0xc8424f)
#define C_ROJO_OSC   RGB(0x7e1e29)
#define C_VERDE      RGB(0x2f9e62)
#define C_VERDE_OSC  RGB(0x1e5f3d)
#define C_AMBAR      RGB(0xf2b632)
#define C_SOMBRA     RGB(0xbccbdd)
#define C_NEGRO      RGB(0x000000)

enum { ARRIBA = 0, ABAJO = 1 };

void ui_iniciar(void);
void ui_destino(int pantalla);          // a partir de aqui se dibuja en esa pantalla
u16 *ui_lienzo(int pantalla);           // bufer de esa pantalla (256x192)
void ui_sucio(int pantalla, int y0, int y1);   // filas [y0, y1) a copiar en el proximo presentar
bool ui_presentar(void);                // espera al VBlank y copia solo lo que cambio (false: nada que copiar)
void ui_copiar_ya(int pantalla, int x, int y, int w, int h);   // copia un trozo ahora (video)

void ui_rect(int x, int y, int w, int h, u16 c);
void ui_borde(int x, int y, int w, int h, u16 c);
void ui_redondeado(int x, int y, int w, int h, int r, u16 c);
void ui_capsula(int x, int y, int w, int h, int parte, u16 ci, u16 cd, u16 borde, int grosor);
void ui_pastilla_pixel(int x, int y, int escala);
void ui_franjas(int y, int alto);       // franja de cuadros azules (cabecera)

void ui_texto(int x, int y, const char *s, u16 c);
int  ui_ancho_texto(const char *s);
void ui_texto_grande(int x, int y, const char *s, u16 c, int escala);   // texto ampliado (titulos)
void ui_texto_centrado(int x, int y, int w, int h, const char *s, u16 c);
void ui_texto_der(int xder, int y, const char *s, u16 c);
// Parte el texto en lineas de ancho 'w'. Devuelve cuantas lineas uso.
int  ui_parrafo(int x, int y, int w, const char *s, u16 c, int max_lineas, int interlineado, bool centrado);
// Recorta un texto con "…" para que quepa en 'w'
void ui_recortar(char *dst, size_t n, const char *s, int w);

// Boton de estilo: pastilla con texto centrado
void ui_boton(int x, int y, int w, int h, const char *texto, u16 fondo, u16 tinta, u16 borde, bool pulsado);
