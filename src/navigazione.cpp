#include <Arduino.h>
#include "robot.h"
#include "functions.h"


//=================== FUNZIONI PER LO SPOSTAMENTO DEL ROBOT =========================


/************************************************************************************/
/*                            void fermati(vel)                                     */
/*      ferma il robot                                                              */
/************************************************************************************/
void fermati(){
  vel_sx=0;
  SET_VSX;
  vel_dx=0;
  SET_VDX;
  SET_VPOST;
}

// effettuano uno spostamento alla velocita' vel per time millisecondi
// se time=0 effettuano un movimento per un tempo infinito
void avanza(int vel, int time){
  vel_sx=vel;
  SET_VSX;
  vel_dx=vel;
  SET_VDX;
  SET_VPOST;
  if(time>0){
    delay(time);
    fermati();
  }
}

void ruota_sx(int vel, int time){
  vel_sx=-vel;
  SET_VSX;
  vel_dx=vel;
  SET_VDX;
  SET_VPOST;
  if(time>0){
    delay(time);
    fermati();
  }
}

void ruota_dx(int vel, int time){
  vel_sx=vel;
  SET_VSX;
  vel_dx=-vel;
  SET_VDX;
  SET_VPOST;
  if(time>0){
    delay(time);
    fermati();
  }
}



// ruota di un angolo specificato con errore max 2°
// angolo positivo => senso orario
void ruota_ang(int ang_d) {
  int ang_0, ang_f, ang;
  
  if(ang_d > 0) {
    ang_f = ang_0 + ang_d;
    if(ang_f > 360)
      ang_f = ang_f - 360;
    ruota_dx(VEL_2,0);
    while((ang<ang_f-2) || (ang>ang_f+2)){
      delay(10);
    }
    fermati();
  }
  if(ang_d < 0) {
    ang_f = ang_0 + ang_d;
    if(ang_f < 0)
      ang_f = ang_f + 360;
    ruota_sx(VEL_2,0);
    while((ang<ang_f-2) || (ang>ang_f+2)){
      delay(10);
    }
    fermati();
  }
}


/************************************************************************************/
/*                      void follow_line(int vel)                                   */
/*      controllore PID - usa la variabile globale line_position                    */
/*      vel e' la velocita' di avanzamneto                                          */
/************************************************************************************/
void follow_line(int vel) {
  if(line_position<-1200) line_position=-1750;
  if(line_position>1200) line_position=1750;

  switch(line_position) {
     case 1750: vel_sx=-100;
                SET_VSX;
                vel_dx=10;
                SET_VDX;
                SET_VPOST;
                delay(150);
                break;
     case -1750: 
                vel_sx=10;
                SET_VSX;
                vel_dx=-100;
                SET_VDX;
                SET_VPOST;
                delay(150);
                break;
     default: error = (float)line_position;
             kp=2.5;
             kd=0.1;
             PV = kp * error;
             
             if (PV > 2*vel)
               PV = 2*vel;
             if (PV < -2*vel)
               PV = -2*vel;
             vel_sx = vel + PV;
             vel_dx = vel - PV;

             SET_VSX;
             SET_VDX;
             SET_VPOST;
             break;
  }
}   


// sensore frontale implementato - riduce la velocità se non vede la riga
// e aumenta quando la vede x un tempo stabilito

void segui_riga(){

if(mem_start == 0)            // se prima esecuzione (partenza)
{
  mot_sx.writeMicroseconds(ZERO_SX+200);      // parti in avanti  100 ms 
  mot_dx.writeMicroseconds(ZERO_DX-200);
  mot_post.writeMicroseconds(ZERO_B-200);
  delay(100);
  mem_start = 1;
}

if (IR_board.checkLinea())
{
  linea_front = 1;            //se sensore frontale vede linea
}
else
{
  linea_front = 0;            //se non vede linea
}

                                                                              //se nel range e sens. frontale vede linea
                                                                              // oppure se braccio avanti

if(((line_position > -limit)&&(line_position < limit) && linea_front == 1))    
{
  digitalWrite(LED_V, HIGH);        // il LED si accende solo quando i sensori dietro sono in centro
                                    // e il sensore davanti rileva la linea
  if(millis() - t_prec > 300)       // se trascorso 300 ms
  {
    velo = 500;     //450 -- 500    //aumenta velocità
  }
}

else  
{
  digitalWrite(LED_V, LOW);       // altrimenti riduci velocità (se non vede linea sens frontale)
  velo = 400;     
  t_prec = millis();              //memorizza il tempo attuale 
}



if((line_position > -limit)&&(line_position < limit))   //se nel range motori azionati a velocità velo (variabile)
{
  
  velsx = ZERO_SX+velo;
  veldx = ZERO_DX-velo;
  velb = ZERO_B-velo;
  mot_sx.writeMicroseconds(ZERO_SX+velo);
  mot_dx.writeMicroseconds(ZERO_DX-velo);
  mot_post.writeMicroseconds(ZERO_B-velo);

}
                                                               
if((((line_position <= -(limit+100)) && linea_front == 1) && !(IR_board.checkGreenDx() || IR_board.checkGreenSx())))         

                                                          // se fuori limite +100 a sinistra e vedi frontale, procedi dritto
{    
  mot_sx.writeMicroseconds(ZERO_SX+200);
  mot_dx.writeMicroseconds(ZERO_DX-200);
  mot_post.writeMicroseconds(ZERO_B-200);

}

if((line_position <= -limit) && linea_front == 0)
{                                             
  int valmap = map(line_position, -limit, -1750, 15, (2*velo));
  
  velsx = ZERO_SX-valmap;
  veldx = ZERO_DX-velo;
  velb = ZERO_B-velo/4;
    
  mot_sx.writeMicroseconds(velsx);
  mot_dx.writeMicroseconds(ZERO_DX-velo);
  mot_post.writeMicroseconds(velb);
}

             
if((((line_position >= (limit+100)) && linea_front == 1) && !(IR_board.checkGreenDx() || IR_board.checkGreenSx())))              

                                                                // se fuori limite +100 a destra e vedi frontale e non in salita  
                                                                // procedi diritto                                                           
{
  mot_sx.writeMicroseconds(ZERO_SX+200);
  mot_dx.writeMicroseconds(ZERO_DX-200);
  mot_post.writeMicroseconds(ZERO_B-200);
  

}

if((line_position >= limit) && linea_front == 0)
{
  int valmap = map(line_position, limit, 1750, 15, (2*velo));
  
  veldx = ZERO_DX+valmap;
  velsx = ZERO_SX+velo;
  velb = ZERO_B-velo/4;
      
  mot_sx.writeMicroseconds(velsx);
  mot_dx.writeMicroseconds(veldx);
  mot_post.writeMicroseconds(velb);
}
}  







