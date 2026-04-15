#include <Arduino.h>
#include <Adafruit_VL53L0X.h>
#include <Wire.h>
#include <Servo.h>

// ============ DEFINIZIONI PIN SENSORI TOF ============
#define SHT_LOX1 3      // Anteriore destro
#define SHT_LOX2 5      // Posteriore destro
#define SHT_LOX3 52     // Anteriore sinistro
#define SHT_LOX4 50     // Posteriore sinistro
#define SHT_LOX5 49     // Frontale

// ============ INDIRIZZI I2C ============
#define LOX1_ADDRESS 0x30
#define LOX2_ADDRESS 0x31
#define LOX3_ADDRESS 0x32
#define LOX4_ADDRESS 0x33
#define LOX5_ADDRESS 0x34

// ============ DEFINIZIONI PIN SERVO ============
#define PINZA_PIN       28          // Servo pinza
#define BRACCIO_PIN     39          // Servo braccio
#define MSX_PIN         30          // Motore sinistro
#define MDX_PIN         29          // Motore destro
#define MPO_PIN         27          // Motore posteriore

// ============ VELOCITA' SERVO TRAZIONE (in microsecondi) ============
#define ZERO_SX   1500    
#define ZERO_DX   1500    
#define ZERO_B    1500    

// ============ PARAMETRI HARDCODATI ============
#define PINZA_RIPOSO 5
#define PINZA_APERTA 70
#define PINZA_CHIUSA 5

#define BRACCIO_RIPOSO 10
#define BRACCIO_RICERCA 62
#define BRACCIO_AVANZAMENTO 62
#define BRACCIO_PRESA 131
#define BRACCIO_DEPOSITO 85
#define BRACCIO_SU 35
#define BRACCIO_GIU 175

#define VEL_RICERCA 90
#define VEL_AVANZAMENTO 90

#define DELAY_GIU 600
#define DELAY_SU 600
#define DELAY_PINZA_CHIUDI 500
#define DELAY_PINZA_APRI 500

#define SOGLIA_DISTANZA 120
#define SOGLIA_RILASCIO_AUTOMATICO 30

#define TOF_RILASCIO 5

#define TIMEOUT_RICERCA 30000

// ============ STRUTTURA PARAMETRI CALIBRAZIONE ============
struct CalibParams {
  // Posizioni servo PINZA
  int pinza_riposo;
  int pinza_aperta;
  int pinza_chiusa;
  
  // Posizioni servo BRACCIO
  int braccio_riposo;      // Posizione di riposo (stowed)
  int braccio_ricerca;     // Posizione durante ricerca pallina
  int braccio_avanzamento; // Posizione durante avanzamento verso pallina
  int braccio_presa;       // Posizione per prendere pallina
  int braccio_deposito;    // Posizione per depositare in pedana
  int braccio_su;          // Massimo alzamento (backup)
  int braccio_giu;         // Massimo abbassamento (backup)
  
  // Velocità rotazione ricerca
  int vel_ricerca;
  
  // Velocità avanzamento
  int vel_avanzamento;
  
  // Delay manovre (ms)
  int delay_giu;           // Tempo discesa braccio
  int delay_su;            // Tempo salita braccio
  int delay_pinza_chiudi;  // Tempo chiusura pinza
  int delay_pinza_apri;    // Tempo apertura pinza
  
  // Soglia distanza TOF (mm)
  int soglia_distanza;           // Distanza minima rilevamento
  int soglia_rilascio_automatico; // Calo che trigga rilascio automatico
  
  // Sensore TOF per rilascio (0=none, 1=AntDx, 2=PostDx, 3=AntSx, 4=PostSx, 5=Front)
  int tof_rilascio;
  
  // Timeout ricerca pallina (ms)
  int timeout_ricerca;
};

CalibParams params = {
  // Pinza
  PINZA_RIPOSO, PINZA_APERTA, PINZA_CHIUSA,
  
  // Braccio - posizioni diverse per fasi
  BRACCIO_RIPOSO,    // riposo
  BRACCIO_RICERCA,    // ricerca
  BRACCIO_AVANZAMENTO,    // avanzamento
  BRACCIO_PRESA,   // presa
  BRACCIO_DEPOSITO,    // deposito
  BRACCIO_SU,    // su
  BRACCIO_GIU,   // giu
  
  // Velocità
  VEL_RICERCA, VEL_AVANZAMENTO,  // ricerca, avanzamento
  
  // Delay (ms)
  DELAY_GIU, DELAY_SU, DELAY_PINZA_CHIUDI, DELAY_PINZA_APRI,  // delay giu, su, chiudi, apri
  
  // Soglie distanza (mm)
  SOGLIA_DISTANZA,   // soglia rilevamento
  SOGLIA_RILASCIO_AUTOMATICO,    // soglia rilascio automatico
  
  // Sensore TOF (5 = frontale)
  TOF_RILASCIO,
  
  // Timeout ricerca (ms)
  TIMEOUT_RICERCA
};

// ============ OGGETTI SENSORI ============
Adafruit_VL53L0X lox1;
Adafruit_VL53L0X lox2;
Adafruit_VL53L0X lox3;
Adafruit_VL53L0X lox4;
Adafruit_VL53L0X lox5;

VL53L0X_RangingMeasurementData_t measure;

// ============ OGGETTI SERVO ============
Servo pinza_servo;
Servo braccio_servo;
Servo mot_sx;
Servo mot_dx;
Servo mot_post;

