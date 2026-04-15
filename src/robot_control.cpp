#include <Arduino.h>
#include <Adafruit_VL53L0X.h>
#include <Wire.h>
#include <sensorBoard.h>
#include <Servo.h>

#include "robot.h"
#include "functions.h"

void initRobotHardware()
{
	// Sequenza di bootstrap: prima i bus e i servomotori, poi i sensori e infine gli stati.
	Serial.begin(115200);
	Serial1.begin(57600);

	// SETTAGGIO SENSORE TRE ASSI

	/*Wire.begin();

	byte deviceID = accel.readDeviceID();
	if (deviceID != 0)
	{
		Serial.print("0x");
		Serial.print(deviceID, HEX);
		Serial.println("");
	}
	else
	{
		Serial.println("read device id: failed");
	}

	if (!accel.writeRate(ADXL345_RATE_200HZ))
	{
		Serial.println("write rate: failed");
	}

	if (!accel.writeRange(ADXL345_RANGE_16G))
	{
		Serial.println("write range: failed");
	}

	if (!accel.start())
	{
		Serial.println("start: failed");
	}
	*/

	//SERVOMOTORI BRACCIO

	s1.attach(28); // apri e chiudi
	s2.attach(39); // su e giù

	s1.write(5);
	s2.write(38); /* 38 su, 170 giù*/

	// I TOF devono partire uno alla volta per assegnare indirizzi I2C univoci.
	// SENSORI LASER PINOUT ***

	pinMode(SHT_LOX1, OUTPUT);
	pinMode(SHT_LOX2, OUTPUT);
	pinMode(SHT_LOX3, OUTPUT);
	pinMode(SHT_LOX4, OUTPUT);
	pinMode(SHT_LOX5, OUTPUT);
	//pinMode(SHT_LOX6, OUTPUT);

	digitalWrite(SHT_LOX1, LOW);
	digitalWrite(SHT_LOX2, LOW);
	digitalWrite(SHT_LOX3, LOW);
	digitalWrite(SHT_LOX4, LOW);
	digitalWrite(SHT_LOX5, LOW);
	//digitalWrite(SHT_LOX6, LOW);

	setID(); // assegna nuovi indirizzi sensori TOF
	Serial.println("SET ID fatto");

	//*************************

	pinMode(ST_PULS, INPUT_PULLUP);
	pinMode(LED_R, OUTPUT);
	pinMode(LED_G, OUTPUT);
	pinMode(LED_V, OUTPUT);

	pinMode(s_prox, INPUT);

	// SWITCH

	pinMode(sw1, INPUT_PULLUP);
	pinMode(sw2, INPUT_PULLUP);
	pinMode(sens_condt, INPUT_PULLUP);

	/*************************/

	/*pinMode(trig_dx_f, OUTPUT);
	pinMode(trig_dx_r, OUTPUT);
	pinMode(trig_sx_f, OUTPUT);
	pinMode(trig_sx_r, OUTPUT);

	pinMode(echo_sx_f, INPUT);
	pinMode(echo_dx_f, INPUT);
	pinMode(echo_dx_r, INPUT);
	pinMode(echo_sx_r, INPUT);

	pinMode(trig1, OUTPUT);           // ULTRASUONI FRONTALI
	pinMode(trig2, OUTPUT);
	pinMode(echo1, INPUT);
	pinMode(echo2, INPUT);*/

	mot_sx.attach(SERVO_SXF);
	mot_dx.attach(SERVO_DXF);
	mot_post.attach(SERVO_POST);

	// Il sistema parte in standby finche' il pulsante non porta il robot al ciclo operativo.
	IR_board.setCheckColor(1);
	stato = STBY;
}

