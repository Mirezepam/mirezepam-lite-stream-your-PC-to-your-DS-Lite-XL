#include <nds.h>
#include <dswifi9.h>
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <time.h>

#include "monocypher.h"
#include "red.h"
#include "textos.h"

#define MAX_REG  (192 * 1024)     // un cuadro entero de la DS cabe de sobra (~10-25 KB)
#define KDF_ITER 16384

// --------------------------------------------------------------- reloj ----
u32 reloj_ms(void)
{
	return (u32)(tickGetCount() * 1000ull / TICK_FREQ);
}

// ------------------------------------------------------------- azar ----
// La DS no tiene generador de azar: se mezclan tiempos (de toques, de la red, del arranque),
// la hora, la MAC... con BLAKE2b. Solo hace falta para el nonce de sesion (el PC pone el suyo).
static crypto_blake2b_ctx azar;
static bool azar_listo;

void entropia_mezclar(u32 v)
{
	if (!azar_listo) {
		crypto_blake2b_init(&azar, 64);
		azar_listo = true;
	}
	u32 d[4] = { v, (u32)tickGetCount(), REG_VCOUNT, (u32)time(NULL) };
	crypto_blake2b_update(&azar, (const u8 *)d, sizeof(d));
}

void aleatorio(u8 *out, size_t n)
{
	entropia_mezclar(Wifi_GetIP());
	crypto_blake2b_ctx copia = azar;
	u8 h[64];
	crypto_blake2b_final(&copia, h);
	memcpy(out, h, n < 64 ? n : 64);
	entropia_mezclar(h[0] | h[1] << 8 | h[2] << 16 | (u32)h[3] << 24);   // nunca repetir
	crypto_wipe(h, sizeof(h));
}

// ------------------------------------------------------------ cripto ----
void red_derivar_base(const char *clave, u8 out[32])
{
	static const char pre[] = "mirezepam-kdf-v1";
	char limpia[65];
	size_t n = 0;
	// guiones, espacios y mayusculas no cuentan (el PC la muestra como k7qm-2xpd-9hwa)
	for (const char *p = clave; *p && n < sizeof(limpia) - 1; p++) {
		if (*p == ' ' || *p == '-' || *p == '\t') continue;
		limpia[n++] = (*p >= 'A' && *p <= 'Z') ? *p + 32 : *p;
	}
	limpia[n] = 0;
	crypto_blake2b_ctx ctx;
	u8 h[32], t[32];
	crypto_blake2b_init(&ctx, 32);
	crypto_blake2b_update(&ctx, (const u8 *)pre, sizeof(pre) - 1);
	crypto_blake2b_update(&ctx, (const u8 *)limpia, n);
	crypto_blake2b_final(&ctx, h);
	for (int i = 0; i < KDF_ITER; i++) {
		crypto_blake2b(t, 32, h, 32);
		memcpy(h, t, 32);
	}
	memcpy(out, h, 32);
	crypto_wipe(h, 32);
	crypto_wipe(t, 32);
}

static void derivar(const u8 base[32], const char *dir, const u8 nc[16], const u8 nh[16], u8 out[32])
{
	u8 m[35];
	memcpy(m, dir, 3);
	memcpy(m + 3, nc, 16);
	memcpy(m + 19, nh, 16);
	crypto_blake2b_keyed(out, 32, base, 32, m, sizeof(m));
}

static void nonce_de(u8 n[12], u64 ctr)
{
	memset(n, 0, 4);
	for (int i = 0; i < 8; i++) n[4 + i] = (u8)(ctr >> (8 * i));
}

// ---------------------------------------------------------- sockets ----
static void no_bloquear(int fd)
{
	int uno = 1;
	ioctl(fd, FIONBIO, &uno);
}

static bool hay_que_esperar(int r)
{
	return r < 0 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINPROGRESS);
}

static int enviar_todo(int fd, const u8 *d, size_t n)
{
	u32 limite = reloj_ms() + 10000;
	while (n) {
		int r = send(fd, d, n, 0);
		if (r > 0) { d += r; n -= r; continue; }
		if (hay_que_esperar(r) && reloj_ms() < limite) { swiWaitForVBlank(); continue; }
		return -1;
	}
	return 0;
}

static int leer_exacto(int fd, u8 *d, size_t n, int ms)
{
	u32 limite = reloj_ms() + ms;
	while (n) {
		int r = recv(fd, d, n, 0);
		if (r > 0) { d += r; n -= r; continue; }
		if (r == 0) return -1;
		if (!hay_que_esperar(r) || reloj_ms() > limite) return -1;
		swiWaitForVBlank();
	}
	return 0;
}