// controllore PID - usa la variabile globale line_position
// vel e' la velocita' di avanzamneto (bassa)
void follow_line_slow(int vel) {
  switch(line_position) {
     case 0:    vel_sx=-150;
                SET_VSX;
                vel_dx=150;
                SET_VDX;
                SET_VPOST;
                break;
     case 3500: vel_sx=150;
                SET_VSX;
                vel_dx=-150;
                SET_VDX;
                SET_VPOST;
                break;
     default: error = (float)line_position - 1750;
             kp=0.2;
             kd=0.2;
             PV = kp * error + kd * (error - lastError);
             lastError = error;
             if (PV > 2*vel)
               PV = 2*vel;
             if (PV < -2*vel)
               PV = -2*vel;
             vel_sx = vel + PV;
             vel_dx = vel - PV;

             if((vel_sx>0) && (vel_sx<5)) vel_sx=5;
             if((vel_sx<0) && (vel_sx>-5)) vel_sx=-5;
             if((vel_dx>0) && (vel_dx<5)) vel_dx=5;
             if((vel_dx<0) && (vel_dx>-5)) vel_dx=-5;

             SET_VSX;
             SET_VDX;
             SET_VPOST;
             break;
  }
}


void follow_line_sx(int vel) {
  switch(line_position) {
     case 0:  vel_sx=-150;
             SET_VSX;
             vel_dx=150;
             SET_VDX;
             SET_VPOST;
             break;
  case 3500: vel_sx=150;
             SET_VSX;
             vel_dx=-150;
             SET_VDX;
             SET_VPOST;
             break;
     default: error = (float)line_position - 2250;
             kp=0.2;
             kd=0.3;
             PV = kp * error + kd * (error - lastError);
             lastError = error;
             if (PV > 2*vel)
               PV = 2*vel;
             if (PV < -2*vel)
               PV = -2*vel;
             vel_sx = vel + PV;
             vel_dx = vel - PV;

             if((vel_sx>0) && (vel_sx<10)) vel_sx=10;
             if((vel_sx<0) && (vel_sx>-10)) vel_sx=-10;
             if((vel_dx>0) && (vel_dx<10)) vel_dx=10;
             if((vel_dx<0) && (vel_dx>-10)) vel_dx=-10;

             SET_VSX;
             SET_VDX;
             SET_VPOST;
             break;
  }
}
  
void follow_line_dx(int vel) {
  switch(line_position) {
     case 0: vel_sx=-150;
             SET_VSX;
             vel_dx=150;
             SET_VDX;
             SET_VPOST;
             break;
  case 3500: vel_sx=150;
             SET_VSX;
             vel_dx=-150;
             SET_VDX;
             SET_VPOST;
             break;
     default: error = (float)line_position - 1250;
             kp=0.2;
             kd=0.3;
             PV = kp * error + kd * (error - lastError);
             lastError = error;
             if (PV > 2*vel)
               PV = 2*vel;
             if (PV < -2*vel)
               PV = -2*vel;
             vel_sx = vel + PV;
             vel_dx = vel - PV;

             if((vel_sx>0) && (vel_sx<10)) vel_sx=10;
             if((vel_sx<0) && (vel_sx>-10)) vel_sx=-10;
             if((vel_dx>0) && (vel_dx<10)) vel_dx=10;
             if((vel_dx<0) && (vel_dx>-10)) vel_dx=-10;

             SET_VSX;
             SET_VDX;
             SET_VPOST;
             break;
  }
}



