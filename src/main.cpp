#include <Arduino.h>
#include "functions.h"

// Wrapper minimale: tutta la logica vive nei moduli dedicati, qui restano solo setup e loop.
void setup()
{
	initRobotHardware();
}

void loop()
{
	runRobotLoop();
}