// ============ FORWARD DECLARATIONS ============
void muovi_braccio_a_posizione(int pos, int delay_ms, const char *nome);
void test_pinza();
void test_braccio_posizioni();
void test_braccio_singolo();
void rotazione_ricerca();
void avanzamento();
void test_rilascio_automatico();
void test_presa();
void test_rilascio();
void sequenza_presa_pallina();
void leggi_tof();
int leggi_distanza_tof(int sensore);
void menu_calibrazione();
void modifica_parametro_interattivo(int param_num);
void stampa_menu_principale();
int* get_param_pointer(int param_num);
const char* get_param_name(int param_num);
void apply_param_value(int param_num, int valore);
void ferma_motori();
void muovi_motori_graduale(int vel_sx_target, int vel_dx_target, int vel_post_target, int delay_ms);

// ============ FUNZIONI HELPER (DEFINITE SUBITO) ============
int* get_param_pointer(int param_num)
{
  switch (param_num) {
    case 1: return &params.pinza_riposo;
    case 2: return &params.pinza_aperta;
    case 3: return &params.pinza_chiusa;
    case 4: return &params.braccio_riposo;
    case 5: return &params.braccio_ricerca;
    case 6: return &params.braccio_avanzamento;
    case 7: return &params.braccio_presa;
    case 8: return &params.braccio_deposito;
    case 9: return &params.braccio_su;
    case 10: return &params.braccio_giu;
    case 11: return &params.vel_ricerca;
    case 12: return &params.vel_avanzamento;
    case 13: return &params.delay_giu;
    case 14: return &params.delay_su;
    case 15: return &params.delay_pinza_chiudi;
    case 16: return &params.delay_pinza_apri;
    case 17: return &params.soglia_distanza;
    case 18: return &params.soglia_rilascio_automatico;
    case 19: return &params.tof_rilascio;
    case 20: return &params.timeout_ricerca;
    default: return NULL;
  }
}

const char* get_param_name(int param_num)
{
  switch (param_num) {
    case 1: return "Pinza riposo";
    case 2: return "Pinza aperta";
    case 3: return "Pinza chiusa";
    case 4: return "Braccio riposo";
    case 5: return "Braccio ricerca";
    case 6: return "Braccio avanzamento";
    case 7: return "Braccio presa";
    case 8: return "Braccio deposito";
    case 9: return "Braccio su";
    case 10: return "Braccio giu";
    case 11: return "Vel. ricerca";
    case 12: return "Vel. avanzamento";
    case 13: return "Delay discesa braccio";
    case 14: return "Delay salita braccio";
    case 15: return "Delay chiusura pinza";
    case 16: return "Delay apertura pinza";
    case 17: return "Soglia distanza rilevamento";
    case 18: return "Calo rilascio AUTOMATICO";
    case 19: return "TOF rilascio";
    case 20: return "Timeout ricerca";
    default: return "Sconosciuto";
  }
}

int leggi_distanza_tof(int sensore)
{
  switch (sensore) {
    case 1:
      lox1.rangingTest(&measure, false);
      return measure.RangeMilliMeter;
    case 2:
      lox2.rangingTest(&measure, false);
      return measure.RangeMilliMeter;
    case 3:
      lox3.rangingTest(&measure, false);
      return measure.RangeMilliMeter;
    case 4:
      lox4.rangingTest(&measure, false);
      return measure.RangeMilliMeter;
    case 5:
      lox5.rangingTest(&measure, false);
      return measure.RangeMilliMeter;
    default:
      return 0;
  }
}

void apply_param_value(int param_num, int valore)
{
  // Applica il valore al parametro e aggiorna hardware se necessario
  int* param_ptr = get_param_pointer(param_num);
  if (!param_ptr) return;
  
  *param_ptr = valore;
  
  // Muovi servo se è una posizione
  if (param_num >= 1 && param_num <= 3) {
    if (!pinza_servo.attached()) pinza_servo.attach(PINZA_PIN);
    pinza_servo.write(valore);
    Serial.println(F(" [✓ Pinza mossa]"));
  }
  else if (param_num >= 4 && param_num <= 10) {
    // Parametri BRACCIO - movimento graduale
    if (!braccio_servo.attached()) braccio_servo.attach(BRACCIO_PIN);
    int pos_attuale = braccio_servo.read();
    int direzione = (valore > pos_attuale) ? 1 : -1;
    while (pos_attuale != valore) {
      pos_attuale += direzione;
      braccio_servo.write(pos_attuale);
      delay(2);
    }
    Serial.println(F(" [✓ Braccio mosso]"));
  }
  else if (param_num == 11 || param_num == 12) {
    // Velocità: applica rotazione o avanzamento con la nuova velocità
    if (param_num == 11) {
      // Vel ricerca - rotazione
      int speed_sx = ZERO_SX + valore;
      int speed_dx = ZERO_DX - valore;
      muovi_motori_graduale(speed_sx, speed_dx, ZERO_B, 400);
    } else {
      // Vel avanzamento
      int speed_sx = ZERO_SX + valore;
      int speed_dx = ZERO_DX - valore;
      muovi_motori_graduale(speed_sx, speed_dx, ZERO_B, 400);
    }
  }
}

// ============ FUNZIONI MOVIMENTO GRADUALE ============
void muovi_pinza_graduale(int pos, int delay_ms = 100)
{
  if (!pinza_servo.attached()) pinza_servo.attach(PINZA_PIN);
  int pos_attuale = pinza_servo.read();
  if (pos_attuale == pos) return;
  
  int direzione = (pos > pos_attuale) ? 1 : -1;
  int step_delay = max(1, delay_ms / abs(pos - pos_attuale));
  
  while (pos_attuale != pos) {
    pos_attuale += direzione;
    pinza_servo.write(pos_attuale);
    delay(step_delay);
  }
}

// ============ VARIABILI ============
unsigned long lastRead = 0;
const int READ_INTERVAL = 50;
int mot_sx_cmd = ZERO_SX;
int mot_dx_cmd = ZERO_DX;
int mot_post_cmd = ZERO_B;