static int leer_linea(int fd, char *buf, size_t tam, int ms)
{
	size_t i = 0;
	while (i + 1 < tam) {
		u8 ch;
		if (leer_exacto(fd, &ch, 1, ms) < 0) return -1;
		if (ch == '\n') break;
		if (ch != '\r') buf[i++] = (char)ch;
	}
	buf[i] = 0;
	return 0;
}

static int fallar(Conexion *c, int codigo)
{
	con_cerrar(c);
	return codigo;
}

int con_abrir(Conexion *c, const char *ip, int puerto, const u8 base[32], FnEstado estado, char *err, size_t errlen)
{
	memset(c, 0, sizeof(*c));
	c->fd = -1;
	c->rx_cap = MAX_REG + 64;
	c->rx = malloc(c->rx_cap);
	c->msg_cap = MAX_REG;
	c->msg = malloc(c->msg_cap);
	c->tx_cap = 1024;
	c->tx = malloc(c->tx_cap);
	if (!c->rx || !c->msg || !c->tx) {
		snprintf(err, errlen, "%s", tr(T_E_MEMORIA));
		return fallar(c, ERR_RED);
	}

	char txt[96];
	snprintf(txt, sizeof(txt), tr(T_CONECTANDO), ip);
	estado(txt);
	struct sockaddr_in sa;
	memset(&sa, 0, sizeof(sa));
	sa.sin_family = AF_INET;
	sa.sin_port = htons(puerto);
	sa.sin_addr.s_addr = inet_addr(ip);
	c->fd = socket(AF_INET, SOCK_STREAM, 0);
	if (c->fd < 0 || connect(c->fd, (struct sockaddr *)&sa, sizeof(sa)) < 0) {
		snprintf(err, errlen, tr(T_E_CONECTAR), ip);
		return fallar(c, ERR_RED);
	}
	int uno = 1;
#ifdef TCP_NODELAY
	setsockopt(c->fd, IPPROTO_TCP, TCP_NODELAY, &uno, sizeof(uno));
#endif
	(void)uno;
	no_bloquear(c->fd);
	entropia_mezclar(reloj_ms());

	const char *saludo = "MZP1 client directo\n";
	char linea[64];
	if (enviar_todo(c->fd, (const u8 *)saludo, strlen(saludo)) < 0 ||
	    leer_linea(c->fd, linea, sizeof(linea), 8000) < 0 || strcmp(linea, "OK PAIRED") != 0) {
		snprintf(err, errlen, tr(T_E_CONECTAR), ip);
		return fallar(c, ERR_RED);
	}

	estado(tr(T_VERIFICANDO));
	u8 nc[16], nh[16];
	aleatorio(nc, sizeof(nc));
	if (enviar_todo(c->fd, nc, 16) < 0 || leer_exacto(c->fd, nh, 16, 8000) < 0) {
		snprintf(err, errlen, "%s", tr(T_E_CORTADO));
		return fallar(c, ERR_RED);
	}
	derivar(base, "c2h", nc, nh, c->k_tx);
	derivar(base, "h2c", nc, nh, c->k_rx);

	u8 hola[4] = { M_HELLO_C, MZP_VERSION, MODELO_DS, 0 };
	con_enviar(c, hola, sizeof(hola));
	u32 limite = reloj_ms() + 10000;
	for (;;) {
		u8 *m; size_t n;
		int r = con_recibir(c, &m, &n);
		if (r < 0 || reloj_ms() > limite) {
			snprintf(err, errlen, "%s", tr(T_E_CLAVE));
			return fallar(c, ERR_CLAVE);
		}
		if (r == 1) {
			if (n < 2 || m[0] != M_HELLO_H) {
				snprintf(err, errlen, "%s", tr(T_E_CORTADO));
				return fallar(c, ERR_RED);
			}
			if (m[1] != MZP_VERSION) {
				snprintf(err, errlen, "%s", tr(T_E_VERSION));
				return fallar(c, ERR_VERSION);
			}
			size_t ln = n - 2 < 24 ? n - 2 : 24;
			memcpy(c->nombre_host, m + 2, ln);
			c->nombre_host[ln] = 0;
			return ERR_OK;
		}
		swiWaitForVBlank();
	}
}

int con_enviar(Conexion *c, const void *datos, size_t n)
{
	if (c->fd < 0) return -1;
	if (20 + n > c->tx_cap) {
		u8 *nuevo = realloc(c->tx, 20 + n);
		if (!nuevo) return -1;
		c->tx = nuevo;
		c->tx_cap = 20 + n;
	}
	u8 *t = c->tx;
	t[0] = n; t[1] = n >> 8; t[2] = n >> 16; t[3] = n >> 24;
	u8 nonce[12];
	nonce_de(nonce, c->ctr_tx++);
	crypto_aead_ctx ctx;
	crypto_aead_init_ietf(&ctx, c->k_tx, nonce);
	crypto_aead_write(&ctx, t + 20, t + 4, NULL, 0, datos, n);
	return enviar_todo(c->fd, t, 20 + n);
}

