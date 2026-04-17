#include <Arduino.h>
#include "robot.h"
#include "functions.h"

namespace
{
enum VisionTarget : uint8_t
{
  VT_PALLA_MORTA = VISION_TARGET_PALLA_MORTA,
  VT_PALLA_VIVA = VISION_TARGET_PALLA_VIVA,
  VT_SPONDA_ROSSA = VISION_TARGET_SPONDA_ROSSA,
  VT_SPONDA_VERDE = VISION_TARGET_SPONDA_VERDE
};

enum RoomVisionStage : uint8_t
{
  RV_STAGE_INIT = 0,
  RV_STAGE_SEARCH_BALL,
  RV_STAGE_PICK_BALL,
  RV_STAGE_VERIFY_BALL,
  RV_STAGE_SEARCH_DOCK,
  RV_STAGE_RELEASE_BALL,
  RV_STAGE_SEARCH_RED_EXIT,
  RV_STAGE_EXIT_WALL
};

const int ROOM_LINE_DETECT_LIMIT = 1000;
const uint8_t ROOM_PWM_AVANTI = 140;
const uint8_t ROOM_PWM_GIRA = 120;
const unsigned long ROOM_T_NO_DETECT_REPOSITION = 4200;
const unsigned long ROOM_T_VERIFICA_PRESA = 900;
const uint16_t ROOM_TOF_PRESA_MM = 95;
const uint16_t ROOM_TOF_CROLLO_PRESA_MM = 60;
const uint16_t ROOM_TOF_RILASCIO_MM = 90;
const uint16_t ROOM_TOF_CROLLO_RILASCIO_MM = 50;

const int ROOM_PINZA_APERTA = 68;
const int ROOM_PINZA_CHIUSA = 5;
const int ROOM_BRACCIO_ALTO = 38;
const int ROOM_BRACCIO_RICERCA = 78;
const int ROOM_BRACCIO_PRESA = 155;
const int ROOM_BRACCIO_SPONDA = 116;
const int ROOM_BRACCIO_RILASCIO = 132;

RoomVisionStage rv_stage = RV_STAGE_INIT;
VisionTarget rv_ball_target = VT_PALLA_VIVA;
VisionTarget rv_dock_target = VT_SPONDA_VERDE;
int8_t rv_ball_in_pinza = -1;
uint8_t rv_live_left = STANZA_VISION_N_PALLINE_VIVE;
uint8_t rv_dead_left = STANZA_VISION_N_PALLINE_MORTE;
bool rv_task_done = false;
unsigned long rv_t_no_detect = 0;
int rv_tof_prev = -1;

void room_stop()
{
  mot_sx.writeMicroseconds(ZERO_SX);
  mot_dx.writeMicroseconds(ZERO_DX);
  mot_post.writeMicroseconds(ZERO_B);
}

void room_avanti(uint8_t pwm)
{
  mot_sx.writeMicroseconds(ZERO_SX + pwm);
  mot_dx.writeMicroseconds(ZERO_DX - pwm);
  mot_post.writeMicroseconds(ZERO_B - pwm);
}

void room_indietro(uint8_t pwm)
{
  mot_sx.writeMicroseconds(ZERO_SX - pwm);
  mot_dx.writeMicroseconds(ZERO_DX + pwm);
  mot_post.writeMicroseconds(ZERO_B + pwm);
}

void room_gira_sx(uint8_t pwm)
{
  mot_sx.writeMicroseconds(ZERO_SX - pwm);
  mot_dx.writeMicroseconds(ZERO_DX - pwm);
  mot_post.writeMicroseconds(ZERO_B);
}

void room_gira_dx(uint8_t pwm)
{
  mot_sx.writeMicroseconds(ZERO_SX + pwm);
  mot_dx.writeMicroseconds(ZERO_DX + pwm);
  mot_post.writeMicroseconds(ZERO_B);
}

void room_move_servo_slow(Servo &servo, int target, unsigned long step_delay_ms)
{
  int pos = servo.read();
  if (pos < 0 || pos > 180)
    pos = target;

  if (target > pos)
  {
    for (int i = pos; i <= target; i++)
    {
      servo.write(i);
      delay(step_delay_ms);
    }
  }
  else
  {
    for (int i = pos; i >= target; i--)
    {
      servo.write(i);
      delay(step_delay_ms);
    }
  }
}

void room_set_ball_pose()
{
  room_move_servo_slow(s1, ROOM_PINZA_APERTA, 10);
  room_move_servo_slow(s2, ROOM_BRACCIO_RICERCA, 10);
}

void room_set_dock_pose()
{
  room_move_servo_slow(s2, ROOM_BRACCIO_SPONDA, 10);
}

void room_set_safe_pose()
{
  room_move_servo_slow(s2, ROOM_BRACCIO_ALTO, 10);
  room_move_servo_slow(s1, ROOM_PINZA_CHIUSA, 10);
}

void room_set_vision_target(VisionTarget target)
{
  uint8_t code = static_cast<uint8_t>(target);
  digitalWrite(PIN_TYPE_0, (code & 0x01) ? HIGH : LOW);
  digitalWrite(PIN_TYPE_1, (code & 0x02) ? HIGH : LOW);
}

bool room_linea_bordo()
{
  line_position = IR_board.line();
  return (line_position > -ROOM_LINE_DETECT_LIMIT && line_position < ROOM_LINE_DETECT_LIMIT);
}

void room_reposition_interno()
{
  room_stop();
  delay(80);

  if (room_linea_bordo())
  {
    room_indietro(ROOM_PWM_AVANTI);
    delay(450);
    room_gira_dx(ROOM_PWM_GIRA);
    delay(650);
  }
  else
  {
    room_avanti(ROOM_PWM_AVANTI);
    delay(500);
    room_gira_sx(ROOM_PWM_GIRA);
    delay(520);
  }

  room_stop();
  delay(100);
}

bool room_tof_crollato(uint16_t soglia_vicina_mm, uint16_t soglia_crollo_mm)
{
  read_tof_front();
  int dist_now = dist_read[4];

  if (dist_now <= 0 || dist_now > 2500)
  {
    rv_tof_prev = -1;
    return false;
  }

  bool crollo = (dist_now <= static_cast<int>(soglia_vicina_mm));

  if (rv_tof_prev > 0)
  {
    if ((rv_tof_prev - dist_now) >= static_cast<int>(soglia_crollo_mm) && dist_now <= static_cast<int>(soglia_vicina_mm) + 130)
    {
      crollo = true;
    }
  }

  rv_tof_prev = dist_now;
  return crollo;
}

bool room_track_target(VisionTarget target, uint16_t soglia_vicina_mm, uint16_t soglia_crollo_mm)
{
  if (room_linea_bordo())
  {
    room_reposition_interno();
    rv_t_no_detect = millis();
    rv_tof_prev = -1;
    return false;
  }

  room_set_vision_target(target);

  if (digitalRead(PIN_OBJ_DETECTED) == HIGH)
  {
    bool align_l = (digitalRead(PIN_ALIGN_L) == HIGH);
    bool align_r = (digitalRead(PIN_ALIGN_R) == HIGH);

    if (align_l && align_r)
    {
      room_avanti(ROOM_PWM_AVANTI);
      if (room_tof_crollato(soglia_vicina_mm, soglia_crollo_mm))
      {
        room_stop();
        return true;
      }
    }
    else if (align_l && !align_r)
    {
      room_gira_sx(ROOM_PWM_GIRA);
    }
    else if (!align_l && align_r)
    {
      room_gira_dx(ROOM_PWM_GIRA);
    }
    else
    {
      room_gira_dx(ROOM_PWM_GIRA);
    }

    rv_t_no_detect = millis();
  }
  else
  {
    room_gira_dx(ROOM_PWM_GIRA);

    if (millis() - rv_t_no_detect > ROOM_T_NO_DETECT_REPOSITION)
    {
      room_reposition_interno();
      rv_t_no_detect = millis();
      rv_tof_prev = -1;
    }
  }

  return false;
}

void room_esegui_presa()
{
  room_stop();
  delay(120);
  room_move_servo_slow(s1, ROOM_PINZA_APERTA, 10);
  room_move_servo_slow(s2, ROOM_BRACCIO_PRESA, 10);
  room_move_servo_slow(s1, ROOM_PINZA_CHIUSA, 10);
  delay(150);
  room_move_servo_slow(s2, ROOM_BRACCIO_ALTO, 10);
}

void room_esegui_rilascio()
{
  room_stop();
  delay(120);
  room_move_servo_slow(s2, ROOM_BRACCIO_RILASCIO, 10);
  room_move_servo_slow(s1, ROOM_PINZA_APERTA, 10);
  delay(200);
  room_move_servo_slow(s2, ROOM_BRACCIO_ALTO, 10);
  room_move_servo_slow(s1, ROOM_PINZA_CHIUSA, 10);
}

bool room_verifica_presa_ok(VisionTarget ball_type)
{
  room_set_vision_target(ball_type);

  uint8_t detect_cnt = 0;
  unsigned long t0 = millis();

  while (millis() - t0 < ROOM_T_VERIFICA_PRESA)
  {
    room_gira_dx(ROOM_PWM_GIRA - 20);

    if (digitalRead(PIN_OBJ_DETECTED) == HIGH)
    {
      if (detect_cnt < 10)
        detect_cnt++;
    }

    if (detect_cnt >= 4)
      break;
  }

  room_stop();

  // Se continua a vedere la stessa pallina attorno al robot, la presa e' probabilmente fallita.
  return (detect_cnt < 4);
}

bool room_pinza_conduttiva()
{
  return (digitalRead(sens_condt) == STANZA_VISION_COND_ATTIVA);
}

void room_inversione_uscita()
{
  room_stop();
  delay(120);
  room_gira_dx(ROOM_PWM_GIRA);
  delay(3200);
  room_avanti(ROOM_PWM_AVANTI);
  delay(700);
  room_stop();
}

} // namespace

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