// ============ FUNZIONI SERVO ============
// ============ TRANSIZIONE GRADUALI MOTORI ============
void muovi_motori_graduale(int vel_sx_target, int vel_dx_target, int vel_post_target, int delay_ms)
{
  if (!mot_sx.attached()) mot_sx.attach(MSX_PIN);
  if (!mot_dx.attached()) mot_dx.attach(MDX_PIN);
  if (!mot_post.attached()) mot_post.attach(MPO_PIN);
  
  int vel_sx_att = mot_sx_cmd;
  int vel_dx_att = mot_dx_cmd;
  int vel_post_att = mot_post_cmd;
  
  // Calcola differenza massima per distribuzione delay
  int diff_sx = abs(vel_sx_target - vel_sx_att);
  int diff_dx = abs(vel_dx_target - vel_dx_att);
  int diff_post = abs(vel_post_target - vel_post_att);
  int diff_max = diff_sx;
  if (diff_dx > diff_max) diff_max = diff_dx;
  if (diff_post > diff_max) diff_max = diff_post;
  
  if (diff_max == 0) {
    mot_sx.writeMicroseconds(vel_sx_target);
    mot_dx.writeMicroseconds(vel_dx_target);
    mot_post.writeMicroseconds(vel_post_target);
    mot_sx_cmd = vel_sx_target;
    mot_dx_cmd = vel_dx_target;
    mot_post_cmd = vel_post_target;
    return;
  }
  
  int step_delay = max(5, delay_ms / diff_max);
  int dir_sx = (vel_sx_target > vel_sx_att) ? 1 : -1;
  int dir_dx = (vel_dx_target > vel_dx_att) ? 1 : -1;
  int dir_post = (vel_post_target > vel_post_att) ? 1 : -1;
  
  // Transizione graduale
  while (vel_sx_att != vel_sx_target || vel_dx_att != vel_dx_target || vel_post_att != vel_post_target) {
    if (vel_sx_att != vel_sx_target) vel_sx_att += dir_sx;
    if (vel_dx_att != vel_dx_target) vel_dx_att += dir_dx;
    if (vel_post_att != vel_post_target) vel_post_att += dir_post;
    
    mot_sx.writeMicroseconds(vel_sx_att);
    mot_dx.writeMicroseconds(vel_dx_att);
    mot_post.writeMicroseconds(vel_post_att);
    delay(step_delay);
  }

  mot_sx_cmd = vel_sx_target;
  mot_dx_cmd = vel_dx_target;
  mot_post_cmd = vel_post_target;
}

void ferma_motori()
{
  muovi_motori_graduale(ZERO_SX, ZERO_DX, ZERO_B, 300);
}

void muovi_braccio_a_posizione(int pos, int delay_ms, const char *nome)
{
  if (!braccio_servo.attached()) braccio_servo.attach(BRACCIO_PIN);
  
  Serial.print(F("Muovo braccio a "));
  Serial.print(nome);
  Serial.print(F(" ("));
  Serial.print(pos);
  Serial.print(F(" µs)..."));
  
  int pos_attuale = braccio_servo.read();
  int differenza = abs(pos - pos_attuale);
  
  // Se differenza è 0, niente da fare
  if (differenza == 0) {
    Serial.println(F(" [già presente]"));
    return;
  }
  
  // Calcola il delay per ogni step (minimo 5ms per step)
  int step_delay = max(5, delay_ms / differenza);
  int direzione = (pos > pos_attuale) ? 1 : -1;
  
  // Movimento graduale
  while (pos_attuale != pos) {
    pos_attuale += direzione;
    braccio_servo.write(pos_attuale);
    delay(step_delay);
  }
  
  Serial.println(F(" OK"));
}

void test_pinza()
{
  if (!pinza_servo.attached()) pinza_servo.attach(PINZA_PIN);
  
  Serial.println(F("\n>>> TEST PINZA <<<"));
  Serial.print(F("Apro (")); Serial.print(params.pinza_chiusa); Serial.print(F(" -> ")); Serial.print(params.pinza_aperta); Serial.println(F(")..."));
  muovi_pinza_graduale(params.pinza_aperta, params.delay_pinza_apri);
  
  Serial.print(F("Chiudo (")); Serial.print(params.pinza_aperta); Serial.print(F(" -> ")); Serial.print(params.pinza_chiusa); Serial.println(F(")..."));
  muovi_pinza_graduale(params.pinza_chiusa, params.delay_pinza_chiudi);
  
  Serial.print(F("Riposo: ")); Serial.println(params.pinza_riposo);
  muovi_pinza_graduale(params.pinza_riposo, 100);
  delay(500);
}

void test_braccio_posizioni()
{
  if (!braccio_servo.attached()) braccio_servo.attach(BRACCIO_PIN);
  
  Serial.println(F("\n>>> TEST POSIZIONI BRACCIO <<<\n"));
  
  // Riposo
  muovi_braccio_a_posizione(params.braccio_riposo, params.delay_su, "RIPOSO");
  leggi_tof();
  delay(1000);
  
  // Ricerca
  muovi_braccio_a_posizione(params.braccio_ricerca, params.delay_su, "RICERCA");
  leggi_tof();
  delay(1000);
  
  // Avanzamento
  muovi_braccio_a_posizione(params.braccio_avanzamento, params.delay_giu, "AVANZAMENTO");
  leggi_tof();
  delay(1000);
  
  // Presa
  muovi_braccio_a_posizione(params.braccio_presa, params.delay_giu, "PRESA");
  leggi_tof();
  delay(1000);
  
  // Deposito
  muovi_braccio_a_posizione(params.braccio_deposito, params.delay_su, "DEPOSITO");
  leggi_tof();
  delay(1000);
  
  // Ritorno
  muovi_braccio_a_posizione(params.braccio_riposo, params.delay_su, "RIPOSO");
  leggi_tof();
}

