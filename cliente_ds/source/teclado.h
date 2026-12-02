#pragma once
// Teclado en la pantalla tactil (se usa en los menus y durante la sesion)
#include <nds.h>
#include <stdbool.h>

#define TEC_Y 72                 // el teclado ocupa la pantalla de abajo desde aqui

enum { TEC_LETRAS = 0, TEC_MAYUS, TEC_SIMBOLOS, TEC_NUMEROS };
enum { K_NADA = 0, K_SHIFT = -1, K_BORRAR = -2, K_OK = -3, K_CAPA = -4, K_ENTER = -5 };

typedef struct {
	int capa;
	int pulsada;                 // tecla resaltada mientras el dedo esta encima (-1 = ninguna)
	bool tocaba;
	bool sesion;                 // en la sesion: la tecla OK es "Enter" y hay que cerrar aparte
} Teclado;

void teclado_iniciar(Teclado *t, int capa, bool sesion);
void teclado_dibujar(Teclado *t);
// Procesa el tactil. Devuelve el codigo de la tecla al SOLTARLA (letra UTF-8 en 'letra'),
// o K_NADA. Cambia de capa el solo (shift / simbolos).
int  teclado_toque(Teclado *t, bool toca, int x, int y, char letra[8]);
