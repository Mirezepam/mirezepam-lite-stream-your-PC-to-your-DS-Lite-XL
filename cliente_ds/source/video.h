#pragma once
#include <nds.h>
#include <stdbool.h>
#include <stddef.h>

void video_iniciar(void);           // pantalla de arriba en negro y cursor listo (al empezar la sesion)
void video_fin(void);               // esconde el cursor
// Decodifica un JPEG en el trozo (x0, fila) de la pantalla de arriba. Devuelve false si esta roto.
bool video_trozo(int fila, int filas, int x0, int ancho, const u8 *jpeg, size_t n);
void cursor_poner(int x, int y);    // x <= -1000: esconder
