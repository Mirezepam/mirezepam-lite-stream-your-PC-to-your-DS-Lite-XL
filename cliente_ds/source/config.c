#include <fat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"

#define RUTA "/mirezepam_lite.txt"

Config cfg;
bool cfg_hay_sd;

static void a_hex(char *d, const u8 *b, int n)
{
	static const char h[] = "0123456789abcdef";
	for (int i = 0; i < n; i++) { d[2 * i] = h[b[i] >> 4]; d[2 * i + 1] = h[b[i] & 15]; }
	d[2 * n] = 0;
}

static int de_hex(u8 *b, const char *s, int max)
{
	int n = 0;
	while (s[0] && s[1] && n < max) {
		char t[3] = { s[0], s[1], 0 };
		b[n++] = (u8)strtol(t, NULL, 16);
		s += 2;
	}
	return n;
}

static void copiar(char *d, size_t n, const char *s) { snprintf(d, n, "%s", s); }

void config_cargar(void)
{
	memset(&cfg, 0, sizeof(cfg));
	cfg.pc_puerto = 47900;
	cfg_hay_sd = fatInitDefault();
	if (!cfg_hay_sd) return;
	FILE *f = fopen(RUTA, "r");
	if (!f) return;
	char linea[160];
	while (fgets(linea, sizeof(linea), f)) {
		linea[strcspn(linea, "\r\n")] = 0;
		char *eq = strchr(linea, '=');
		if (!eq) continue;
		*eq = 0;
		const char *k = linea, *v = eq + 1;
		if      (!strcmp(k, "wifi"))       copiar(cfg.wifi_ssid, sizeof(cfg.wifi_ssid), v);
		else if (!strcmp(k, "wifi_tipo"))  cfg.wifi_tipo = atoi(v);
		else if (!strcmp(k, "wifi_clave")) cfg.wifi_clave_len = de_hex(cfg.wifi_clave, v, 32);
		else if (!strcmp(k, "pc"))         copiar(cfg.pc_nombre, sizeof(cfg.pc_nombre), v);
		else if (!strcmp(k, "ip"))         copiar(cfg.pc_ip, sizeof(cfg.pc_ip), v);
		else if (!strcmp(k, "puerto"))     cfg.pc_puerto = atoi(v);
		else if (!strcmp(k, "clave_pc"))   cfg.pc_base_ok = de_hex(cfg.pc_base, v, 32) == 32;
		else if (!strcmp(k, "mando"))      cfg.mando = atoi(v);
		else if (!strcmp(k, "auto"))       cfg.auto_prueba = atoi(v);
	}
	fclose(f);
	if (cfg.pc_puerto <= 0 || cfg.pc_puerto > 65535) cfg.pc_puerto = 47900;
}

void config_guardar(void)
{
	if (!cfg_hay_sd) return;
	FILE *f = fopen(RUTA, "w");
	if (!f) return;
	char hex[65];
	fprintf(f, "# Mirezepam Lite\n");
	fprintf(f, "wifi=%s\nwifi_tipo=%d\n", cfg.wifi_ssid, cfg.wifi_tipo);
	a_hex(hex, cfg.wifi_clave, cfg.wifi_clave_len);
	fprintf(f, "wifi_clave=%s\n", hex);
	fprintf(f, "pc=%s\nip=%s\npuerto=%d\n", cfg.pc_nombre, cfg.pc_ip, cfg.pc_puerto);
	if (cfg.pc_base_ok) { a_hex(hex, cfg.pc_base, 32); fprintf(f, "clave_pc=%s\n", hex); }
	fprintf(f, "mando=%d\n", cfg.mando ? 1 : 0);
	if (cfg.auto_prueba) fprintf(f, "auto=%d\n", cfg.auto_prueba);
	fclose(f);
}
