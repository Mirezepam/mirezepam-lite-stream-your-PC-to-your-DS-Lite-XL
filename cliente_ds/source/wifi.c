#include <nds.h>
#include <dswifi9.h>
#include <wfc.h>
#include <stdio.h>
#include <string.h>

#include "config.h"
#include "pantallas.h"
#include "red.h"
#include "textos.h"
#include "wifi.h"

static char nombre[33];
static WlanAuthData auth;        // tiene que estar en RAM principal (no en la pila, que esta en DTCM)
static WlanBssDesc elegida;

bool wifi_iniciar(void)
{
	return Wifi_InitDefault(INIT_ONLY);
}

const char *wifi_nombre(void) { return nombre; }

static WlanBssAuthType tipo_de_mascara(unsigned m)
{
	return m ? (WlanBssAuthType)(31 - __builtin_clz(m)) : WlanBssAuthType_Open;
}

// Espera a que termine de conectar. true = conectado.
static bool esperar_conexion(int ms)
{
	u32 limite = reloj_ms() + ms;
	while (pmMainLoop() && reloj_ms() < limite) {
		swiWaitForVBlank();
		int s = Wifi_AssocStatus();
		if (s == ASSOCSTATUS_ASSOCIATED) return true;
		if (s == ASSOCSTATUS_DISCONNECTED && reloj_ms() + ms - 1500 > limite) return false;
	}
	return false;
}

// Busca redes. Devuelve la lista (de calico) y cuantas hay.
static WlanBssDesc *buscar(const char *solo_ssid, unsigned *n)
{
	static WlanBssScanFilter filtro;
	memset(&filtro, 0, sizeof(filtro));
	filtro.channel_mask = UINT32_MAX;
	memset(filtro.target_bssid, 0xff, 6);
	if (solo_ssid && solo_ssid[0]) {
		filtro.target_ssid_len = strlen(solo_ssid);
		memcpy(filtro.target_ssid, solo_ssid, filtro.target_ssid_len);
	}
	*n = 0;
	bool ok = wfcBeginScan(&filtro);
	WlanBssDesc *lista = NULL;
	u32 t0 = reloj_ms(), limite = t0 + 15000;
	// la busqueda arranca un poco despues: hasta entonces la lista que da es la vieja (vacia)
	while (ok && pmMainLoop() && wlmgrGetState() != WlMgrState_Scanning && reloj_ms() < t0 + 1500) swiWaitForVBlank();
	while (ok && pmMainLoop() && !(lista = wfcGetScanBssList(n)) && reloj_ms() < limite) swiWaitForVBlank();
	return lista;
}

bool wifi_conectar_auto(void)
{
	char txt[80];
	if (cfg.wifi_ssid[0]) {                       // la que se eligio a mano la otra vez
		snprintf(txt, sizeof(txt), tr(T_WIFI_GUARDADA), cfg.wifi_ssid);
		arriba_marca(txt, tr(T_WIFI_AYUDA));
		unsigned n;
		WlanBssDesc *l = buscar(cfg.wifi_ssid, &n);
		for (unsigned i = 0; l && i < n; i++) {
			if (l[i].ssid_len != strlen(cfg.wifi_ssid) || memcmp(l[i].ssid, cfg.wifi_ssid, l[i].ssid_len)) continue;
			elegida = l[i];
			elegida.auth_type = (WlanBssAuthType)cfg.wifi_tipo;
			memset(&auth, 0, sizeof(auth));
			memcpy(&auth, cfg.wifi_clave, cfg.wifi_clave_len > (int)sizeof(auth) ? (int)sizeof(auth) : cfg.wifi_clave_len);
			if (wfcBeginConnect(&elegida, &auth) && esperar_conexion(20000)) {
				snprintf(nombre, sizeof(nombre), "%s", cfg.wifi_ssid);
				return true;
			}
			break;
		}
	}
	// la que tenga guardada la consola (Configuracion de Nintendo WFC / ajustes de la DSi)
	arriba_marca(tr(T_WIFI_CONSOLA), tr(T_WIFI_AYUDA));
	wfcLoadFromNvram();
	if (wfcGetNumSlots() > 0 && wfcBeginAutoConnect() && esperar_conexion(25000)) {
		WfcConnSlot *s = wfcGetActiveSlot();
		snprintf(nombre, sizeof(nombre), "%.*s", s ? (int)s->ssid_len : 0, s ? s->ssid : "");
		if (!nombre[0]) snprintf(nombre, sizeof(nombre), "Wi-Fi");
		return true;
	}
	return false;
}

