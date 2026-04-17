#ifndef ROBOT_H
#define ROBOT_H

#include <Arduino.h>
#include <Servo.h>
#include <Adafruit_VL53L0X.h>
#include <sensorBoard.h>

// DEFINIZIONI PIN SISTEMA DI VISIONE
#define PIN_VISION_TRIG 38
#define PIN_OBJ_DETECTED 48
#define PIN_ALIGN_L 46
#define PIN_ALIGN_R 44
#define PIN_TYPE_0 42
#define PIN_TYPE_1 40

// CONFIGURAZIONE LOGICA STANZA CON VISIONE
// 1 = nuova logica stanza con visione, 0 = fallback a logica stanza precedente
#define ABILITA_STANZA_VISIONE 1

// Numero fisso palline in stanza (modificabile rapidamente da qui)
#define STANZA_VISION_N_PALLINE_VIVE 2
#define STANZA_VISION_N_PALLINE_MORTE 2

// Livello attivo sensore conduttivita' pinza in uscita stanza
#define STANZA_VISION_COND_ATTIVA LOW

// Codifica richiesta oggetti al sistema di visione (PIN_TYPE_1:PIN_TYPE_0)
#define VISION_TARGET_PALLA_MORTA 0 // 00
#define VISION_TARGET_PALLA_VIVA 1  // 01
#define VISION_TARGET_SPONDA_ROSSA 2 // 10
#define VISION_TARGET_SPONDA_VERDE 3 // 11

// DEFINIZIONI INDIRIZZI E PIN SENSORI TOF
#define LOX1_ADDRESS 0x30
#define LOX2_ADDRESS 0x31
#define LOX3_ADDRESS 0x32
#define LOX4_ADDRESS 0x33
#define LOX5_ADDRESS 0x34

#define SHT_LOX1 3
#define SHT_LOX2 5
#define SHT_LOX3 52
#define SHT_LOX4 50
#define SHT_LOX5 49

// DICHIARAZIONI OGGETTI GLOBALI SENSORI
extern Adafruit_VL53L0X lox1;
extern Adafruit_VL53L0X lox2;
extern Adafruit_VL53L0X lox3;
extern Adafruit_VL53L0X lox4;
extern Adafruit_VL53L0X lox5;

extern VL53L0X_RangingMeasurementData_t measure1;
extern VL53L0X_RangingMeasurementData_t measure2;
extern VL53L0X_RangingMeasurementData_t measure3;
extern VL53L0X_RangingMeasurementData_t measure4;
extern VL53L0X_RangingMeasurementData_t measure5;

extern BottomSensor IR_board;

extern Servo s1;
extern Servo s2;

extern int mem;
extern unsigned long prev_inv;

//MACRO
#define RUOTA45_OR ruota_dx(VEL_2, 1300)
#define RUOTA45_AOR ruota_sx(VEL_2, 1300)
#define RUOTA90_OR ruota_dx(VEL_2, 2600)
#define RUOTA90_AOR ruota_sx(VEL_2, 2600)

#define SET_VSX {vel_sx=constrain(vel_sx, -100, 100); if(vel_sx>=0) del_sx = ZERO_SX + map(vel_sx, 0, 100, 35, 950); else  del_sx = ZERO_SX - map(-vel_sx, 0, 100, 35, 950); mot_sx.writeMicroseconds(del_sx);} 
#define SET_VDX {vel_dx=constrain(vel_dx, -100, 100); if(vel_dx>=0) del_dx = ZERO_DX - map(vel_dx, 0, 100, 40, 950); else  del_dx = ZERO_DX + map(-vel_dx, 0, 100, 40, 950); mot_dx.writeMicroseconds(del_dx);}  
#define SET_VPOST {del_sx = map(del_sx,0,3000,3000,0); del = (del_sx + del_dx)/2; mot_post.writeMicroseconds(del);}

#define ZERO_SX   1500    // negativo incrementa velocita'
#define ZERO_DX   1500    // positivo incrementa velocita'
#define ZERO_B    1500 


//================== COLLEGAMENTI DI I/O ===============================

// COMANDI SERVO TRAZIONE
#define  SERVO_SXF   30
#define  SERVO_DXF   29
#define  SERVO_POST  27

//RANGE LINEA

#define limit       140       //200 -- 180 -- 120 -- 160 -- 140
#define ext_lim     130      //estensione limite per riconoscimento linea in retromarcia - 80 - 100

// SWITCH GIOVANNI

#define sw1 12
#define sw2 13


// ULTRASUONI GIOVANNI


//TIMER SENSORE FRONTALE - TIMER

extern unsigned long t_prec;
extern unsigned long t_obsta;
extern unsigned long t_room;
extern unsigned long t_salita;
extern unsigned long t_green;
extern unsigned long t_rear;
extern unsigned long t_race_max;          //timer tempo massimo gara
extern unsigned long t_findballs;         // tempo cerca palline lungo perimetro
extern unsigned long t_curva_random;
extern unsigned long t_color;
extern unsigned long t_room_complet;      // timer per non vedere verdi uscita stanza
extern unsigned long t_entry_room;       // timer entrata in room per trovare parete laterale


extern uint16_t readings[12];              // variabili spectral laterale
extern float counts[12];

extern unsigned long Tempo1, Tempo2;       // variabili per gestione ultrasuoni frontali (tempo e centimetri)
extern float cent1, cent2;

extern int count_front;                //conteggio cicli per lettura sensore frontale tof

extern int linea_front;                //memoria linea frontale 

extern int c_spect;

extern int c;

extern int mem_start;                  // memoria per ricordare partenza

extern int count_balls;                // conteggio palline trovate