// imposta la velocita' dei motori per costeggiare la parete
// a x cm dai sensori sx del robot (con 2 US)
void segui_parete_sx(int xd) {
int sterzo, vel;
int dist, da, dp;
static uint8_t corner_detect_count = 0;

  digitalWrite(LED_R, HIGH);
  vel = VEL_3;

  // Se il frontale vede parete piena in modo stabile, trattiamo il corner come ostacolo e ruotiamo a 90°.
  read_tof_front();
  if (dist_read[4] < 130)
  {
    if (corner_detect_count < 2) corner_detect_count++;
  }
  else
  {
    corner_detect_count = 0;
  }

  if (corner_detect_count >= 2)
  {
    corner_detect_count = 0;
    fermati();
    delay(100);
    RUOTA90_OR;
    delay(80);
    return;
  }

  read_tof_sensors_sx();
  da = dist_read[2];
  dp = dist_read[3]+5;

  if(da > 150)
  {
    avanti(25,0);
  }
  else{
    dist = (da+dp)/2;
    sterzo =((xd-dist)*1 + (dp-da)*1);

    if(sterzo>vel)sterzo=vel-5;
    if(sterzo<-vel)sterzo=-vel-5;
    
    vel_sx=vel+sterzo;
    SET_VSX;
    vel_dx=vel-sterzo;
    SET_VDX;
    SET_VPOST;
  }
}

   
// imposta la velocita' dei motori per costeggiare la parete
// a x cm dai sensori dx del robot (con 2 US)
void segui_parete_dx(int xd) {
int sterzo, vel;
float dist, da, dp, x;

  vel = VEL_3;
  da = read_US_adx_fast();
  dp = read_US_pdx_fast();
  x = (float)xd;
  dist = (da+dp)/2.0;
  sterzo = (int)((x-dist)*5.0 + (dp-da)*10.0);

  if(sterzo>vel)sterzo=vel;
  if(sterzo<-vel)sterzo=-vel;
 
  vel_sx=vel - sterzo;
  SET_VSX;
  vel_dx=vel+sterzo;
  SET_VDX;
  SET_VPOST;
}


// mette il robot parallelo alla parete sx
void allinea_parete_sx() {
float da, dp;

  dp = read_US_psx_fast()+2.2;
  delay(10);
  da = read_US_asx_fast();
  delay(10);
  while(abs(da-dp)>0.5) {
    if(da>dp) ruota_sx(VEL_1, 0);
    if(da<dp) ruota_dx(VEL_1, 0);
    dp = read_US_psx_fast()+2.2;
    delay(10);
    da = read_US_asx_fast();
    delay(10);
  }
  fermati(); 
}

// mette il robot parallelo alla parete dx
void allinea_parete_dx() {
float da, dp;

  da = read_US_adx_fast();
  dp = read_US_pdx_fast() + 1.0;
  while(abs(da-dp)>0.5) {
    if(da>dp) ruota_dx(VEL_1, 0);
    if(da<dp) ruota_sx(VEL_1, 0);
    da = read_US_adx_fast();
    delay(10);
    dp = read_US_pdx_fast() + 1.0;
    delay(10);
  }
  fermati();    
}



// mette il robot perpendicolare alla parete
void allinea_front() {
float dx, sx, vel;

  sx = read_US_sx_fast();
  delay(20);
  dx = read_US_dx_fast();
  delay(20);
  while(abs(sx-dx)>0.05) {
    sx = read_US_sx_fast();
    delay(20);
    dx = read_US_dx_fast();
    delay(20);
    if((sx-dx)>5) ruota_sx(VEL_2, 0);
    else
    if((dx-sx)>5) ruota_dx(VEL_2, 0);
    else {
      vel = int((dx-sx)*15);
      if(vel>VEL_2) vel=VEL_2;
      if(vel<-VEL_2) vel=-VEL_2;
      ruota_sx(vel,0);
    }
  }
}


void follow_line_up(int vel) {
  switch(line_position) {
     case 0:    avanza(vel,0);
                break;
     case 3500: avanza(vel,0);
                break;
     default: error = (float)line_position - 1750;
             kp=0.2;
             kd=0.1;
             PV = kp * error + kd * (error - lastError);
             lastError = error;
             if (PV > vel)
               PV = vel;
             if (PV < -vel)
               PV = -vel;
             vel_sx = vel + PV;
             vel_dx = vel - PV;

             if((vel_sx>0) && (vel_sx<10)) vel_sx=10;
             if((vel_sx<0) && (vel_sx>-10)) vel_sx=-10;
             if((vel_dx>0) && (vel_dx<10)) vel_dx=10;
             if((vel_dx<0) && (vel_dx>-10)) vel_dx=-10;

             SET_VSX;
             SET_VDX;
             SET_VPOST;
             break;
  }
}


void avanti(int vel, int sterzo) {
  if(sterzo > vel)
    sterzo = vel;
  
  vel_sx = vel + sterzo;
  vel_dx = vel - sterzo;
  SET_VSX;
  SET_VDX;
  SET_VPOST;
}