bool wifi_elegir(void)
{
	// para buscar redes hay que soltar la actual (la DS no busca mientras esta conectada)
	if (Wifi_AssocStatus() != ASSOCSTATUS_DISCONNECTED) {
		Wifi_DisconnectAP();
		u32 limite = reloj_ms() + 3000;
		while (Wifi_AssocStatus() != ASSOCSTATUS_DISCONNECTED && reloj_ms() < limite) swiWaitForVBlank();
	}
	nombre[0] = 0;
	for (;;) {
		arriba_marca(tr(T_WIFI_BUSCANDO), tr(T_WIFI_AYUDA));
		abajo_mensaje(tr(T_WIFI_BUSCANDO), NULL);
		unsigned n = 0;
		WlanBssDesc *l = buscar(NULL, &n);
		if (!l) n = 0;
		if (n > 16) n = 16;
		static char nombres[16][34], detalles[16][24];
		static char ssid_escrito[34];
		const char *items[16], *dets[16];
		for (unsigned i = 0; i < n; i++) {
			snprintf(nombres[i], sizeof(nombres[i]), "%.*s", l[i].ssid_len, l[i].ssid_len ? l[i].ssid : "?");
			WlanBssAuthType t = tipo_de_mascara(l[i].auth_mask);
			const char *seg = t == WlanBssAuthType_Open ? tr(T_WIFI_ABIERTA) : t <= WlanBssAuthType_WEP_128 ? "WEP" : "WPA";
			unsigned b = wlanCalcSignalStrength(l[i].rssi);        // 0..3 rayas de senal
			static const char *const senal[4] = { "○○○", "●○○", "●●○", "●●●" };
			snprintf(detalles[i], sizeof(detalles[i]), "%s %s", seg, senal[b]);
			items[i] = nombres[i];
			dets[i] = detalles[i];
		}
		arriba_marca(tr(T_WIFI_ELIGE), tr(T_WIFI_AYUDA));
		int k = elegir_lista(tr(T_WIFI_ELIGE), items, dets, n, tr(T_OTRA_VEZ), tr(T_WIFI_NOMBRE), tr(T_WIFI_NINGUNA));
		if (k == -1) return false;
		if (k == -2) continue;
		const char *nombre_red;
		if (k == -3) {
			// escribir el nombre: redes ocultas (o que no salieron en la lista)
			if (!pedir_texto("Wi-Fi", tr(T_WIFI_NOMBRE), ssid_escrito, sizeof(ssid_escrito), 0)) continue;
			arriba_marca(tr(T_WIFI_BUSCANDO), NULL);
			abajo_mensaje(tr(T_WIFI_BUSCANDO), NULL);
			unsigned m = 0;
			WlanBssDesc *d = buscar(ssid_escrito, &m);
			if (!d || !m) { abajo_mensaje(tr(T_WIFI_NINGUNA), "OK"); continue; }
			elegida = d[0];
			elegida.ssid_len = strlen(ssid_escrito);
			memcpy(elegida.ssid, ssid_escrito, elegida.ssid_len);
			nombre_red = ssid_escrito;
		} else {
			elegida = l[k];
			if (!elegida.ssid_len) continue;          // red oculta: hay que escribir su nombre
			nombre_red = nombres[k];
		}
		elegida.auth_type = tipo_de_mascara(elegida.auth_mask);
		memset(&auth, 0, sizeof(auth));
		int clave_len = 0;
		if (elegida.auth_type != WlanBssAuthType_Open) {
			static char clave[65];
			clave[0] = 0;
			for (;;) {
				if (!pedir_texto(nombre_red, tr(T_WIFI_CLAVE), clave, sizeof(clave), 0)) break;
				int len = strlen(clave);
				if (elegida.auth_type <= WlanBssAuthType_WEP_128) {
					if (len == 5) elegida.auth_type = WlanBssAuthType_WEP_40;
					else if (len == 13) elegida.auth_type = WlanBssAuthType_WEP_104;
					else if (len == 16) elegida.auth_type = WlanBssAuthType_WEP_128;
					else { abajo_mensaje(tr(T_WIFI_CLAVE_MAL), "OK"); continue; }
					memcpy(auth.wep_key, clave, len);
					clave_len = len;
				} else {
					if (len < 8 || len > 63) continue;
					arriba_marca(tr(T_WIFI_CALCULANDO), NULL);
					abajo_mensaje(tr(T_WIFI_CALCULANDO), NULL);
					wfcDeriveWpaKey(&auth, elegida.ssid, elegida.ssid_len, clave, len);
					clave_len = WLAN_WPA_PSK_LEN;
				}
				break;
			}
			memset(clave, 0, sizeof(clave));
			if (!clave_len) continue;
		}
		char txt[80];
		snprintf(txt, sizeof(txt), tr(T_WIFI_CONECTANDO), nombre_red);
		arriba_marca(txt, NULL);
		abajo_mensaje(txt, NULL);
		if (wfcBeginConnect(&elegida, &auth) && esperar_conexion(25000)) {
			snprintf(nombre, sizeof(nombre), "%s", nombre_red);
			snprintf(cfg.wifi_ssid, sizeof(cfg.wifi_ssid), "%s", nombre_red);
			cfg.wifi_tipo = elegida.auth_type;
			memcpy(cfg.wifi_clave, &auth, clave_len);
			cfg.wifi_clave_len = clave_len;
			config_guardar();
			return true;
		}
		abajo_mensaje(tr(T_WIFI_FALLO), "OK");
	}
}

