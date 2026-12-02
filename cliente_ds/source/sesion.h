#pragma once
#include <stddef.h>
#include "red.h"

// Corre la sesion hasta que el usuario sale o se corta. Devuelve NULL si salio el usuario,
// o el motivo del corte (texto traducido).
const char *sesion_correr(Conexion *c);