void runRobotLoop()
{
	// La logica principale e' una macchina a stati: ogni stato gestisce una fase diversa della gara.
	switch (stato)
	{
	case STBY:
		// In standby distinguiamo un click breve da una pressione lunga.
	attendi:
		if (digitalRead(ST_PULS) == LOW)
		{
			t_prec = millis();
			delay(50);
		}
		else
		{
			goto attendi;
		}
		while (digitalRead(ST_PULS) == LOW)
		{
			if (millis() - t_prec > 1000)
			{
				stato = CALIBRA;
				digitalWrite(LED_R, HIGH);
				digitalWrite(LED_V, HIGH);
				digitalWrite(LED_G, HIGH);
				delay(1000);
			}
		}
		if (millis() - t_prec <= 1000)
		{
			stato = ATTESA;
			digitalWrite(LED_R, LOW);
			digitalWrite(LED_V, LOW);
			digitalWrite(LED_G, LOW);
		}
		break;

	case CALIBRA:
		// Questa fase serve solo a calibrare la linea nera prima della partenza.
		digitalWrite(LED_R, LOW);
		digitalWrite(LED_V, LOW);
		digitalWrite(LED_G, LOW);

		if (IR_board.utils.calibration())
		{
			digitalWrite(LED_V, HIGH);
			delay(2000);
			digitalWrite(LED_V, LOW);
		}
		else
		{
			digitalWrite(LED_R, HIGH);
			while (1)
				;
		}

		stato = ATTESA;
		break;

	case ATTESA:
		// Attesa pre-gara: motori fermi, LED di conferma e avvio interrupt sul pulsante.
		entry_room = 0;
		room_complet = 0;
		mem_start = 0;
		mot_sx.writeMicroseconds(ZERO_SX);
		mot_dx.writeMicroseconds(ZERO_DX);
		mot_post.writeMicroseconds(ZERO_B);
		delay(500);

		while (digitalRead(ST_PULS))
		{
			digitalWrite(LED_R, HIGH);
			delay(100);
			digitalWrite(LED_R, LOW);
			delay(100);
			digitalWrite(LED_V, HIGH);
			delay(100);
			digitalWrite(LED_V, LOW);
			delay(100);
			digitalWrite(LED_G, HIGH);
			delay(100);
			digitalWrite(LED_G, LOW);
			delay(100);
		}
		delay(1500);

		if (first_start == 0)
		{
			t_race_max = millis();
			first_start = 1;
		}

		attachInterrupt(digitalPinToInterrupt(2), int_pulse, FALLING);
		stato = START;
		break;

	case START:
		// Stato di marcia normale: qui convivono controllo linea, incroci, ostacoli e ingresso stanza.
		if (room_complet == 1 && exit_green == 1 && (millis() - t_room_complet >= 4000))
		{
			exit_green = 0;
		}

		line_position = IR_board.line();

		if (((IR_board.checkGreenSx() || IR_board.checkGreenDx()) && (line_position != 0) && (millis() - t_green > 2000)) && exit_green == 0)
		{
			stato = INCROCIO;
		}

		if (count_front == 15)
		{
			count_front = 0;
			read_tof_front();
			if ((dist_read[4] < 85))
			{
				mot_sx.writeMicroseconds(ZERO_SX);
				mot_dx.writeMicroseconds(ZERO_DX);
				mot_post.writeMicroseconds(ZERO_B);
				stato = OBSTACLE;
			}
		}
		else
		{
			count_front++;
		}

		if (line_position == 0)
		{
			// Se la linea sparisce controlliamo se e' un varco, una trasversale o una semplice perdita di traccia.
			mem = 1;
			delay(5);
			mot_sx.writeMicroseconds(ZERO_SX);
			mot_dx.writeMicroseconds(ZERO_DX);
			mot_post.writeMicroseconds(ZERO_B);
			delay(500);

			line_position = IR_board.line();

			if ((IR_board.checkGreenSx() == HIGH) && (IR_board.checkGreenDx() == HIGH))
			{
				stato = INVERSIONE;
			}
			else if ((IR_board.checkGreenSx() == LOW) && (IR_board.checkGreenDx() == HIGH))
			{
				stato = INCROCIO;
			}
			else if ((IR_board.checkGreenSx() == HIGH) && IR_board.checkGreenDx() == LOW)
			{
				stato = INCROCIO;
			}
			else
			{
				mot_sx.writeMicroseconds(ZERO_SX + 200);
				mot_dx.writeMicroseconds(ZERO_DX - 200);
				mot_post.writeMicroseconds(ZERO_B - 200);
				delay(150);
			}
		}

		if ((line_position == -1750 || line_position == 1750) && (mem == 0))
		{
			// Una lettura saturata indica una possibile interruzione di linea o una rotatoria da correggere.
			IR_board.setCheckColor(1);
			mot_sx.writeMicroseconds(ZERO_SX);
			mot_dx.writeMicroseconds(ZERO_DX);
			mot_post.writeMicroseconds(ZERO_B);
			digitalWrite(LED_V, HIGH);
			digitalWrite(LED_G, HIGH);
			digitalWrite(LED_R, HIGH);

			delay(300);

			t_color = millis();
			IR_board.setCheckColor(3);

			while (millis() - t_color <= 500)
			{
				// Prima passata: se compare un colore noto, il robot interrompe la sequenza e torna in attesa.
				line_position = IR_board.line();
				mot_sx.writeMicroseconds(ZERO_SX + 200);
				mot_dx.writeMicroseconds(ZERO_DX - 200);
				mot_post.writeMicroseconds(ZERO_B - 200);
				if (IR_board.checkColor())
				{
					mot_sx.writeMicroseconds(ZERO_SX);
					mot_dx.writeMicroseconds(ZERO_DX);
					mot_post.writeMicroseconds(ZERO_B);
					delay(500);
					stato = ATTESA;
					goto end_int_line;
				}
			}

			t_color = millis();

			while (millis() - t_color <= 500)
			{
				// Seconda passata: se non c'e' colore, il robot cerca di ritrovare la linea andando indietro.
				line_position = IR_board.line();
				mot_sx.writeMicroseconds(ZERO_SX - 200);
				mot_dx.writeMicroseconds(ZERO_DX + 200);
				mot_post.writeMicroseconds(ZERO_B + 200);
			}

			mot_sx.writeMicroseconds(ZERO_SX - 200);
			mot_dx.writeMicroseconds(ZERO_DX + 200);
			mot_post.writeMicroseconds(ZERO_B + 200);

			line_position = IR_board.line();

			while (line_position == -1750 || line_position == 1750)
			{
				line_position = IR_board.line();
			}

			delay(700);

			mot_sx.writeMicroseconds(ZERO_SX);
			mot_dx.writeMicroseconds(ZERO_DX);
			mot_post.writeMicroseconds(ZERO_B);

			delay(200);

			IR_board.line();

			if (IR_board.checkLinea())
			{
				// Se il frontale vede ancora linea, l'evento era un'interruzione e non una fuga in rotatoria.
				line_position = IR_board.line();

				if (line_position <= -(limit + 60))
				{
					velsx = ZERO_SX + 200;
					veldx = ZERO_DX + 200;
					velb = ZERO_B + 100;

					mot_sx.writeMicroseconds(velsx);
					mot_dx.writeMicroseconds(veldx);
					mot_post.writeMicroseconds(velb);
					delay(200);
					mot_sx.writeMicroseconds(ZERO_SX);
					mot_dx.writeMicroseconds(ZERO_DX);
					mot_post.writeMicroseconds(ZERO_B);
				}

				if (line_position >= (limit + 60))
				{
					velsx = ZERO_SX - 200;
					veldx = ZERO_DX - 200;
					velb = ZERO_B + 100;

					mot_sx.writeMicroseconds(velsx);
					mot_dx.writeMicroseconds(veldx);
					mot_post.writeMicroseconds(velb);
					delay(200);
					mot_sx.writeMicroseconds(ZERO_SX);
					mot_dx.writeMicroseconds(ZERO_DX);
					mot_post.writeMicroseconds(ZERO_B);
				}

				mot_sx.writeMicroseconds(ZERO_SX + 200);
				mot_dx.writeMicroseconds(ZERO_DX - 200);
				mot_post.writeMicroseconds(ZERO_B - 200);

				delay(1500);

				IR_board.setCheckColor(1);
				line_position = IR_board.line();

				while ((line_position == -1750 || line_position == 1750) && stato == START)
				{
					line_position = IR_board.line();

					if ((IR_board.checkColor() == HIGH) && stato == START && room_complet == 0)
					{
						mot_sx.writeMicroseconds(ZERO_SX);
						mot_dx.writeMicroseconds(ZERO_DX);
						mot_post.writeMicroseconds(ZERO_B);
						digitalWrite(LED_V, LOW);
						digitalWrite(LED_G, LOW);
						digitalWrite(LED_R, LOW);

						delay(200);
						digitalWrite(LED_V, HIGH);
						delay(200);
						stato = ROOM;
					}
				}

				delay(300);
			}
			else
			{
				// Se la linea non torna, correggiamo il rientro in base all'ultimo verso del verde visto.
				if (prev_green_dx == true && prev_green_sx == false)
				{
					mot_sx.writeMicroseconds(ZERO_SX - 200);
					mot_dx.writeMicroseconds(ZERO_DX - 200);
					mot_post.writeMicroseconds(ZERO_B - 100);

					delay(1500);
				}

				else
				{
					mot_sx.writeMicroseconds(ZERO_SX + 200);
					mot_dx.writeMicroseconds(ZERO_DX + 200);
					mot_post.writeMicroseconds(ZERO_B - 100);

					delay(1500);
				}
			}

		end_int_line:
			stato_mem = 0;
		}

		digitalWrite(LED_V, LOW);
		digitalWrite(LED_G, LOW);
		digitalWrite(LED_R, LOW);

		mem = 0;
		if (stato == START)
		{
			segui_riga();
		}

		break;

	case INCROCIO:
		// Ogni verde sposta il robot fuori dalla linea e poi lo riallinea sulla traccia successiva.
		if (IR_board.checkGreenSx())
		{
			prev_green_sx = true;
			prev_green_dx = false;
			digitalWrite(LED_R, HIGH);

			mot_sx.writeMicroseconds(ZERO_SX - 200);
			mot_dx.writeMicroseconds(ZERO_DX - 200);
			mot_post.writeMicroseconds(ZERO_B);
			delay(600);

			do
			{
				mot_sx.writeMicroseconds(ZERO_SX - 200);
				mot_dx.writeMicroseconds(ZERO_DX - 200);
				mot_post.writeMicroseconds(ZERO_B);

				if (stato == ATTESA)
				{
					mot_sx.writeMicroseconds(ZERO_SX);
					mot_dx.writeMicroseconds(ZERO_DX);
					mot_post.writeMicroseconds(ZERO_B);
					goto fine_gira;
				}

				IR_board.line();
			} while (!IR_board.checkLinea());

			mot_sx.writeMicroseconds(ZERO_SX + 200);
			mot_dx.writeMicroseconds(ZERO_DX - 200);
			mot_post.writeMicroseconds(ZERO_B - 200);
			delay(600);
			while (IR_board.checkGreenSx())
			{
				IR_board.line();
				mot_sx.writeMicroseconds(ZERO_SX + 200);
				mot_dx.writeMicroseconds(ZERO_DX - 200);
				mot_post.writeMicroseconds(ZERO_B - 200);
			}
			stato = START;
			digitalWrite(LED_R, LOW);
		}

		if (IR_board.checkGreenDx())
		{
			prev_green_sx = false;
			prev_green_dx = true;
			digitalWrite(LED_G, HIGH);

			mot_sx.writeMicroseconds(ZERO_SX + 200);
			mot_dx.writeMicroseconds(ZERO_DX + 200);
			mot_post.writeMicroseconds(ZERO_B);
			delay(600);

			do
			{
				mot_sx.writeMicroseconds(ZERO_SX + 200);
				mot_dx.writeMicroseconds(ZERO_DX + 200);
				mot_post.writeMicroseconds(ZERO_B);
				if (stato == ATTESA)
				{
					mot_sx.writeMicroseconds(ZERO_SX);
					mot_dx.writeMicroseconds(ZERO_DX);
					mot_post.writeMicroseconds(ZERO_B);
					goto fine_gira;
				}

				IR_board.line();
			} while (!IR_board.checkLinea());

			mot_sx.writeMicroseconds(ZERO_SX + 200);
			mot_dx.writeMicroseconds(ZERO_DX - 200);
			mot_post.writeMicroseconds(ZERO_B - 200);
			delay(600);
			while (IR_board.checkGreenDx())
			{
				IR_board.line();
				mot_sx.writeMicroseconds(ZERO_SX + 200);
				mot_dx.writeMicroseconds(ZERO_DX - 200);
				mot_post.writeMicroseconds(ZERO_B - 200);
			}
			stato = START;
			digitalWrite(LED_G, LOW);
		}

	fine_gira:
		t_green = millis();

		break;

	case INVERSIONE:
		// Il doppio verde indica inversione: rotazione lunga, poi ricerca della linea di uscita.
		digitalWrite(LED_G, HIGH);
		digitalWrite(LED_R, HIGH);

		mot_sx.writeMicroseconds(ZERO_SX + 200);
		mot_dx.writeMicroseconds(ZERO_DX + 200);
		mot_post.writeMicroseconds(ZERO_B);
		prev_inv = millis();
		while ((millis() - prev_inv) < 3200)
		{
			if (stato == ATTESA)
			{
				mot_sx.writeMicroseconds(ZERO_SX);
				mot_dx.writeMicroseconds(ZERO_DX);
				mot_post.writeMicroseconds(ZERO_B);
				goto fine_inv;
			}
		}

		do
		{
			IR_board.line();

			if (stato == ATTESA)
			{
				mot_sx.writeMicroseconds(ZERO_SX);
				mot_dx.writeMicroseconds(ZERO_DX);
				mot_post.writeMicroseconds(ZERO_B);
				goto fine_inv;
			}
		} while (!IR_board.checkLinea());

		while (IR_board.checkGreenDx() || IR_board.checkGreenSx())
		{
			IR_board.line();
			mot_sx.writeMicroseconds(ZERO_SX + 200);
			mot_dx.writeMicroseconds(ZERO_DX - 200);
			mot_post.writeMicroseconds(ZERO_B - 100);
			if (stato == ATTESA)
			{
				mot_sx.writeMicroseconds(ZERO_SX);
				mot_dx.writeMicroseconds(ZERO_DX);
				mot_post.writeMicroseconds(ZERO_B);
				goto fine_inv;
			}
		}

		stato = START;
		digitalWrite(LED_G, LOW);
		digitalWrite(LED_R, LOW);

	fine_inv:
		break;

	case OBSTACLE:
		unsigned long timer_obst;
		// Ostacolo rilevato: si arretra, si aggira il blocco e si prova a recuperare la linea.
		delay(200);
		mot_sx.writeMicroseconds(ZERO_SX - 100);
		mot_dx.writeMicroseconds(ZERO_DX + 100);
		mot_post.writeMicroseconds(ZERO_B + 100);

		do
		{
			read_tof_front();
			if (stato == ATTESA)
			{
				mot_sx.writeMicroseconds(ZERO_SX);
				mot_dx.writeMicroseconds(ZERO_DX);
				mot_post.writeMicroseconds(ZERO_B);
				goto fine_obst;
			}

		} while (dist_read[4] < 85);

		mot_sx.writeMicroseconds(ZERO_SX);
		mot_dx.writeMicroseconds(ZERO_DX);
		mot_post.writeMicroseconds(ZERO_B);
		delay(200);

		do
		{

			mot_sx.writeMicroseconds(ZERO_SX - 300);
			mot_dx.writeMicroseconds(ZERO_DX - 300);
			mot_post.writeMicroseconds(ZERO_B + 100);

			if (stato == ATTESA)
			{
				mot_sx.writeMicroseconds(ZERO_SX);
				mot_dx.writeMicroseconds(ZERO_DX);
				mot_post.writeMicroseconds(ZERO_B);
				goto fine_obst;
			}

			read_tof_sensors();
		} while (dist_read[0] > 70);

		mot_sx.writeMicroseconds(ZERO_SX);
		mot_dx.writeMicroseconds(ZERO_DX);
		mot_post.writeMicroseconds(ZERO_B);
		delay(200);
		mot_sx.writeMicroseconds(ZERO_SX + 400);
		mot_dx.writeMicroseconds(ZERO_DX - 400);
		mot_post.writeMicroseconds(ZERO_B - 400);

		timer_obst = millis();

		do
		{
			read_tof_sensors();

			if (dist_read[0] < 50)
				dist_read[0] = 50;
			if (dist_read[0] > 80)
				dist_read[0] = 80;

			float st = map(dist_read[0], 50, 80, -25, 25);
			avanti(30, st);

			if (stato == ATTESA)
			{
				mot_sx.writeMicroseconds(ZERO_SX);
				mot_dx.writeMicroseconds(ZERO_DX);
				mot_post.writeMicroseconds(ZERO_B);
				goto fine_obst;
			}

		} while (millis() - timer_obst < 4000);

		do
		{
			read_tof_sensors();

			if (dist_read[0] < 50)
				dist_read[0] = 50;
			if (dist_read[0] > 80)
				dist_read[0] = 80;

			float st = map(dist_read[0], 50, 80, -25, 25);
			avanti(30, st);

			if (stato == ATTESA)
			{
				mot_sx.writeMicroseconds(ZERO_SX);
				mot_dx.writeMicroseconds(ZERO_DX);
				mot_post.writeMicroseconds(ZERO_B);
				goto fine_obst;
			}

			line_position = IR_board.line();

		} while (line_position == -1750 || line_position == 1750);

		mot_sx.writeMicroseconds(ZERO_SX);
		mot_dx.writeMicroseconds(ZERO_DX);
		mot_post.writeMicroseconds(ZERO_B);
		delay(100);
		avanti(-20, 20);
		delay(700);
		do
		{
			avanti(20, -10);
			line_position = IR_board.line();
		} while (line_position == 1750 || line_position == -1750);
		delay(150);
		avanti(20, -20);
		delay(1200);
		avanti(0, 0);
		delay(200);

		stato = START;

	fine_obst:
		break;
	}

	switch (stato)
	{
	case ROOM:
		// Nuovo flusso stanza unificato: raccolta e uscita in una sola routine.
		eseguiStanza();

		room_complet = 1;
		exit_green = 1;
		t_room_complet = millis();

		// Reset variabili legacy della vecchia mini macchina a stati ROOM.
		room_sect = 1;
		mem_findballs = 0;

		stato = START;

		break;
	}
}

void int_pulse()
{
	// Interrupt di emergenza: il robot si ferma e torna nello stato di attesa.
	mot_sx.writeMicroseconds(ZERO_SX);
	mot_dx.writeMicroseconds(ZERO_DX);
	mot_post.writeMicroseconds(ZERO_B);
	digitalWrite(LED_G, LOW);
	digitalWrite(LED_R, LOW);
	digitalWrite(LED_V, LOW);

	stato = ATTESA;
}