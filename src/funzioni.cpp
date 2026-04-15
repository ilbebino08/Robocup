#include <Arduino.h>
#include "robot.h"
#include "functions.h"

// effettuano una singola lettura con i sensori frontali
// restituiscono la distanza in cm (max: US_TOUT/58)
// Il blocco sotto contiene sia letture veloci sia filtri per eliminare valori sporchi.
float read_US_sx_fast()
{
	float dist;
	int t;
	digitalWrite(TRIG_SX, HIGH);
	delayMicroseconds(10);
	digitalWrite(TRIG_SX, LOW);
	t = pulseIn(ECHO_SX, HIGH, US_TOUT);
	delay(10);
	dist = (float)t / 58.0;
	if (dist == 0)
		dist = 500.0;
	delay(10);
	return (dist);
}

float read_US_dx_fast()
{
	float dist;
	int t;
	digitalWrite(TRIG_DX, HIGH);
	delayMicroseconds(10);
	digitalWrite(TRIG_DX, LOW);
	t = pulseIn(ECHO_DX, HIGH, US_TOUT);
	delay(10);
	dist = (float)t / 58.0;
	if (dist == 0)
		dist = 500.0;
	delay(10);
	return (dist);
}

float read_US_sx_obst()
{
	float dist;
	int t;
	digitalWrite(TRIG_SX, HIGH);
	delayMicroseconds(10);
	digitalWrite(TRIG_SX, LOW);
	t = pulseIn(ECHO_SX, HIGH, US_TOUT_OBST);
	delay(10);
	dist = (float)t / 58.0;
	if (dist == 0)
		dist = 500.0;
	return (dist);
}

float read_US_dx_obst()
{
	float dist;
	int t;
	digitalWrite(TRIG_DX, HIGH);
	delayMicroseconds(10);
	digitalWrite(TRIG_DX, LOW);
	t = pulseIn(ECHO_DX, HIGH, US_TOUT_OBST);
	delay(10);
	dist = (float)t / 58.0;
	if (dist == 0)
		dist = 500.0;
	return (dist);
}

float read_US_psx_fast()
{
	float dist;
	int t;
	digitalWrite(TRIG_PSX, HIGH);
	delayMicroseconds(10);
	digitalWrite(TRIG_PSX, LOW);
	t = pulseIn(ECHO_PSX, HIGH, US_TOUT);
	delay(10);
	dist = (float)t / 58.0;
	if (dist == 0)
		dist = 500.0;
	return (dist);
}

float read_US_asx_fast()
{
	float dist;
	int t;
	digitalWrite(TRIG_ASX, HIGH);
	delayMicroseconds(10);
	digitalWrite(TRIG_ASX, LOW);
	t = pulseIn(ECHO_ASX, HIGH, US_TOUT);
	delay(10);
	dist = (float)t / 58.0;
	if (dist == 0)
		dist = 500.0;
	return (dist);
}

float read_US_pdx_fast()
{
	float dist;
	int t;
	digitalWrite(TRIG_PDX, HIGH);
	delayMicroseconds(10);
	digitalWrite(TRIG_PDX, LOW);
	t = pulseIn(ECHO_PDX, HIGH, US_TOUT);
	delay(10);
	dist = (float)t / 58.0;
	if (dist == 0)
		dist = 500.0;
	return (dist);
}

float read_US_adx_fast()
{
	float dist;
	int t;
	digitalWrite(TRIG_ADX, HIGH);
	delayMicroseconds(10);
	digitalWrite(TRIG_ADX, LOW);
	t = pulseIn(ECHO_ADX, HIGH, US_TOUT);
	delay(10);
	dist = (float)t / 58.0;
	if (dist == 0)
		dist = 500.0;
	return (dist);
}

float read_US_front_fast()
{
	float dist;
	int t;
	digitalWrite(TRIG_FR, HIGH);
	delayMicroseconds(10);
	digitalWrite(TRIG_FR, LOW);
	t = pulseIn(ECHO_FR, HIGH, US_TOUT);
	delay(10);
	dist = (float)t / 58.0;
	if (dist == 0)
		dist = 500.0;
	delay(10);
	return (dist);
}

