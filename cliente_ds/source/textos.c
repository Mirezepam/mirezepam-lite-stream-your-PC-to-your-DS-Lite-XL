#include <nds.h>

#include "textos.h"

static int es;

static const char *const T[T_N][2] = {
	[T_SUB]            = { "Your PC on the DS", "Tu PC en la DS" },
	[T_VERSION]        = { "Lite v0.1", "Lite v0.1" },
	[T_WIFI_INICIANDO] = { "Starting Wi-Fi…", "Encendiendo el Wi-Fi…" },
	[T_WIFI_GUARDADA]  = { "Connecting to %s…", "Conectando a %s…" },
	[T_WIFI_CONSOLA]   = { "Trying the console's Wi-Fi…", "Probando el Wi-Fi de la consola…" },
	[T_WIFI_BUSCANDO]  = { "Looking for Wi-Fi…", "Buscando Wi-Fi…" },
	[T_WIFI_ELIGE]     = { "Choose your Wi-Fi", "Elige tu Wi-Fi" },
	[T_WIFI_NINGUNA]   = { "No networks found.", "No se encontró ninguna red." },
	[T_WIFI_CLAVE]     = { "Wi-Fi password", "Contraseña del Wi-Fi" },
	[T_WIFI_CALCULANDO]= { "Preparing the password (only the first time, ~20 s)…", "Preparando la contraseña (solo la primera vez, ~20 s)…" },
	[T_WIFI_CONECTANDO]= { "Connecting to %s…", "Conectando a %s…" },
	[T_WIFI_FALLO]     = { "Couldn't connect to the Wi-Fi.", "No se pudo conectar al Wi-Fi." },
	[T_WIFI_ABIERTA]   = { "open", "abierta" },
	[T_WIFI_CLAVE_MAL] = { "WEP keys are 5, 13 or 16 characters.", "Las claves WEP tienen 5, 13 o 16 letras." },
	[T_WIFI_NO_ARRANCA]= { "The Wi-Fi didn't start. Turn the console off and on.", "El Wi-Fi no arrancó. Apaga y enciende la consola." },
	[T_WIFI_AYUDA]     = { "The DS only sees 2.4 GHz networks (802.11b).", "La DS solo ve redes de 2,4 GHz (802.11b)." },
	[T_WIFI_NOMBRE]    = { "Type name", "Otra red" },
	[T_BUSCAR_PC]      = { "Find my PC", "Buscar mi PC" },
	[T_BUSCANDO_PC]    = { "Looking for PCs with Mirezepam…", "Buscando PCs con Mirezepam…" },
	[T_SIN_PC]         = { "No PC found. Open the Mirezepam app on the PC (same Wi-Fi) or type its IP.",
	                       "No encontré ningún PC. Abre la app Mirezepam en el PC (misma Wi-Fi) o escribe su IP." },
	[T_IP_MANUAL]      = { "Type IP", "Escribir IP" },
	[T_IP_TIT]         = { "PC address (IP), e.g. 192.168.1.20", "Dirección del PC (IP), ej. 192.168.1.20" },
	[T_CLAVE_TIT]      = { "Key shown on the PC", "Clave que muestra el PC" },
	[T_CONECTAR]       = { "Connect", "Conectar" },
	[T_CAMBIAR_WIFI]   = { "Wi-Fi", "Wi-Fi" },
	[T_PC_ENCONTRADOS] = { "Choose your PC", "Elige tu PC" },
	[T_OTRA_VEZ]       = { "Refresh", "Actualizar" },
	[T_VOLVER]         = { "Back", "Volver" },
	[T_LISTO]          = { "OK", "Listo" },
	[T_BORRAR]         = { "Del", "Borrar" },
	[T_ESPACIO]        = { "space", "espacio" },
	[T_PREPARANDO]     = { "Preparing the key…", "Preparando la clave…" },
	[T_CONECTANDO]     = { "Connecting to %s…", "Conectando a %s…" },
	[T_VERIFICANDO]    = { "Checking the key…", "Comprobando la clave…" },
	[T_E_CONECTAR]     = { "%s doesn't answer. Is Mirezepam open on the PC?", "%s no responde. ¿Está abierto Mirezepam en el PC?" },
	[T_E_CLAVE]        = { "Wrong key. Check the key shown on the PC.", "Clave incorrecta. Revisa la que muestra el PC." },
	[T_E_VERSION]      = { "The PC app is a different version. Update it.", "La app del PC es de otra versión. Actualízala." },
	[T_E_CORTADO]      = { "The connection was cut. Try again.", "Se cortó la conexión. Prueba otra vez." },
	[T_E_PERDIDA]      = { "Connection lost.", "Se perdió la conexión." },
	[T_E_MEMORIA]      = { "Out of memory.", "No hay memoria." },
	[T_E_IP]           = { "That IP isn't valid.", "Esa IP no es válida." },
	[T_TRACK]          = { "Drag: move\nTap: click\nHold: right click", "Arrastra: mover\nToca: clic\nMantén: clic derecho" },
	[T_STICK]          = { "Drag here: right stick", "Arrastra: stick derecho" },
	[T_SALIR_Q]        = { "Disconnect?", "¿Desconectar?" },
	[T_SI]             = { "Yes", "Sí" },
	[T_NO]             = { "No", "No" },
	[T_RATON]          = { "Mouse", "Ratón" },
	[T_MANDO]          = { "Pad", "Mando" },
	[T_TECLADO]        = { "Keys", "Teclado" },
	[T_AYUDA_RATON]    = { "A click · B right click · X Enter · Y Delete\nSTART Windows · L/R zoom · SELECT keyboard",
	                       "A clic · B clic derecho · X Enter · Y Borrar\nSTART Windows · L/R zoom · SELECT teclado" },
	[T_AYUDA_MANDO]    = { "Xbox pad: + pad = left stick · touch = right stick\nL/R = LT/RT · hold ↓ + L/R = LB/RB · SELECT = Back",
	                       "Mando Xbox: cruceta = stick izq. · táctil = stick der.\nL/R = LT/RT · ↓ + L/R = LB/RB · SELECT = Back" },
	[T_AYUDA_INICIO]   = { "Open Mirezepam on your PC, on the same Wi-Fi.",
	                       "Abre Mirezepam en tu PC, en la misma Wi-Fi." },
	[T_SIN_SD]         = { "No SD card: settings won't be saved.", "Sin tarjeta SD: no se guardan los ajustes." },
	[T_WIFI_OK]        = { "Wi-Fi: %s", "Wi-Fi: %s" },
	[T_ULTIMO_PC]      = { "Connect to %s", "Conectar a %s" },
	[T_OLVIDAR_PC]     = { "Other PC", "Otro PC" },
};

void textos_iniciar(void)
{
	es = PersonalData->language == 5;     // 5 = espanol en la configuracion de la DS
}

const char *tr(int id) { return T[id][es]; }
int idioma_es(void) { return es; }
