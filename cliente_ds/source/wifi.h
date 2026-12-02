#pragma once
#include <stdbool.h>

bool wifi_iniciar(void);
// Conecta solo: primero la red elegida antes en Mirezepam Lite, si no, la guardada en la consola.
bool wifi_conectar_auto(void);
// Lista de redes para elegir a mano (y pedir la contrasena). true = conectado.
bool wifi_elegir(void);
// Nombre de la red actual (o "")
const char *wifi_nombre(void);