void test_braccio_singolo()
{
  if (!braccio_servo.attached()) braccio_servo.attach(BRACCIO_PIN);
  
  Serial.println(F("\n>>> TEST POSIZIONE SINGOLA <<<"));
  Serial.println(F("0=Riposo, 1=Ricerca, 2=Avanzamento, 3=Presa, 4=Deposito, 5=Su, 6=Giu"));
  Serial.print(F("Scegli: "));
  
  while (!Serial.available()) delay(10);
  int scelta = Serial.read() - '0';
  Serial.println(scelta);
  
  int pos = params.braccio_riposo;
  const char *nome = "RIPOSO";
  
  switch (scelta) {
    case 0: pos = params.braccio_riposo; nome = "RIPOSO"; break;
    case 1: pos = params.braccio_ricerca; nome = "RICERCA"; break;
    case 2: pos = params.braccio_avanzamento; nome = "AVANZAMENTO"; break;
    case 3: pos = params.braccio_presa; nome = "PRESA"; break;
    case 4: pos = params.braccio_deposito; nome = "DEPOSITO"; break;
    case 5: pos = params.braccio_su; nome = "SU"; break;
    case 6: pos = params.braccio_giu; nome = "GIU"; break;
  }
  
  int delay_movement = (scelta == 3 || scelta == 6) ? params.delay_giu : params.delay_su;
  muovi_braccio_a_posizione(pos, delay_movement, nome);
  leggi_tof();
}

void rotazione_ricerca()
{
  Serial.println(F("\n>>> ROTAZIONE RICERCA <<<"));
  Serial.print(F("Velocità: ")); Serial.println(params.vel_ricerca);
  
  mot_sx.attach(MSX_PIN);
  mot_dx.attach(MDX_PIN);
  mot_post.attach(MPO_PIN);
  
  // 1500 us = fermo
  // Per rotazione: sx aumenta, dx diminuisce
  int speed_sx = ZERO_SX + params.vel_ricerca;
  int speed_dx = ZERO_DX - params.vel_ricerca;
  
  Serial.println(F("Rotazione graduale oraria 5 secondi..."));
  muovi_motori_graduale(speed_sx, speed_dx, ZERO_B, 500);
  
  delay(5000);
  
  Serial.println(F("Fermata graduale..."));
  muovi_motori_graduale(ZERO_SX, ZERO_DX, ZERO_B, 300);
  
  Serial.println(F("Rotazione terminata"));
}

void avanzamento()
{
  Serial.println(F("\n>>> AVANZAMENTO <<<"));
  Serial.print(F("Velocità: ")); Serial.println(params.vel_avanzamento);
  
  mot_sx.attach(MSX_PIN);
  mot_dx.attach(MDX_PIN);
  mot_post.attach(MPO_PIN);
  
  // Entrambi avanti per avanzare
  int speed = params.vel_avanzamento;
  int speed_sx = ZERO_SX + speed;
  int speed_dx = ZERO_DX - speed;  // Invertito per sincronizzazione
  
  Serial.println(F("Avanzamento graduale 3 secondi..."));
  muovi_motori_graduale(speed_sx, speed_dx, ZERO_B, 500);
  
  delay(3000);
  
  Serial.println(F("Fermata graduale..."));
  muovi_motori_graduale(ZERO_SX, ZERO_DX, ZERO_B, 300);
  
  Serial.println(F("Avanzamento terminato"));
}

// ============ RILASCIO AUTOMATICO CON TRIGGER TOF ============
void test_rilascio_automatico()
{
  if (!braccio_servo.attached()) braccio_servo.attach(BRACCIO_PIN);
  if (!pinza_servo.attached()) pinza_servo.attach(PINZA_PIN);
  if (!mot_sx.attached()) mot_sx.attach(MSX_PIN);
  if (!mot_dx.attached()) mot_dx.attach(MDX_PIN);
  
  Serial.println(F("\n╔════════════════════════════════════════╗"));
  Serial.println(F("║  TEST RILASCIO AUTOMATICO CON TOF      ║"));
  Serial.println(F("╚════════════════════════════════════════╝\n"));
  
  Serial.print(F("TOF monitorato: "));
  switch (params.tof_rilascio) {
    case 1: Serial.println(F("AntDx (LOX1)")); break;
    case 2: Serial.println(F("PostDx (LOX2)")); break;
    case 3: Serial.println(F("AntSx (LOX3)")); break;
    case 4: Serial.println(F("PostSx (LOX4)")); break;
    case 5: Serial.println(F("Front (LOX5)")); break;
    default: Serial.println(F("NESSUNO - Configurare param 17")); return;
  }
  
  Serial.print(F("Calo rilascio: ")); Serial.print(params.soglia_rilascio_automatico); Serial.println(F(" mm"));
  
  // 1. Posiziona braccio in presa
  Serial.println(F("\n[1] Posizionamento braccio PRESA..."));
  muovi_braccio_a_posizione(params.braccio_presa, params.delay_giu, "PRESA");
  
  // 2. Chiudi pinza
  Serial.println(F("[2] Chiusura pinza..."));
  muovi_pinza_graduale(params.pinza_chiusa, params.delay_pinza_chiudi);
  
  // 3. Alza braccio di poco
  Serial.println(F("[3] Alzo leggero..."));
  muovi_braccio_a_posizione(params.braccio_deposito, params.delay_su, "LEGGERO ALZO");
  
  // 4. Avanzamento e monitoraggio TOF
  Serial.println(F("[4] Avanzamento graduale con monitoraggio TOF..."));
  
  int speed_sx = ZERO_SX + params.vel_avanzamento;
  int speed_dx = ZERO_DX - params.vel_avanzamento;
  
  muovi_motori_graduale(speed_sx, speed_dx, ZERO_B, 500);

  int distanza_iniziale = leggi_distanza_tof(params.tof_rilascio);
  while (distanza_iniziale <= 0) {
    delay(50);
    distanza_iniziale = leggi_distanza_tof(params.tof_rilascio);
  }
  Serial.print(F("Distanza iniziale TOF: ")); Serial.print(distanza_iniziale); Serial.println(F(" mm"));
  
  unsigned long timeout = millis() + 10000; // timeout 10 secondi
  bool rilasciato = false;
  
  while (millis() < timeout && !rilasciato) {
    int distanza = leggi_distanza_tof(params.tof_rilascio);
    int calo = (distanza > 0) ? (distanza_iniziale - distanza) : 0;
    Serial.print(F("Distanza TOF: ")); Serial.print(distanza); Serial.print(F(" mm | Calo: ")); Serial.print(calo); Serial.print(F(" mm | "));
    
    if (distanza > 0 && calo >= params.soglia_rilascio_automatico) {
      Serial.println(F("TRIGGER! Rilascio automatico!"));
      rilasciato = true;
      Serial.println(F("Apertura pinza..."));
      muovi_pinza_graduale(params.pinza_aperta, params.delay_pinza_apri);
      ferma_motori();
      
      Serial.println(F("Rilascio completato!"));
      return;
    } else {
      Serial.println(F("OK"));
    }
    
    delay(100);
  }
  
  if (!rilasciato) {
    Serial.println(F("TIMEOUT - Trigger non attivato. Aumenta soglia o avvicina ostacolo."));
    return;
  }
}

