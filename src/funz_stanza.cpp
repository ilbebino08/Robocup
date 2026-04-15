#include <Arduino.h>
#include "robot.h"
#include "functions.h"

#ifndef BRACCIO_RIP
#define BRACCIO_RIP 570
#endif

void allinea_pedana_sx()
{
vel_sx = -VEL_5;
vel_dx = 0;
SET_VSX;
SET_VDX;
SET_VPOST;
delay(2000);
fermati();
RUOTA90_OR;
delay(200);
allinea_front();
fermati();
delay(200);
}

void allinea_pedana_dx()
{
vel_dx = -VEL_5;
vel_sx = 0;
SET_VDX;
SET_VSX;
SET_VPOST;
delay(2500);
fermati();
RUOTA90_AOR;
delay(200);
allinea_front();
fermati();
delay(200);
}

const int PIN_VISION_TRIG = 38;
const int PIN_OBJ_DETECTED = 48;
const int PIN_ALIGN_L = 46;
const int PIN_ALIGN_R = 44;
const int PIN_TYPE_0 = 42;
const int PIN_TYPE_1 = 40;

const int VEL_RICERCA = 40;
const int VEL_AVVICINAMENTO = 30;
const int VEL_ALLINEAMENTO = 20;
const int VEL_BACKUP = -30;

const float SOGLIA_PRESA = 4.0f;
const float SOGLIA_DEPOSITO = 8.0f;
const int DELAY_BACKUP = 400;
const int DELAY_POST_PRESA = 300;
const int DELAY_POST_RILASCIO = 300;

const int NUM_PALLINE_OBIETTIVO = 8;
const int DIST_PARETE_USCITA = 15;
const int TIMEOUT_RICERCA = 30000;
const int TIMEOUT_RICERCA_SPONDA = 15000;
const int DELAY_COMANDO_VISIONE = 120;

enum VisionCommand
{
VISION_FIND_LIVE_BALL = 0,
VISION_FIND_DEAD_BALL = 1,
VISION_FIND_RED_BOX = 2,
VISION_FIND_GREEN_BOX = 3
};

struct BallCounters
{
int vive;
int morte;
int totali;
};

static BallCounters g_ballCounters = {0, 0, 0};

static void gestisciPlayPausa()
{
}

static void delayConPlayPausa(unsigned long ms)
{
delay(ms);
}

bool stanzaStopRichiesto()
{
gestisciPlayPausa();
return false;
}

static void impostaComandoVisione(uint8_t comando)
{
digitalWrite(PIN_TYPE_0, (comando & 0x01) ? HIGH : LOW);
digitalWrite(PIN_TYPE_1, (comando & 0x02) ? HIGH : LOW);
delayConPlayPausa(DELAY_COMANDO_VISIONE);
}

static bool cercaTargetVisione(uint8_t comando, int timeoutMs)
{
unsigned long tempoInizio = millis();

gestisciPlayPausa();
digitalWrite(PIN_VISION_TRIG, HIGH);
impostaComandoVisione(comando);

ruota_sx(VEL_RICERCA, 0);
while (millis() - tempoInizio < (unsigned long)timeoutMs)
{
gestisciPlayPausa();
if (digitalRead(PIN_OBJ_DETECTED) == HIGH)
{
fermati();
return true;
}
delayConPlayPausa(10);
}

fermati();
return false;
}

static void centraEAvanzaVersoTarget(float sogliaArrivo)
{
bool arrivato = false;

while (!arrivato)
{
gestisciPlayPausa();
bool sx = (digitalRead(PIN_ALIGN_L) == HIGH);
bool dx = (digitalRead(PIN_ALIGN_R) == HIGH);
bool detect = (digitalRead(PIN_OBJ_DETECTED) == HIGH);

if (!detect)
{
ruota_sx(VEL_ALLINEAMENTO, 0);
delayConPlayPausa(40);
fermati();
delayConPlayPausa(20);
continue;
}

if (sx && !dx)
{
ruota_sx(VEL_ALLINEAMENTO, 0);
}
else if (dx && !sx)
{
ruota_dx(VEL_ALLINEAMENTO, 0);
}
else
{
avanza(VEL_AVVICINAMENTO, 0);
}

float distanza = read_US_front();
if (distanza > 0.0f && distanza <= sogliaArrivo)
{
arrivato = true;
}

delayConPlayPausa(20);
}

fermati();
}

static bool rilevaPallinaViva()
{
int campioniLow = 0;
const int N = 5;

for (int i = 0; i < N; ++i)
{
if (digitalRead(sens_condt) == LOW)
{
campioniLow++;
}
delayConPlayPausa(5);
}

return (campioniLow >= 3);
}

static void gripperOpenConPausa()
{
for (int i = 0; i <= 70; ++i)
{
gestisciPlayPausa();
s1.write(i);
delayConPlayPausa(10);
}
}

static void gripperCloseConPausa()
{
for (int i = 70; i >= 5; --i)
{
gestisciPlayPausa();
s1.write(i);
delayConPlayPausa(10);
}
}

static void armDownConPausa()
{
for (int i = 175; i >= 35; --i)
{
gestisciPlayPausa();
s2.write(i);
delayConPlayPausa(10);
}
}