// azzera il valore max e min di un vettore di 5 elementi int
// (usato per il filtraggio delle letture US)
// I filtri eliminano il massimo e il minimo per ridurre l'effetto di letture fuori scala.
void min_max(int *x)
{
	int i, mm = 0, indM, indm;
	for (i = 0; i < 5; i++)
		if (x[i] >= mm)
		{
			indM = i;
			mm = x[i];
		}
	mm = 30000;
	for (i = 0; i < 5; i++)
		if (x[i] <= mm)
		{
			indm = i;
			mm = x[i];
		}
	x[indM] = 0;
	if (indm == indM)
		indm = (indM + 1) % 5; // correzione
	x[indm] = 0;
}

// azzera il valore max e min di un vettore di 5 elementi float
// (usato per il filtraggio delle letture angoli)
void min_max_3_float(float *x)
{
	int i, indM, indm;
	float mm = 0.0;
	for (i = 0; i < 3; i++)
		if (x[i] >= mm)
		{
			indM = i;
			mm = x[i];
		}
	mm = 30000.0;
	for (i = 0; i < 3; i++)
		if (x[i] <= mm)
		{
			indm = i;
			mm = x[i];
		}
	x[indM] = 0.0;
	if (indm == indM)
		indm = (indM + 1) % 3; // correzione
	x[indm] = 0.0;
}

// effettuano una media su 5 letture con i sensori US
// restituiscono la distanza in cm (500 in assenza di ostacolo)
// La lettura media e' piu' lenta, ma piu' stabile per seguire muri e ostacoli.
float read_US_sx()
{
	int val[5], i;
	unsigned int somma;
	float res;

	for (i = 0; i < 5; i++)
	{
		digitalWrite(TRIG_SX, HIGH);
		delayMicroseconds(10);
		digitalWrite(TRIG_SX, LOW);
		val[i] = pulseIn(ECHO_SX, HIGH, US_TOUT);
		delay(15);
	}
	min_max(val);
	somma = val[0] + val[1] + val[2] + val[3] + val[4];
	res = (float)somma / 3.0;
	res = res / 58.0;
	if (res == 0)
		res = 500.0;
	return (res);
}

float read_US_dx()
{
	int val[5], i;
	unsigned int somma;
	float res;

	for (i = 0; i < 5; i++)
	{
		digitalWrite(TRIG_DX, HIGH);
		delayMicroseconds(10);
		digitalWrite(TRIG_DX, LOW);
		val[i] = pulseIn(ECHO_DX, HIGH, US_TOUT);
		delay(15);
	}
	min_max(val);
	somma = val[0] + val[1] + val[2] + val[3] + val[4];
	res = (float)somma / 3.0;
	res = res / 58.0;
	if (res == 0)
		res = 500.0;
	return (res);
}

float read_US_asx()
{
	int val[5], i;
	unsigned int somma;
	float res;

	for (i = 0; i < 5; i++)
	{
		digitalWrite(TRIG_ASX, HIGH);
		delayMicroseconds(10);
		digitalWrite(TRIG_ASX, LOW);
		val[i] = pulseIn(ECHO_ASX, HIGH, US_TOUT);
		delay(4);
	}
	min_max(val);
	somma = val[0] + val[1] + val[2] + val[3] + val[4];
	res = (float)somma / 3.0;
	res = res / 58.0;
	if (res == 0)
		res = 500.0;
	return (res);
}

float read_US_adx()
{
	int val[5], i;
	unsigned int somma;
	float res;

	for (i = 0; i < 5; i++)
	{
		digitalWrite(TRIG_ADX, HIGH);
		delayMicroseconds(10);
		digitalWrite(TRIG_ADX, LOW);
		val[i] = pulseIn(ECHO_ADX, HIGH, US_TOUT);
		delay(4);
	}
	min_max(val);
	somma = val[0] + val[1] + val[2] + val[3] + val[4];
	res = (float)somma / 3.0;
	res = res / 58.0;
	if (res == 0)
		res = 500.0;
	return (res);
}

