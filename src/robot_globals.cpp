#include <Arduino.h>
#include <Adafruit_VL53L0X.h>
#include <sensorBoard.h>
#include <Servo.h>

#include "robot.h"

// Oggetti globali condivisi tra i moduli: sensori, servomotori e stato della gara.
Adafruit_VL53L0X lox1 = Adafruit_VL53L0X();
Adafruit_VL53L0X lox2 = Adafruit_VL53L0X();
Adafruit_VL53L0X lox3 = Adafruit_VL53L0X();
Adafruit_VL53L0X lox4 = Adafruit_VL53L0X();
Adafruit_VL53L0X lox5 = Adafruit_VL53L0X();

VL53L0X_RangingMeasurementData_t measure1;
VL53L0X_RangingMeasurementData_t measure2;
VL53L0X_RangingMeasurementData_t measure3;
VL53L0X_RangingMeasurementData_t measure4;
VL53L0X_RangingMeasurementData_t measure5;

BottomSensor IR_board;

// Servi usati per la pinza e il braccio.
Servo s1;
Servo s2;

// Timer distribuiti tra le varie macchine a stati.
unsigned long t_prec = 0;
unsigned long t_obsta = 0;
unsigned long t_room = 0;
unsigned long t_salita = 0;
unsigned long t_green = 0;
unsigned long t_rear = 0;
unsigned long t_race_max = 0;
unsigned long t_findballs = 0;
unsigned long t_curva_random = 0;
unsigned long t_color = 0;
unsigned long t_room_complet = 0;
unsigned long t_entry_room = 0;

uint16_t readings[12];
float counts[12];

unsigned long Tempo1 = 0, Tempo2 = 0;
float cent1 = 0, cent2 = 0;

int count_front = 0;
int linea_front = 0;
int c_spect = 0;
int c = 0;
int mem_start = 0;
int count_balls = 0;
int dps = 0, das = 0;
int first_start = 0;
int mem_findballs = 0;
int dir_random = 0;
int curva_random = 0;
int stato_mem = 0;
int rosso_mem = 0;
int exit_green = 0;
int count_tof_room = 0;

// Distanze lette dai TOF e memorie di supporto per il comportamento del robot.
int dist_read[6];

unsigned long millis_room = 0;
int entry_room = 0;
int room_complet = 0;
int mem_room = 0;

int dist = 0, da = 0, dp = 0, x = 0;
int timer_axis = 0;
int test_rosso = 0;
int room_sect = 1;

// Velocita' base usate dai controlli di movimento.
int velo = 400;
int velsx = ZERO_SX + velo;
int veldx = ZERO_DX - velo;
int velb = ZERO_B - velo;

int m = 0;

boolean prev_green_sx = false;
boolean prev_green_dx = false;

int mem = 0;
unsigned long prev_inv = 0;

// Variabili di stato del robot e del controllore PID.
long T = 0;
float cm = 0;
float cm_front = 0;
float cm_rear = 0;
float cm_front_2 = 0;
float cm_rear_2 = 0;

Servo mot_sx, mot_dx, mot_post, arm, sport;

int vel_sx = ZERO_SX, vel_dx = ZERO_DX, del = 0, del_sx = 0, del_dx = 0;
unsigned int old_pos = 0;
float dist_sx = 0, dist_dx = 0;
float dist_ssx = 0, dist_sdx = 0;
int stato = 0;

int cross = 0, cross_code = 0;
int room = 0;
int pos_ped = 0, dir_1 = 0, dir_2 = 0;
int tipo_stanza = 0;
unsigned int curr_dir = 0;
int scan_step = 0;
int presa_ok = 0;
int n_balls = 0;
int uscita_en = 0;
int tilt_count = 0;

float error = 0, lastError = 0, PV = 0;
float kp = 0, ki = 0, kd = 0;
int line_position = 0;
int ang2 = 0;
int uscita = 0;