// ============ SEQUENZA COMPLETA PRESA PALLINA ============
void sequenza_presa_pallina()
{
  Serial.println(F("\n\n╔════════════════════════════════════════╗"));
  Serial.println(F("║  SEQUENZA COMPLETA PRESA PALLINA       ║"));
  Serial.println(F("╚════════════════════════════════════════╝\n"));
  
  // 1. Rotazione ricerca
  Serial.println(F("[1/5] Rotazione ricerca..."));
  rotazione_ricerca();
  leggi_tof();
  delay(1000);
  
  // 2. Avanzamento
  Serial.println(F("\n[2/5] Avanzamento verso pallina..."));
  avanzamento();
  leggi_tof();
  delay(1000);
  
  // 3. Abbassamento braccio
  Serial.println(F("\n[3/5] Abbassamento braccio..."));
  test_braccio_posizioni();
  leggi_tof();
  delay(1000);
  
  // 4. Apertura pinza, chiusura, rialzo
  Serial.println(F("\n[4/5] Sequenza pinza (apri -> chiudi)..."));
  test_pinza();
  leggi_tof();
  delay(1000);
  
  Serial.println(F("\n[5/5] Sequenza completata!"));
  Serial.println(F("Letture TOF finali:"));
  leggi_tof();
}

void leggi_tof()
{
  Serial.println(F("\n--- Letture TOF ---"));
  int ant_dx = leggi_distanza_tof(1);
  int post_dx = leggi_distanza_tof(2);
  int ant_sx = leggi_distanza_tof(3);
  int post_sx = leggi_distanza_tof(4);
  int front = leggi_distanza_tof(5);

  Serial.print(F("Ant-Dx: ")); Serial.print(ant_dx); 
  Serial.print(F(" | Post-Dx: ")); Serial.print(post_dx);
  Serial.print(F(" | Ant-Sx: ")); Serial.print(ant_sx);
  Serial.print(F(" | Post-Sx: ")); Serial.print(post_sx);
  Serial.print(F(" | Front: ")); Serial.println(front);
}

// ============ TEST PRESA ============
void test_presa()
{
  if (!braccio_servo.attached()) braccio_servo.attach(BRACCIO_PIN);
  if (!pinza_servo.attached()) pinza_servo.attach(PINZA_PIN);
  if (!mot_sx.attached()) mot_sx.attach(MSX_PIN);
  if (!mot_dx.attached()) mot_dx.attach(MDX_PIN);
  
  Serial.println(F("[PRESA] Braccio ricerca..."));
  muovi_braccio_a_posizione(params.braccio_ricerca, params.delay_su, "RIC");
  
  Serial.println(F("[PRESA] Avanzamento graduale..."));
  int speed_sx = ZERO_SX + params.vel_avanzamento;
  int speed_dx = ZERO_DX - params.vel_avanzamento;
  muovi_motori_graduale(speed_sx, speed_dx, ZERO_B, 500);
  
  unsigned long inizio = millis();
  bool trovata = false;
  
  while (millis() - inizio < 5000) {
    int dist = leggi_distanza_tof(5);
    
    if (dist < params.soglia_distanza && dist > 0) {
      Serial.println(F("VISTA pallina!"));
      trovata = true;
      break;
    }
    delay(200);
  }
  
  Serial.println(F("[PRESA] Fermata graduale..."));
  muovi_motori_graduale(ZERO_SX, ZERO_DX, ZERO_B, 300);
  delay(100);
  
  if (!trovata) {
    Serial.println(F("NO pallina"));
    return;
  }
  
  Serial.println(F("[PRESA] Apri pinza..."));
  muovi_pinza_graduale(params.pinza_aperta, params.delay_pinza_apri);
  delay(200);
  
  Serial.println(F("[PRESA] Braccio presa..."));
  muovi_braccio_a_posizione(params.braccio_presa, params.delay_giu, "PRE");
  delay(200);
  
  Serial.println(F("[PRESA] Chiudi pinza..."));
  muovi_pinza_graduale(params.pinza_chiusa, params.delay_pinza_chiudi);
  delay(200);
  
  Serial.println(F("[PRESA] Deposito!"));
  muovi_braccio_a_posizione(params.braccio_deposito, params.delay_su, "DEP");
  Serial.println(F("OK presa!"));
}

