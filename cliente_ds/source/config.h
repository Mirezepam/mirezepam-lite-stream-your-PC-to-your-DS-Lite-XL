#pragma once
// Ajustes de Mirezepam Lite, en un archivo de texto en la SD (si hay)
#include <nds.h>
#include <stdbool.h>

typedef struct {
	// Wi-Fi elegida a mano (si esta vacia se usa la que tenga guardada la consola)
	char wifi_ssid[33];
	int  wifi_tipo;              // WlanBssAuthType
	u8   wifi_clave[32];         // PMK de WPA (ya derivada) o clave WEP
	int  wifi_clave_len;
	// ultimo PC
	char pc_nombre[33];
	char pc_ip[16];
	int  pc_puerto;
	u8   pc_base[32];            // clave del PC ya derivada (no se guarda la clave en claro)
	bool pc_base_ok;
	// preferencias
	bool mando;                  // empezar en modo mando
	// pruebas en el emulador
	int  auto_prueba;
} Config;

extern Config cfg;
extern bool cfg_hay_sd;

void config_cargar(void);
void config_guardar(void);
