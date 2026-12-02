// Mirezepam Lite: escritorio remoto para Nintendo DS / DS Lite / DSi (solo red local).
// Habla con la misma app Mirezepam del PC que la version de 3DS.
#include <nds.h>
#include <dswifi9.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <string.h>

#include "config.h"
#include "pantallas.h"
#include "red.h"
#include "sesion.h"
#include "textos.h"
#include "ui.h"
#include "wifi.h"

static void estado_arriba(const char *t) { arriba_marca(t, NULL); abajo_mensaje(t, NULL); }

static bool ip_valida(const char *ip)
{
	int a, b, c, d;
	char resto;
	return sscanf(ip, "%d.%d.%d.%d%c", &a, &b, &c, &d, &resto) == 4 &&
	       a >= 0 && a < 256 && b >= 0 && b < 256 && c >= 0 && c < 256 && d >= 0 && d < 256;
}

// Conecta al PC de cfg (pidiendo la clave si hace falta). Devuelve el aviso para el menu.
static const char *conectar(char *aviso, size_t n)
{
	for (int intento = 0; intento < 3; intento++) {
		if (!cfg.pc_base_ok) {
			static char clave[40];
			clave[0] = 0;
#ifdef PRUEBA_CLAVE
			snprintf(clave, sizeof(clave), "%s", PRUEBA_CLAVE);
#else
			arriba_marca(cfg.pc_nombre[0] ? cfg.pc_nombre : cfg.pc_ip, tr(T_CLAVE_TIT));
			if (!pedir_texto(cfg.pc_nombre[0] ? cfg.pc_nombre : cfg.pc_ip, tr(T_CLAVE_TIT), clave, sizeof(clave), 0)) return NULL;
#endif
			estado_arriba(tr(T_PREPARANDO));
			red_derivar_base(clave, cfg.pc_base);
			memset(clave, 0, sizeof(clave));
			cfg.pc_base_ok = true;
		}
		Conexion c;
		char err[120];
		int r = con_abrir(&c, cfg.pc_ip, cfg.pc_puerto, cfg.pc_base, estado_arriba, err, sizeof(err));
		if (r == ERR_OK) {
			if (c.nombre_host[0]) snprintf(cfg.pc_nombre, sizeof(cfg.pc_nombre), "%s", c.nombre_host);
			config_guardar();
			const char *motivo = sesion_correr(&c);
			con_cerrar(&c);
			snprintf(aviso, n, "%s", motivo ? motivo : "");
			return aviso;
		}
		if (r == ERR_CLAVE) {                     // clave mala: pedirla otra vez
			cfg.pc_base_ok = false;
			config_guardar();
			abajo_mensaje(err, "OK");
#ifdef PRUEBA_CLAVE
			break;
#endif
			continue;
		}
		snprintf(aviso, n, "%s", err);
		return aviso;
	}
	return NULL;
}

static void escribir_ip(char *aviso, size_t n)
{
	char ip[16];
	snprintf(ip, sizeof(ip), "%s", cfg.pc_ip);
	if (!pedir_texto(tr(T_IP_MANUAL), tr(T_IP_TIT), ip, sizeof(ip), 1)) return;
	if (!ip_valida(ip)) { snprintf(aviso, n, "%s", tr(T_E_IP)); return; }
	if (strcmp(ip, cfg.pc_ip)) { cfg.pc_base_ok = false; cfg.pc_nombre[0] = 0; }
	snprintf(cfg.pc_ip, sizeof(cfg.pc_ip), "%s", ip);
	cfg.pc_puerto = 47900;
	conectar(aviso, n);
}