static void armUpConPausa()
{
for (int i = 35; i <= 175; ++i)
{
gestisciPlayPausa();
s2.write(i);
delayConPlayPausa(10);
}
}

static void prendiPallina()
{
gestisciPlayPausa();
fermati();
delayConPlayPausa(80);

gripperOpenConPausa();
armDownConPausa();
gripperCloseConPausa();
armUpConPausa();
delayConPlayPausa(DELAY_POST_PRESA);

avanza(VEL_BACKUP, DELAY_BACKUP);
fermati();
}

static bool depositaPallinaInSponda(bool pallinaViva)
{
uint8_t comandoSponda = pallinaViva ? VISION_FIND_RED_BOX : VISION_FIND_GREEN_BOX;
const char *nomeSponda = pallinaViva ? "rossa" : "verde";

Serial.print("Ricerca sponda ");
Serial.println(nomeSponda);

if (!cercaTargetVisione(comandoSponda, TIMEOUT_RICERCA_SPONDA))
{
Serial.print("Sponda ");
Serial.print(nomeSponda);
Serial.println(" non trovata: fermo raccolta per evitare presa multipla.");
return false;
}

centraEAvanzaVersoTarget(SOGLIA_DEPOSITO);

armDownConPausa();
gripperOpenConPausa();
armUpConPausa();
gripperCloseConPausa();
delayConPlayPausa(DELAY_POST_RILASCIO);

avanza(VEL_BACKUP, DELAY_BACKUP);
fermati();
return true;
}

void initStanza()
{
pinMode(PIN_VISION_TRIG, OUTPUT);
digitalWrite(PIN_VISION_TRIG, LOW);

pinMode(PIN_OBJ_DETECTED, INPUT);
pinMode(PIN_ALIGN_L, INPUT);
pinMode(PIN_ALIGN_R, INPUT);

pinMode(PIN_TYPE_0, OUTPUT);
pinMode(PIN_TYPE_1, OUTPUT);
impostaComandoVisione(VISION_FIND_LIVE_BALL);

pinMode(sens_condt, INPUT_PULLUP);

g_ballCounters.vive = 0;
g_ballCounters.morte = 0;
g_ballCounters.totali = 0;
}

void raccogliPallineStanza()
{
bool abort = false;

Serial.println("Fase 1: ricerca palline vive");
while (g_ballCounters.totali < NUM_PALLINE_OBIETTIVO)
{
if (!cercaTargetVisione(VISION_FIND_LIVE_BALL, TIMEOUT_RICERCA))
{
Serial.println("Nessuna altra pallina viva trovata.");
break;
}

centraEAvanzaVersoTarget(SOGLIA_PRESA);
prendiPallina();

bool viva = rilevaPallinaViva();
if (viva)
{
g_ballCounters.vive++;
Serial.println("Pallina classificata: viva");
}
else
{
g_ballCounters.morte++;
Serial.println("Pallina classificata: morta");
}

g_ballCounters.totali++;
if (!depositaPallinaInSponda(viva))
{
abort = true;
break;
}
delayConPlayPausa(200);
}

if (!abort && g_ballCounters.totali < NUM_PALLINE_OBIETTIVO)
{
Serial.println("Fase 2: ricerca palline morte");
while (g_ballCounters.totali < NUM_PALLINE_OBIETTIVO)
{
if (!cercaTargetVisione(VISION_FIND_DEAD_BALL, TIMEOUT_RICERCA))
{
Serial.println("Nessuna altra pallina morta trovata.");
break;
}

centraEAvanzaVersoTarget(SOGLIA_PRESA);
prendiPallina();

bool viva = rilevaPallinaViva();
if (viva)
{
g_ballCounters.vive++;
Serial.println("Pallina classificata: viva");
}
else
{
g_ballCounters.morte++;
Serial.println("Pallina classificata: morta");
}

g_ballCounters.totali++;
if (!depositaPallinaInSponda(viva))
{
break;
}
delayConPlayPausa(200);
}
}

Serial.print("Palline vive: ");
Serial.println(g_ballCounters.vive);
Serial.print("Palline morte: ");
Serial.println(g_ballCounters.morte);
Serial.print("Palline totali lavorate: ");
Serial.println(g_ballCounters.totali);
}

void esciStanza()
{
gestisciPlayPausa();
fermati();
delayConPlayPausa(200);

impostaComandoVisione(VISION_FIND_LIVE_BALL);
digitalWrite(PIN_VISION_TRIG, LOW);
delayConPlayPausa(100);

Serial.println("Uscita dalla stanza...");

unsigned long tempoUscita = millis();
const int MAX_TIME_USCITA = 30000;

while ((millis() - tempoUscita) < MAX_TIME_USCITA)
{
gestisciPlayPausa();
segui_parete_sx(DIST_PARETE_USCITA);
delayConPlayPausa(20);
}

fermati();
Serial.println("Uscita completata.");
}

void eseguiStanza()
{
initStanza();
gestisciPlayPausa();
raccogliPallineStanza();
esciStanza();
Serial.println("Modalita Stanza completata.");
}