void room_vision_reset()
{
  rv_stage = RV_STAGE_INIT;
  rv_ball_target = VT_PALLA_VIVA;
  rv_dock_target = VT_SPONDA_VERDE;
  rv_ball_in_pinza = -1;
  rv_live_left = STANZA_VISION_N_PALLINE_VIVE;
  rv_dead_left = STANZA_VISION_N_PALLINE_MORTE;
  rv_task_done = false;
  rv_t_no_detect = 0;
  rv_tof_prev = -1;
  entry_room = 0;

  digitalWrite(PIN_VISION_TRIG, LOW);
  digitalWrite(PIN_TYPE_0, LOW);
  digitalWrite(PIN_TYPE_1, LOW);
}

void gestisci_stanza_visione()
{
#if ABILITA_STANZA_VISIONE == 0
  wall_follower();
  return;
#else
  digitalWrite(PIN_VISION_TRIG, HIGH);

  if (entry_room == 0)
  {
    entry_room = 1;
    room_stop();

    // All'ingresso avanza un po' e inizia a ruotare per la prima scansione.
    room_avanti(ROOM_PWM_AVANTI);
    delay(700);
    room_gira_dx(ROOM_PWM_GIRA);
    delay(450);
    room_stop();

    rv_t_no_detect = millis();
    rv_tof_prev = -1;

    if (room_complet == 1 || rv_task_done)
    {
      room_set_safe_pose();
      rv_stage = RV_STAGE_SEARCH_RED_EXIT;
    }
    else
    {
      room_set_ball_pose();
      rv_ball_target = (rv_live_left > 0) ? VT_PALLA_VIVA : VT_PALLA_MORTA;
      rv_stage = RV_STAGE_SEARCH_BALL;
    }
  }

  switch (rv_stage)
  {
  case RV_STAGE_INIT:
    rv_stage = RV_STAGE_SEARCH_BALL;
    break;

  case RV_STAGE_SEARCH_BALL:
    if (room_track_target(rv_ball_target, ROOM_TOF_PRESA_MM, ROOM_TOF_CROLLO_PRESA_MM))
    {
      rv_stage = RV_STAGE_PICK_BALL;
    }
    break;

  case RV_STAGE_PICK_BALL:
    room_esegui_presa();
    rv_stage = RV_STAGE_VERIFY_BALL;
    break;

  case RV_STAGE_VERIFY_BALL:
    if (room_verifica_presa_ok(rv_ball_target))
    {
      rv_ball_in_pinza = static_cast<int8_t>(rv_ball_target);
      rv_dock_target = (rv_ball_target == VT_PALLA_VIVA) ? VT_SPONDA_VERDE : VT_SPONDA_ROSSA;
      room_set_dock_pose();
      rv_stage = RV_STAGE_SEARCH_DOCK;
    }
    else
    {
      rv_ball_in_pinza = -1;
      room_set_ball_pose();
      rv_stage = RV_STAGE_SEARCH_BALL;
    }

    rv_t_no_detect = millis();
    rv_tof_prev = -1;
    break;

  case RV_STAGE_SEARCH_DOCK:
    if (room_track_target(rv_dock_target, ROOM_TOF_RILASCIO_MM, ROOM_TOF_CROLLO_RILASCIO_MM))
    {
      rv_stage = RV_STAGE_RELEASE_BALL;
    }
    break;

  case RV_STAGE_RELEASE_BALL:
    room_esegui_rilascio();

    if (rv_ball_in_pinza == static_cast<int8_t>(VT_PALLA_VIVA) && rv_live_left > 0)
    {
      rv_live_left--;
    }
    else if (rv_ball_in_pinza == static_cast<int8_t>(VT_PALLA_MORTA) && rv_dead_left > 0)
    {
      rv_dead_left--;
    }

    rv_ball_in_pinza = -1;

    if (rv_live_left > 0)
    {
      rv_ball_target = VT_PALLA_VIVA;
      room_set_ball_pose();
      rv_stage = RV_STAGE_SEARCH_BALL;
    }
    else if (rv_dead_left > 0)
    {
      rv_ball_target = VT_PALLA_MORTA;
      room_set_ball_pose();
      rv_stage = RV_STAGE_SEARCH_BALL;
    }
    else
    {
      rv_task_done = true;
      room_set_safe_pose();
      rv_stage = RV_STAGE_SEARCH_RED_EXIT;
    }

    rv_t_no_detect = millis();
    rv_tof_prev = -1;
    break;

  case RV_STAGE_SEARCH_RED_EXIT:
    if (room_track_target(VT_SPONDA_ROSSA, ROOM_TOF_RILASCIO_MM, ROOM_TOF_CROLLO_RILASCIO_MM))
    {
      room_set_safe_pose();
      rv_stage = RV_STAGE_EXIT_WALL;
    }
    break;

  case RV_STAGE_EXIT_WALL:
    if (room_pinza_conduttiva())
    {
      room_inversione_uscita();
      rv_stage = RV_STAGE_SEARCH_RED_EXIT;
      rv_t_no_detect = millis();
      rv_tof_prev = -1;
      break;
    }

    // Uscita stanza costeggiando parete dopo aver trovato la sponda rossa.
    wall_follower();

    if (stato != ROOM)
    {
      entry_room = 0;
      rv_stage = RV_STAGE_SEARCH_RED_EXIT;
      digitalWrite(PIN_VISION_TRIG, LOW);
      digitalWrite(PIN_TYPE_0, LOW);
      digitalWrite(PIN_TYPE_1, LOW);
    }
    break;
  }
#endif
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
  