// ============ TEST RILASCIO ============
void test_rilascio()
{
  if (!braccio_servo.attached()) braccio_servo.attach(BRACCIO_PIN);
  if (!pinza_servo.attached()) pinza_servo.attach(PINZA_PIN);
  if (!mot_sx.attached()) mot_sx.attach(MSX_PIN);
  if (!mot_dx.attached()) mot_dx.attach(MDX_PIN);
  
  Serial.println(F("\n[RILASCIO] Monitoraggio TOF..."));
  Serial.print(F("Sensor: ")); Serial.println(params.tof_rilascio);
  Serial.print(F("Calo soglia: ")); Serial.println(params.soglia_rilascio_automatico);

  Serial.println(F("Avanzamento verso il trigger..."));
  int speed_sx = ZERO_SX + params.vel_avanzamento;
  int speed_dx = ZERO_DX - params.vel_avanzamento;
  muovi_motori_graduale(speed_sx, speed_dx, ZERO_B, 500);

  int distanza_iniziale = leggi_distanza_tof(params.tof_rilascio);
  while (distanza_iniziale <= 0) {
    delay(50);
    distanza_iniziale = leggi_distanza_tof(params.tof_rilascio);
  }
  Serial.print(F("Distanza iniziale: ")); Serial.println(distanza_iniziale);
  
  unsigned long inizio_timeout = millis();
  bool rilasciato = false;
  
  while (millis() - inizio_timeout < (unsigned long)params.timeout_ricerca) {
    int distanza = leggi_distanza_tof(params.tof_rilascio);
    int calo = (distanza > 0) ? (distanza_iniziale - distanza) : 0;
    Serial.print(F("Distanza: ")); Serial.print(distanza); Serial.print(F(" mm | Calo: ")); Serial.print(calo); Serial.println(F(" mm"));
    
    if (distanza > 0 && calo >= params.soglia_rilascio_automatico) {
      Serial.println(F("TRIGGER! Rilascio..."));
      muovi_pinza_graduale(params.pinza_aperta, params.delay_pinza_apri);
      ferma_motori();
      
      rilasciato = true;
      Serial.println(F("OK rilascio!"));
      return;
    }
    
    delay(500);
  }
  
  if (!rilasciato) {
    Serial.println(F("TIMEOUT"));
    return;
  }
}

// ============ MENU CALIBRAZIONE PARAMETRI ============
void menu_calibrazione()
{
  Serial.println(F("\n╔════════════════════════════════════════╗"));
  Serial.println(F("║      CALIBRAZIONE PARAMETRI            ║"));
  Serial.println(F("╚════════════════════════════════════════╝\n"));
  
  Serial.println(F("POSIZIONI SERVO PINZA:"));
  Serial.print(F(" 1) Pinza riposo: ")); Serial.println(params.pinza_riposo);
  Serial.print(F(" 2) Pinza aperta: ")); Serial.println(params.pinza_aperta);
  Serial.print(F(" 3) Pinza chiusa: ")); Serial.println(params.pinza_chiusa);
  
  Serial.println(F("\nPOSIZIONI SERVO BRACCIO:"));
  Serial.print(F(" 4) Braccio riposo: ")); Serial.println(params.braccio_riposo);
  Serial.print(F(" 5) Braccio ricerca: ")); Serial.println(params.braccio_ricerca);
  Serial.print(F(" 6) Braccio avanzamento: ")); Serial.println(params.braccio_avanzamento);
  Serial.print(F(" 7) Braccio presa: ")); Serial.println(params.braccio_presa);
  Serial.print(F(" 8) Braccio deposito: ")); Serial.println(params.braccio_deposito);
  Serial.print(F(" 9) Braccio su: ")); Serial.println(params.braccio_su);
  Serial.print(F(" A) Braccio giu: ")); Serial.println(params.braccio_giu);
  
  Serial.println(F("\nVELOCITÀ:"));
  Serial.print(F(" B) Vel. ricerca: ")); Serial.println(params.vel_ricerca);
  Serial.print(F(" C) Vel. avanzamento: ")); Serial.println(params.vel_avanzamento);
  
  Serial.println(F("\nDELAY (ms):"));
  Serial.print(F(" D) Delay discesa braccio: ")); Serial.println(params.delay_giu);
  Serial.print(F(" E) Delay salita braccio: ")); Serial.println(params.delay_su);
  Serial.print(F(" F) Delay chiusura pinza: ")); Serial.println(params.delay_pinza_chiudi);
  Serial.print(F(" G) Delay apertura pinza: ")); Serial.println(params.delay_pinza_apri);
  
  Serial.println(F("\nSOGLIE TOF E RILASCIO:"));
  Serial.print(F(" H) Soglia distanza rilevamento (mm): ")); Serial.println(params.soglia_distanza);
  Serial.print(F(" I) Calo rilascio AUTOMATICO (mm): ")); Serial.println(params.soglia_rilascio_automatico);
  Serial.print(F(" J) TOF rilascio (1=AntDx, 2=PostDx, 3=AntSx, 4=PostSx, 5=Front): ")); Serial.println(params.tof_rilascio);
  
  Serial.println(F("\nALTRO:"));
  Serial.print(F(" K) Timeout ricerca (ms): ")); Serial.println(params.timeout_ricerca);
  
  Serial.println(F("\nDigita numero (1-9) o lettera (A-K) da modificare (q per uscire):"));
}