float read_US_psx()
{
	int val[5], i;
	unsigned int somma;
	float res;

	for (i = 0; i < 5; i++)
	{
		digitalWrite(TRIG_PSX, HIGH);
		delayMicroseconds(10);
		digitalWrite(TRIG_PSX, LOW);
		val[i] = pulseIn(ECHO_PSX, HIGH, US_TOUT);
		delay(4);
	}
	min_max(val);
	somma = val[0] + val[1] + val[2] + val[3] + val[4];
	res = (float)somma / 3.0;
	res = res / 58.0;
	if (res == 0)
		res = 500;
	return (res);
}

float read_US_pdx()
{
	int val[5], i;
	unsigned int somma;
	float res;

	for (i = 0; i < 5; i++)
	{
		digitalWrite(TRIG_PDX, HIGH);
		delayMicroseconds(10);
		digitalWrite(TRIG_PDX, LOW);
		val[i] = pulseIn(ECHO_PDX, HIGH, US_TOUT);
		delay(4);
	}
	min_max(val);
	somma = val[0] + val[1] + val[2] + val[3] + val[4];
	res = (float)somma / 3.0;
	res = res / 58.0;
	if (res == 0)
		res = 500;
	return (res);
}

float read_US_front()
{
	int val[5], i;
	unsigned int somma;
	float res;

	for (i = 0; i < 5; i++)
	{
		digitalWrite(TRIG_FR, HIGH);
		delayMicroseconds(10);
		digitalWrite(TRIG_FR, LOW);
		val[i] = pulseIn(ECHO_FR, HIGH, US_TOUT);
		delay(15);
	}
	min_max(val);
	somma = val[0] + val[1] + val[2] + val[3] + val[4];
	res = (float)somma / 3.0;
	res = res / 58.0;
	if (res == 0)
		res = 500.0;
	return (res);
}

// gestione assenza di linea
void no_line()
{
	// Se la linea sparisce, il robot continua ad avanzare per ritrovarla.
	avanza(VEL_3, 0);
}

void cerca_linea()
{
	// Strategia di recupero quando la linea non e' immediatamente visibile.
	fermati();
	avanza(VEL_2, 200);
	if (cross_code == 1)
	{
		fermati();
		vel_dx = VEL_5;
		SET_VDX;
		vel_sx = -VEL_2;
		SET_VSX;
		SET_VPOST;
		delay(1200);
		fermati();
	}
	if (cross_code == 2)
	{
		fermati();
		vel_sx = VEL_5;
		SET_VSX;
		vel_dx = -VEL_2;
		SET_VDX;
		SET_VPOST;
		delay(1200);
		fermati();
	}
}

// cambio direzione ad un incrocio
int incrocio()
{
	// Gestione sintetica di un incrocio: fermata, uscita e breve riallineamento sulla nuova tratta.
	int i;
	fermati();
	delay(200);
	if (cross_code == 1)
		cerca_linea();
	if (cross_code == 2)
		cerca_linea();
	if (cross_code == 3)
	{
		RUOTA90_OR;
		RUOTA90_OR;
	}
	fermati();
	for (i = 0; i < 4; i++)
	{
		follow_line(VEL_1 / 2);
	}
	fermati();
	return 0;
}

// sposta il braccio nella posizione indicata
void muovi_braccio(int pos)
{
	// Movimento diretto del servo del braccio fino alla posizione richiesta.
	int i, pos_0;
	pos_0 = arm.read();
	if (pos > pos_0)
		for (i = pos_0; i <= pos; i++)
		{
			arm.write(i);
			delayMicroseconds(500);
		}
	if (pos < pos_0)
		for (i = pos_0; i >= pos; i--)
		{
			arm.write(i);
			delayMicroseconds(500);
		}
}

// sposta lentamente il braccio nella posizione indicata
void muovi_braccio_slow(int pos)
{
	// Stessa logica del movimento rapido, ma con passo piu' piccolo per ridurre gli strappi.
	int i, pos_0;
	pos_0 = arm.read();
	if (pos > pos_0)
		for (i = pos_0; i <= pos; i++)
		{
			arm.write(i);
			delay(20);
		}
	if (pos < pos_0)
		for (i = pos_0; i >= pos; i--)
		{
			arm.write(i);
			delay(20);
		}
}
