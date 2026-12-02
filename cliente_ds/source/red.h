#pragma once
// Red de Mirezepam Lite: mismo protocolo cifrado que la version de 3DS (solo red local).
#include <nds.h>
#include <stdbool.h>
#include <stddef.h>

#define MZP_VERSION 4
#define MODELO_DS   2            // en el saludo: 0 Old 3DS, 1 New 3DS, 2 Nintendo DS

// PC -> DS
#define M_HELLO_H 0x01
#define M_FRAME   0x02
#define M_ESTADO  0x03
#define M_CURSOR  0x04
#define M_ATAJOS  0x05
// DS -> PC
#define M_HELLO_C 0x81
#define M_ACK     0x82
#define M_INPUT   0x83
#define M_TEXTO   0x84
#define M_CMD     0x85
#define M_RATON   0x86
#define M_COMBO   0x87
#define M_CONFIG  0x88

#define CFG_AUTO 1
#define CFG_MANDO 2
#define CFG_GATILLOS 8
#define CFG_RECORTES 32
#define CFG_CURSOR 64

#define CMD_MODO       5
#define CMD_SELECT     7
#define CMD_REFRESCAR  8
#define CMD_ABAJO_PANEL 9
#define CMD_ZOOM_MAS   12
#define CMD_ZOOM_MENOS 13

#define FR_RECORTES 1

u32  reloj_ms(void);
void entropia_mezclar(u32 v);             // anade "ruido" (tiempos, toques) al generador
void aleatorio(u8 *out, size_t n);

typedef struct {
	int    fd;
	u8     k_tx[32], k_rx[32];
	u64    ctr_tx, ctr_rx;
	u8    *rx;  size_t rx_len, rx_cap;
	u8    *msg; size_t msg_cap;
	u8    *tx;  size_t tx_cap;
	char   nombre_host[33];
	u32    ultimo_dato;               // reloj_ms() del ultimo byte recibido
} Conexion;

typedef void (*FnEstado)(const char *texto);

enum { ERR_OK = 0, ERR_RED = -2, ERR_CLAVE = -3, ERR_VERSION = -4 };

// Deriva la clave base (tarda un par de segundos en la DS; se guarda ya derivada)
void red_derivar_base(const char *clave, u8 base[32]);
// Conecta, hace el handshake cifrado. Devuelve ERR_OK o ERR_* con el motivo en 'err'.
int  con_abrir(Conexion *c, const char *ip, int puerto, const u8 base[32], FnEstado estado, char *err, size_t errlen);
int  con_enviar(Conexion *c, const void *datos, size_t n);
// 1 = mensaje listo en *msg, 0 = nada todavia, -1 = conexion perdida / datos corruptos
int  con_recibir(Conexion *c, u8 **msg, size_t *n);
void con_cerrar(Conexion *c);

typedef struct { char ip[16]; int puerto; char nombre[25]; } PcEncontrado;
// Busca PCs con Mirezepam en la red local (broadcast UDP). Devuelve cuantos encontro.
int  red_descubrir(int puerto, PcEncontrado *out, int max, int ms);
