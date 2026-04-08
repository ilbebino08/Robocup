#include <Arduino.h>
#include "robot.h"
#include "functions.h"

void allinea_pedana_sx() {
  vel_sx= -VEL_5;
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

void allinea_pedana_dx() {
  vel_dx=-VEL_5;
  vel_sx=0;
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
  
