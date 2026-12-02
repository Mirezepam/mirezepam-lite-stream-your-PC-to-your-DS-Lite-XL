#pragma once
// Pantallas de menu de Mirezepam Lite (fuera de la sesion)
#include <nds.h>
#include <stdbool.h>

// Pantalla de arriba con la marca y un estado (titulo grande + texto de ayuda)
void arriba_marca(const char *estado, const char *ayuda);
// Mensaje en la pantalla de abajo (con o sin boton). Si 'boton' no es NULL espera a que lo toquen (o A).
void abajo_mensaje(const char *texto, const char *boton);

// Lista para elegir (redes, PCs). Devuelve el indice, -1 = Volver (B), -2 = boton extra 1, -3 = boton extra 2.
int elegir_lista(const char *titulo, const char *const *items, const char *const *detalles, int n,
                 const char *extra1, const char *extra2, const char *vacio);

// Pide un texto con el teclado. modo: 0 texto, 1 numerico (IP). Devuelve false si volvio atras.
bool pedir_texto(const char *cabecera, const char *titulo, char *buf, size_t tam, int modo);

// Menu de inicio. Devuelve 0 = conectar al ultimo PC, 1 = buscar, 2 = escribir IP, 3 = cambiar Wi-Fi
int menu_inicio(const char *pc, const char *wifi, const char *aviso);

// Lee el tactil y los botones (con un VBlank). toca/x/y del tactil.
void leer_entrada(bool *toca, int *x, int *y);