void modifica_parametro_interattivo(int param_num)
{
  int* param_ptr = get_param_pointer(param_num);
  if (!param_ptr) return;
  
  int valore_corrente = *param_ptr;
  int valore_nuovo = valore_corrente;
  char input[12];
  uint8_t input_len = 0;
  input[0] = '\0';
  
  Serial.print(F("\n╔════════════════════════════════════════╗\n"));
  Serial.print(F("║  MODIFICA: "));
  Serial.print(get_param_name(param_num));
  Serial.println();
  Serial.println(F("╚════════════════════════════════════════╝\n"));
  
  Serial.print(F("Valore corrente: "));
  Serial.println(valore_corrente);
  
  Serial.println(F("\nOPZIONI:"));
  Serial.println(F("  w = +1 (aumenta)"));
  Serial.println(F("  s = -1 (diminuisci)"));
  Serial.println(F("  W = +10 (aumenta veloce)"));
  Serial.println(F("  S = -10 (diminuisci veloce)"));
  Serial.println(F("  [numero] = inserisci valore"));
  Serial.println(F("  ENTER = conferma"));
  Serial.println(F("  q = annulla"));
  
  if (param_num >= 1 && param_num <= 12) {
    Serial.println(F("  * Il movimento è in TEMPO REALE\n"));
  } else {
    Serial.println();
  }
  
  while (true) {
    Serial.print(F(">>> Valore: "));
    Serial.println(valore_nuovo);
    
    // Aspetta input
    while (!Serial.available()) delay(10);
    
    char c = Serial.read();
    
    if (c == '\n' || c == '\r') {
      // Conferma
      Serial.println(F("\n✓ Valore confermato!"));
      apply_param_value(param_num, valore_nuovo);
      return;
    } 
    else if (c == 'q' || c == 'Q') {
      // Annulla - ripristina il valore originale
      Serial.println(F("\n✗ Modifiche annullate"));
      apply_param_value(param_num, valore_corrente);
      ferma_motori();
      return;
    } 
    else if (c == 'w') {
      // Aumenta di 1
      valore_nuovo++;
      apply_param_value(param_num, valore_nuovo);
      Serial.println(F("  [+1]"));
    } 
    else if (c == 's') {
      // Diminuisci di 1
      valore_nuovo--;
      apply_param_value(param_num, valore_nuovo);
      Serial.println(F("  [-1]"));
    } 
    else if (c == 'W') {
      // Aumenta di 10
      valore_nuovo += 10;
      apply_param_value(param_num, valore_nuovo);
      Serial.println(F("  [+10]"));
    } 
    else if (c == 'S') {
      // Diminuisci di 10
      valore_nuovo -= 10;
      apply_param_value(param_num, valore_nuovo);
      Serial.println(F("  [-10]"));
    } 
    else if (c >= '0' && c <= '9') {
      // Inizia inserimento numero
      input_len = 0;
      input[input_len++] = c;
      input[input_len] = '\0';
      Serial.print(c);
      
      // Continua a leggere fino a newline
      while (true) {
        if (Serial.available()) {
          char c2 = Serial.read();
          if (c2 == '\n' || c2 == '\r') {
            // Fine input, converte in numero
            valore_nuovo = atoi(input);
            apply_param_value(param_num, valore_nuovo);
            Serial.println();
            break;
          } else if (c2 >= '0' && c2 <= '9') {
            if (input_len < sizeof(input) - 1) {
              input[input_len++] = c2;
              input[input_len] = '\0';
              Serial.print(c2);
            }
          } else if (c2 == 8 || c2 == 127) {
            // Backspace
            if (input_len > 0) {
              input_len--;
              input[input_len] = '\0';
              Serial.print(F("\b \b"));
            }
          }
        }
        delay(5);
      }
    }
    else if (c != ' ') {
      Serial.println(F("  [comando non riconosciuto]"));
    }
    
    delay(50);
  }
}

void stampa_menu_principale()
{
  Serial.println(F("\n\n╔════════════════════════════════════════╗"));
  Serial.println(F("║  CALIBRAZIONE ROBOT - MENU PRINCIPALE   ║"));
  Serial.println(F("╚════════════════════════════════════════╝\n"));
  
  Serial.println(F("TEST BASE:"));
  Serial.println(F(" t - TOF letture continue"));
  Serial.println(F(" p - Test pinza"));
  Serial.println(F(" b - Test tutte posizioni braccio"));
  Serial.println(F(" j - Test posizione singola braccio"));
  Serial.println(F(" r - Rotazione ricerca"));
  Serial.println(F(" a - Avanzamento"));
  
  Serial.println(F("\nTEST PRESA E RILASCIO:"));
  Serial.println(F(" m - TEST PRESA (ricerca → presa → rilascio)"));
  Serial.println(F(" n - TEST RILASCIO (monitoraggio TOF → rilascio)"));
  Serial.println(F(" e - Test rilascio automatico con TOF"));
  
  Serial.println(F("\nCALIBRAZIONE:"));
  Serial.println(F(" c - Modifica parametri"));
  
  Serial.println(F("\nSEQUENZE COMPLETE:"));
  Serial.println(F(" x - Esegui sequenza presa pallina"));
  
  Serial.println(F("\n(Inserire comando):"));
}

