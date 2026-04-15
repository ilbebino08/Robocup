#ifndef FUNCTIONS_H
#define FUNCTIONS_H

// Dichiarazioni funzioni da navigazione.cpp
void fermati();
void avanza(int vel, int time);
void ruota_sx(int vel, int time);
void ruota_dx(int vel, int time);
void ruota_ang(int ang_d);
void follow_line(int vel);
void segui_riga();
void follow_line_slow(int vel);
void follow_line_sx(int vel);
void follow_line_dx(int vel);
void segui_parete_sx(int xd);
void segui_parete_dx(int xd);
void allinea_parete_sx();
void allinea_parete_dx();
void allinea_front();
void follow_line_up(int vel);
void avanti(int vel, int sterzo);

// Dichiarazioni funzioni da funzioni.cpp
float read_US_sx_fast();
float read_US_dx_fast();
float read_US_sx_obst();
float read_US_dx_obst();
float read_US_psx_fast();
float read_US_asx_fast();
float read_US_pdx_fast();
float read_US_adx_fast();
float read_US_front_fast();
void min_max(int *x);
void min_max_3_float(float *x);
float read_US_sx();
float read_US_dx();
float read_US_asx();
float read_US_adx();
float read_US_psx();
float read_US_pdx();
float read_US_front();
void no_line();
void cerca_linea();
int incrocio();
void muovi_braccio(int pos);
void muovi_braccio_slow(int pos);

// Dichiarazioni funzioni da Giovanni_funz.cpp
void setID();
void read_tof_sensors();
void read_tof_sensors_sx();
void read_tof_sx_front();
void read_tof_front();
void grab_ball();
void release_ball();

// Dichiarazioni funzioni da funz_stanza.cpp
void initStanza();
void eseguiStanza();
void raccogliPallineStanza();
void esciStanza();
bool stanzaStopRichiesto();
void allinea_pedana_sx();
void allinea_pedana_dx();

// Dichiarazioni funzioni da main.cpp
void initRobotHardware();
void runRobotLoop();
void int_pulse();

#endif // FUNCTIONS_H