static void elegir_pc(char *aviso, size_t n)
{
	for (;;) {
		estado_arriba(tr(T_BUSCANDO_PC));
		static PcEncontrado pcs[8];
		int k = red_descubrir(47900, pcs, 8, 2500);
		static char nombres[8][26];
		const char *items[8], *dets[8];
		for (int i = 0; i < k; i++) {
			snprintf(nombres[i], sizeof(nombres[i]), "%s", pcs[i].nombre);
			items[i] = nombres[i];
			dets[i] = pcs[i].ip;
		}
		arriba_marca(tr(T_PC_ENCONTRADOS), tr(T_AYUDA_INICIO));
		int r = elegir_lista(tr(T_PC_ENCONTRADOS), items, dets, k, tr(T_OTRA_VEZ), tr(T_IP_MANUAL), tr(T_SIN_PC));
		if (r == -2) continue;
		if (r == -3) { escribir_ip(aviso, n); return; }
		if (r < 0) return;
		if (strcmp(pcs[r].ip, cfg.pc_ip) || pcs[r].puerto != cfg.pc_puerto) cfg.pc_base_ok = false;
		snprintf(cfg.pc_ip, sizeof(cfg.pc_ip), "%s", pcs[r].ip);
		snprintf(cfg.pc_nombre, sizeof(cfg.pc_nombre), "%s", pcs[r].nombre);
		cfg.pc_puerto = pcs[r].puerto > 0 ? pcs[r].puerto : 47900;
		conectar(aviso, n);
		return;
	}
}

int main(void)
{
	tickInit();                  // reloj del sistema (sin esto tickGetCount() vale siempre 0)
	ui_iniciar();
	textos_iniciar();
	entropia_mezclar(reloj_ms());
	config_cargar();
	keysSetRepeat(20, 6);

	arriba_marca(tr(T_WIFI_INICIANDO), tr(T_AYUDA_INICIO));
	abajo_mensaje(tr(T_WIFI_INICIANDO), NULL);
	if (!wifi_iniciar()) {
		abajo_mensaje(tr(T_WIFI_NO_ARRANCA), NULL);
		while (pmMainLoop()) swiWaitForVBlank();
		return 0;
	}
	entropia_mezclar(reloj_ms());
#if defined(PRUEBA_MENU) && PRUEBA_MENU == 5
	wifi_elegir();
#endif
	while (!wifi_conectar_auto() && !wifi_elegir()) { }

	static char aviso[160];
	aviso[0] = 0;
	if (!cfg_hay_sd) snprintf(aviso, sizeof(aviso), "%s", tr(T_SIN_SD));
#ifdef PRUEBA_MENU
	if (PRUEBA_MENU == 1) wifi_elegir();
	if (PRUEBA_MENU == 4) { static char a2[160]; elegir_pc(a2, sizeof(a2)); }
	if (PRUEBA_MENU == 2) { char ip[16] = "192.168.1."; pedir_texto(tr(T_IP_MANUAL), tr(T_IP_TIT), ip, sizeof(ip), 1); }
	if (PRUEBA_MENU == 3) { char k[40] = "k7qm-2x"; arriba_marca("Gaming PC", tr(T_CLAVE_TIT)); pedir_texto("Gaming PC", tr(T_CLAVE_TIT), k, sizeof(k), 0); }
#endif
#ifdef PRUEBA_IP
	snprintf(cfg.pc_ip, sizeof(cfg.pc_ip), "%s", PRUEBA_IP);
	cfg.pc_puerto = PRUEBA_PUERTO;
	cfg.pc_base_ok = false;
	conectar(aviso, sizeof(aviso));
#endif
	while (pmMainLoop()) {
		char info[80];
		struct in_addr ip = Wifi_GetIPInfo(NULL, NULL, NULL, NULL);
		snprintf(info, sizeof(info), "%s · %s", wifi_nombre(), inet_ntoa(ip));
		arriba_marca(info, tr(cfg.pc_ip[0] ? T_AYUDA_INICIO : T_AYUDA_INICIO));
		const char *pc = cfg.pc_ip[0] ? (cfg.pc_nombre[0] ? cfg.pc_nombre : cfg.pc_ip) : NULL;
		int op = menu_inicio(pc, wifi_nombre(), aviso);
		aviso[0] = 0;
		switch (op) {
		case 0: conectar(aviso, sizeof(aviso)); break;
		case 1: elegir_pc(aviso, sizeof(aviso)); break;
		case 2: escribir_ip(aviso, sizeof(aviso)); break;
		case 3:
			Wifi_DisconnectAP();
			while (!wifi_elegir()) { if (wifi_conectar_auto()) break; }
			break;
		}
	}
	return 0;
}