// ============ SETUP ============
void setup()
{
  Serial.begin(115200);
  delay(1000);
  
  Serial.println(F("\n\n========== TEST CALIBRAZIONE ROBOT =========="));
  
  // Setup pin XSHUT come output
  pinMode(SHT_LOX1, OUTPUT);
  pinMode(SHT_LOX2, OUTPUT);
  pinMode(SHT_LOX3, OUTPUT);
  pinMode(SHT_LOX4, OUTPUT);
  pinMode(SHT_LOX5, OUTPUT);
  
  Serial.println(F("Pin configurati"));
  
  // Reset tutti i sensori
  digitalWrite(SHT_LOX1, LOW);
  digitalWrite(SHT_LOX2, LOW);
  digitalWrite(SHT_LOX3, LOW);
  digitalWrite(SHT_LOX4, LOW);
  digitalWrite(SHT_LOX5, LOW);
  delay(100);
  
  // Enable tutti i sensori
  digitalWrite(SHT_LOX1, HIGH);
  digitalWrite(SHT_LOX2, HIGH);
  digitalWrite(SHT_LOX3, HIGH);
  digitalWrite(SHT_LOX4, HIGH);
  digitalWrite(SHT_LOX5, HIGH);
  delay(100);
  
  Serial.println(F("Inizializzazione sensori (timeout 10s)..."));
  
  unsigned long init_timeout = millis() + 10000;
  int sensori_ok = 0;
  
  // Tenta di inizializzare tutti i sensori in parallelo con timeout globale
  while (millis() < init_timeout) {
    digitalWrite(SHT_LOX1, HIGH);
    digitalWrite(SHT_LOX2, LOW);
    digitalWrite(SHT_LOX3, LOW);
    digitalWrite(SHT_LOX4, LOW);
    digitalWrite(SHT_LOX5, LOW);
    if (lox1.begin(LOX1_ADDRESS)) { Serial.println(F("LOX1 OK")); sensori_ok++; break; }
    delay(50);
  }
  
  delay(100);
  
  init_timeout = millis() + 5000;
  while (millis() < init_timeout) {
    digitalWrite(SHT_LOX2, HIGH);
    if (lox2.begin(LOX2_ADDRESS)) { Serial.println(F("LOX2 OK")); sensori_ok++; break; }
    delay(50);
  }
  
  delay(100);
  
  init_timeout = millis() + 5000;
  while (millis() < init_timeout) {
    digitalWrite(SHT_LOX3, HIGH);
    if (lox3.begin(LOX3_ADDRESS)) { Serial.println(F("LOX3 OK")); sensori_ok++; break; }
    delay(50);
  }
  
  delay(100);
  
  init_timeout = millis() + 5000;
  while (millis() < init_timeout) {
    digitalWrite(SHT_LOX4, HIGH);
    if (lox4.begin(LOX4_ADDRESS)) { Serial.println(F("LOX4 OK")); sensori_ok++; break; }
    delay(50);
  }
  
  delay(100);
  
  init_timeout = millis() + 5000;
  while (millis() < init_timeout) {
    digitalWrite(SHT_LOX5, HIGH);
    if (lox5.begin(LOX5_ADDRESS)) { 
      Serial.println(F("LOX5 OK"));
      lox5.configSensor(Adafruit_VL53L0X::VL53L0X_SENSE_HIGH_SPEED);
      sensori_ok++; 
      break; 
    }
    delay(50);
  }
  
  Serial.print(F("Sensori inizializzati: "));
  Serial.println(sensori_ok);
  Serial.println(F("Setup completato!\n"));
  
  stampa_menu_principale();
}

// ============ LOOP ============
void loop()
{
  if (!Serial.available()) return;
  
  char comando = Serial.read();
  
  switch (comando) {
    // TEST BASE
    case 't':
    case 'T':
      Serial.println(F("\nLetture TOF continue (premi 'q' per fermare)..."));
      while (true) {
        if (Serial.available()) {
          char c = Serial.read();
          if (c == 'q' || c == 'Q') break;
        }
        if (millis() - lastRead >= READ_INTERVAL) {
          lastRead = millis();
          leggi_tof();
        }
      }
      stampa_menu_principale();
      break;
      
    case 'p':
    case 'P':
      test_pinza();
      stampa_menu_principale();
      break;
      
    case 'b':
    case 'B':
      test_braccio_posizioni();
      stampa_menu_principale();
      break;
      
    case 'r':
    case 'R':
      rotazione_ricerca();
      stampa_menu_principale();
      break;
      
    case 'a':
    case 'A':
      avanzamento();
      stampa_menu_principale();
      break;
    
    // CALIBRAZIONE
    case 'c':
    case 'C':
      {
        bool in_calibrazione = true;
        while (in_calibrazione) {
          menu_calibrazione();
          
          // Aspetta input
          while (!Serial.available()) delay(50);
          
          char c = Serial.read();
          
          // Ignora newline
          if (c == '\n' || c == '\r') continue;
          
          int num = -1;
          
          if (c >= '1' && c <= '9') {
            // Numero singolo 1-9
            Serial.println(c);
            num = c - '0';
          }
          else if (c >= 'A' && c <= 'K') {
            // Lettera A-K = 10-20
            Serial.println(c);
            num = 10 + (c - 'A');
          }
          else if (c >= 'a' && c <= 'k') {
            // Lettera minuscola - converti a maiuscola
            Serial.println((char)(c - 32));
            num = 10 + (c - 'a');
          }
          else if (c == 'q' || c == 'Q') {
            Serial.println(F("\nUscita dal menu calibrazione"));
            in_calibrazione = false;
          }
          else if (c != ' ') {
            Serial.println(F("\nComando non riconosciuto"));
            delay(500);
            continue;
          }
          else {
            continue;
          }
          
          if (num >= 1 && num <= 20) {
            modifica_parametro_interattivo(num);
          }
        }
      }
      stampa_menu_principale();
      break;
      
    // TEST PRESA E RILASCIO
    case 'j':
    case 'J':
      test_braccio_singolo();
      stampa_menu_principale();
      break;
      
    case 'm':
    case 'M':
      test_presa();
      stampa_menu_principale();
      break;
      
    case 'n':
    case 'N':
      test_rilascio();
      stampa_menu_principale();
      break;
      
    case 'e':
    case 'E':
      test_rilascio_automatico();
      stampa_menu_principale();
      break;
    
    // SEQUENZE
    case 'x':
    case 'X':
      sequenza_presa_pallina();
      stampa_menu_principale();
      break;
      
    default:
      if (comando != '\n' && comando != '\r') {
        Serial.print(F("Comando non riconosciuto: "));
        Serial.println(comando);
      }
  }
}