int con_recibir(Conexion *c, u8 **msg, size_t *n)
{
	if (c->fd < 0) return -1;
	while (c->rx_len < c->rx_cap) {
		int r = recv(c->fd, c->rx + c->rx_len, c->rx_cap - c->rx_len, 0);
		if (r > 0) { c->rx_len += r; c->ultimo_dato = reloj_ms(); continue; }
		if (r == 0) return -1;
		if (hay_que_esperar(r)) break;
		return -1;
	}
	if (c->rx_len < 4) return 0;
	u8 *p = c->rx;
	size_t largo = p[0] | (p[1] << 8) | (p[2] << 16) | ((size_t)p[3] << 24);
	if (largo > MAX_REG) return -1;
	if (c->rx_len < 20 + largo) return 0;
	u8 nonce[12];
	nonce_de(nonce, c->ctr_rx++);
	crypto_aead_ctx ctx;
	crypto_aead_init_ietf(&ctx, c->k_rx, nonce);
	if (crypto_aead_read(&ctx, c->msg, p + 4, NULL, 0, p + 20, largo) != 0) return -1;
	size_t resto = c->rx_len - (20 + largo);
	if (resto) memmove(c->rx, c->rx + 20 + largo, resto);
	c->rx_len = resto;
	*msg = c->msg;
	*n = largo;
	return 1;
}

void con_cerrar(Conexion *c)
{
	if (c->fd >= 0) closesocket(c->fd);
	c->fd = -1;
	free(c->rx);  c->rx = NULL;
	free(c->msg); c->msg = NULL;
	free(c->tx);  c->tx = NULL;
	crypto_wipe(c->k_tx, 32);
	crypto_wipe(c->k_rx, 32);
}

// ------------------------------------------------------ descubrimiento ----
int red_descubrir(int puerto, PcEncontrado *out, int max, int ms)
{
	int fd = socket(AF_INET, SOCK_DGRAM, 0);
	if (fd < 0) return 0;
	int uno = 1;
	setsockopt(fd, SOL_SOCKET, SO_BROADCAST, &uno, sizeof(uno));
	struct sockaddr_in yo;
	memset(&yo, 0, sizeof(yo));
	yo.sin_family = AF_INET;
	yo.sin_port = htons(puerto + 7);       // puerto fijo y conocido para la respuesta
	yo.sin_addr.s_addr = INADDR_ANY;
	bind(fd, (struct sockaddr *)&yo, sizeof(yo));
	no_bloquear(fd);

	// a 255.255.255.255 y al broadcast de la subred, por si el router filtra uno
	struct in_addr mascara;
	struct in_addr mi_ip = Wifi_GetIPInfo(NULL, &mascara, NULL, NULL);
	u32 destinos[2] = { 0xFFFFFFFF, mi_ip.s_addr | ~mascara.s_addr };
	int n = 0;
	u32 limite = reloj_ms() + ms, proximo = 0;
	while (n < max && reloj_ms() < limite) {
		if (reloj_ms() >= proximo) {          // repetir el aviso cada 600 ms (la DS puede perder paquetes)
			for (int d = 0; d < 2; d++) {
				struct sockaddr_in a;
				memset(&a, 0, sizeof(a));
				a.sin_family = AF_INET;
				a.sin_port = htons(puerto);
				a.sin_addr.s_addr = destinos[d];
				sendto(fd, "MZP1?", 5, 0, (struct sockaddr *)&a, sizeof(a));
			}
			proximo = reloj_ms() + 600;
		}
		char buf[64];
		struct sockaddr_in de;
		socklen_t dl = sizeof(de);
		int r = recvfrom(fd, buf, sizeof(buf) - 1, 0, (struct sockaddr *)&de, &dl);
		if (r < 6 || memcmp(buf, "MZP1 ", 5) != 0) { swiWaitForVBlank(); continue; }
		buf[r] = 0;
		char ip[16];
		snprintf(ip, sizeof(ip), "%s", inet_ntoa(de.sin_addr));
		bool repetido = false;
		for (int i = 0; i < n; i++) if (!strcmp(out[i].ip, ip)) repetido = true;
		if (repetido) continue;
		PcEncontrado *p = &out[n++];
		snprintf(p->ip, sizeof(p->ip), "%s", ip);
		p->puerto = atoi(buf + 5);
		const char *nom = strchr(buf + 5, ' ');
		snprintf(p->nombre, sizeof(p->nombre), "%s", nom ? nom + 1 : "PC");
	}
	closesocket(fd);
	return n;
}
