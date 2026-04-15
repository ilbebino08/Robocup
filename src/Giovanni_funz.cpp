#include <Arduino.h>
#include "robot.h"
#include "functions.h"

// FUNZIONI SENSORI LASER - ASSEGNAZIONE NUOVI INDIRIZZI I2C
// Questo file contiene i sensori TOF e le routine della pinza/braccio condivise dal resto del progetto.

void setID()
{
	// I TOF condividono gli stessi indirizzi di default: li portiamo online uno alla volta.
	// all reset
	digitalWrite(SHT_LOX1, LOW);
	digitalWrite(SHT_LOX2, LOW);
	digitalWrite(SHT_LOX3, LOW);
	digitalWrite(SHT_LOX4, LOW);
	digitalWrite(SHT_LOX5, LOW);

	delay(10);
	// all unreset
	digitalWrite(SHT_LOX1, HIGH);
	digitalWrite(SHT_LOX2, HIGH);
	digitalWrite(SHT_LOX3, HIGH);
	digitalWrite(SHT_LOX4, HIGH);
	digitalWrite(SHT_LOX5, HIGH);
	delay(10);

	// activating LOX1 and resetting LOX2
	digitalWrite(SHT_LOX1, HIGH);
	digitalWrite(SHT_LOX2, LOW);
	digitalWrite(SHT_LOX3, LOW);
	digitalWrite(SHT_LOX4, LOW);
	digitalWrite(SHT_LOX5, LOW);

	// initing LOX1
	if (!lox1.begin(LOX1_ADDRESS))
	{
		Serial.println(F("Failed to boot VL53L0X n. 1"));
		digitalWrite(LED_G, HIGH);
		while (1)
			;
	}
	delay(10);

	// activating LOX2
	digitalWrite(SHT_LOX2, HIGH);
	delay(10);

	// initing LOX2
	if (!lox2.begin(LOX2_ADDRESS))
	{
		Serial.println(F("Failed to boot VL53L0X n. 2"));
		digitalWrite(LED_G, HIGH);
		while (1)
			;
	}

	// activating LOX3
	digitalWrite(SHT_LOX3, HIGH);
	delay(10);

	if (!lox3.begin(LOX3_ADDRESS))
	{
		Serial.println(F("Failed to boot VL53L0X n. 3"));
		digitalWrite(LED_G, HIGH);
		while (1)
			;
	}
	delay(10);

	// activating LOX4
	digitalWrite(SHT_LOX4, HIGH);
	delay(10);

	// initing LOX4
	if (!lox4.begin(LOX4_ADDRESS))
	{
		Serial.println(F("Failed to boot VL53L0X n. 4"));
		digitalWrite(LED_G, HIGH);
		while (1)
			;
	}

	// activating LOX5
	digitalWrite(SHT_LOX5, HIGH);
	delay(10);

	// initing LOX5 - sensore frontale
	if (!lox5.begin(LOX5_ADDRESS))
	{
		Serial.println(F("Failed to boot VL53L0X n. 5"));
		digitalWrite(LED_G, HIGH);
		while (1)
			;
	}
	lox5.configSensor(Adafruit_VL53L0X::VL53L0X_SENSE_HIGH_SPEED); // alta velocità 20 ms
}

// ========== LETTURA SENSORI TOF ==========
// Letture raggruppate per riempire l'array dist_read con i valori correnti.

void read_tof_sensors()
{
	lox1.rangingTest(&measure1, false);
	lox2.rangingTest(&measure2, false);
	lox3.rangingTest(&measure3, false);
	lox4.rangingTest(&measure4, false);

	dist_read[0] = measure1.RangeMilliMeter; // tof destra front
	dist_read[1] = measure2.RangeMilliMeter; // tof destra retro
	dist_read[2] = measure3.RangeMilliMeter; // tof sinistra front
	dist_read[3] = measure4.RangeMilliMeter; // tof sinistra retro
}

void read_tof_sensors_sx()
{
	lox3.rangingTest(&measure3, false);
	lox4.rangingTest(&measure4, false);

	dist_read[2] = measure3.RangeMilliMeter; // tof f_sx
	dist_read[3] = measure4.RangeMilliMeter; // tof r_sx
}

void read_tof_sx_front()
{
	lox3.rangingTest(&measure3, false);
	dist_read[2] = measure3.RangeMilliMeter; // tof frontale sx
}

void read_tof_front()
{
	lox5.rangingTest(&measure5, false);
	dist_read[4] = measure5.RangeMilliMeter; // sensore frontale
}

// ========== CONTROLLO SERVOMOTORI PALLINA ==========
// Le funzioni sotto comandano la presa: apri/chiudi pinza e alza/abbassa braccio.

void gripper_open()
{
	// Apertura pinza (s1: 0 -> 70)
	for (int i = 0; i <= 70; i++)
	{
		s1.write(i);
		delay(10);
	}
}

void gripper_close()
{
	// Chiusura pinza (s1: 70 -> 5)
	for (int i = 70; i >= 5; i--)
	{
		s1.write(i);
		delay(10);
	}
}

void arm_down()
{
	// Abbassamento braccio (s2: 175 -> 35)
	for (int i = 175; i >= 35; i--)
	{
		s2.write(i);
		delay(10);
	}
}

void arm_up()
{
	// Alzamento braccio (s2: 35 -> 175)
	for (int i = 35; i <= 175; i++)
	{
		s2.write(i);
		delay(10);
	}
}

void grab_ball()
{
	// Sequenza completa di presa pallina:
	// 1. Apri pinza
	// 2. Abbassa braccio
	// 3. Chiudi pinza
	// 4. Alza braccio

	gripper_open();
	if (stanzaStopRichiesto())
	{
		return;
	}
	arm_down();
	if (stanzaStopRichiesto())
	{
		return;
	}
	gripper_close();
	if (stanzaStopRichiesto())
	{
		return;
	}
	arm_up();
}

void release_ball()
{
	// Sequenza completa di rilascio pallina:
	// 1. Abbassa braccio
	// 2. Apri pinza
	// 3. Alza braccio
	// 4. Chiudi pinza (posizione di riposo)

	arm_down();
	if (stanzaStopRichiesto())
	{
		return;
	}
	gripper_open();
	if (stanzaStopRichiesto())
	{
		return;
	}
	arm_up();
	if (stanzaStopRichiesto())
	{
		return;
	}
	gripper_close();
}