extern int dps, das;                       //variabili distanza tof laterali

extern int first_start;                    //veriabile memoria prima partenza (per attivazione timer di gara)
extern int mem_findballs;                  // variabile memoria primo minuto nella stanza

extern int dir_random;                     // variazione tempo rotazione in cerca-uscita

extern int curva_random;

extern int stato_mem;

extern int rosso_mem;

extern int exit_green;                   // memoria per non vedere verdi uscita stanza

extern int count_tof_room;               // conteggio cicli tof stanza


//ARRAY lettura distanza TOF

extern int dist_read[6];       // array per letture valori TOF

// timer ingresso stanza

extern unsigned long millis_room;

extern int entry_room;
extern int room_complet;
extern int mem_room;


extern int dist, da, dp, x;
extern int timer_axis;

extern int test_rosso;           // se 0, non testare rosso 

extern int room_sect;            // memoria settori stanza


// COMANDI MANIPOLATORE




// SEGNALI SENSORI US
const int TRIG_SX=45;       //US frontale sinistro
const int ECHO_SX=43;

const int TRIG_DX=25;       //US frontale destro
const int ECHO_DX=23;

const int TRIG_ASX=41;      //US anteriore sinistro
const int ECHO_ASX=39;

const int TRIG_PSX=22;      //US posteriore sinistro
const int ECHO_PSX=24;

const int TRIG_ADX=4;      //US anteriore destro
const int ECHO_ADX=5;

const int TRIG_PDX=2;      //US posteriore destro
const int ECHO_PDX=3;

const int TRIG_FR=37;       //US frontale (pinza)
const int ECHO_FR=35;


extern int velo;
extern int velsx;
extern int veldx;
extern int velb;

extern int m;

extern boolean prev_green_sx;      //memoria per ricordare se visto verde a sinistra
extern boolean prev_green_dx;      //memoria per ricordare se visto verde a destra

// LED
#define LED_R   23
#define LED_V   22
#define LED_G   24

// INPUT DIGITALI
#define ST_PULS 25
#define s_prox  26
#define input_interrupt 2
#define sens_incl 39
#define sens_condt  31

// SENSORI ON-OFF

//==========================================================================


//==================== COSTANTI DI CONTROLLO ===============================

// SERVO TRAZIONE
#define ZERO_SX   1500    // negativo incrementa velocita'  1499
#define ZERO_DX   1500    // positivo incrementa velocita'


// STATI DEL SISTEMA
#define  START     0     // stato iniziale, US ostacoli attivi
#define  STANZA    1     // ingresso nella stanza
#define  OSTACOLO  2     // ricerca pallina
#define  INCROCIO  3     // ricerca pallina
#define  PEDANA    4     // ricerca pedana e rilascio pallina
#define  SALITA    5 
#define  DISCESA   6 
#define  CALIBRA   7     // in cima alla rampa, prima della discesa
#define  ATTESA    8
#define  STBY      9
#define  INVERSIONE 10
#define  OBSTACLE   11
#define  ROOM      12  
#define  FINE      13


// DIREZIONE DI SVOLTA
#define AVANTI    0
#define DESTRA    1
#define SINISTRA  2

// LATO DI COSTEGGIO IN STANZA
// Imposta a SINISTRA oppure DESTRA.
#define COSTEGGIA_LATO SINISTRA

// RICONOSCIMENTO FINE PERCORSO SU ROSSO + ASSENZA LINEA FRONTALE
// 1 = abilitato, 0 = disabilitato.
#define ABILITA_FINE_ROSSO 1

// RISULTATI DELLA SCANSIONE US
#define OK        0
#define OBST      1
#define PS_SX     2
#define PS_DX     3

//LIVELLI DELLA VELOCITA' DEI MOTORI
#define VEL_1 30
#define VEL_2 40
#define VEL_3 50
#define VEL_4 60
#define VEL_5 70
#define VEL_6 80
#define VEL_7 90
#define VEL_8 100

// TIMEOUT LETTURA US
#define US_TOUT 3000 // distanza max 45 cm
//#define US_TOUT_OBST 1600 // distanza max 10 cm   ?!?!
#define US_TOUT_OBST 6000 // distanza max 10 cm   ?!?!


//==========================================================================


//====================== VARIABILI GLOBALI =================================

extern long T;           // variabili ultrasuoni Bianca 2025
extern float cm;
extern float cm_front;
extern float cm_rear;
extern float cm_front_2;
extern float cm_rear_2;

extern Servo mot_sx, mot_dx, mot_post, arm, sport;  //creazione degli oggetti di tipo Servo

extern int vel_sx, vel_dx, del, del_sx, del_dx; // velocita' servo trazione e varibile per macro
extern unsigned int old_pos;               // posizione linea al passo precedente
extern float dist_sx, dist_dx; // distanze dagli US ostacoli
extern float dist_ssx, dist_sdx;
extern int stato;                          // stato del sistema

//unsigned int time;                  // variabile usata per la misura del tempo
extern int cross, cross_code;              // segnalazione incrocio e relativo codice
extern int room;                         // ingresso nella stanza
extern int pos_ped, dir_1, dir_2;  //posizione pedana nella stanza e direzione pareti
extern int tipo_stanza;
extern unsigned int curr_dir;            // direzione corrente misurata dalla bussola
extern int scan_step;
extern int presa_ok;
extern int n_balls;                    // n.ro di palle nel cestino
extern int uscita_en;
// CONTROLLORE PID
extern float error, lastError, PV;
extern float kp, ki, kd;
extern int line_position;
extern int ang2;
extern int uscita;
//==========================================================================

#endif // ROBOT_H
