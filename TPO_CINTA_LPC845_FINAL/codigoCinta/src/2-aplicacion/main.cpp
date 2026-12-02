#include "inicializarInfotronic.h"

int main(void) {
	InicializarInfotronic();
	g_out0 = Gpio::OFF;
	g_out1 = Gpio::OFF;
	g_out2 = Gpio::OFF;

	DigitalInputs bot1(Gpio::PORT0, 1, Gpio::PULLUP, Gpio::LOW);
	DigitalInputs bot0(Gpio::PORT0, 0, Gpio::PULLUP, Gpio::LOW);

	Gpio rele(Gpio::PORT0, 26, Gpio::PUSHPULL, Gpio::OUTPUT, Gpio::LOW);

	uint32_t color = 0;

	Servo servo1(0, 0, 9);
	Servo servo2(0, 0, 8);

	//g_out0.SetPin();
	//Sensor.White_calibration();
	//espera.TimerStart(1);

	Start = 0;
	Sensor.SetlED(10);
	servo2 = 180;
	servo1 = 180;
	while (1) {


		servo1 = 0;
		servo2 = 0;

		servo1 = 90;
		servo2 = 90;

		servo1 = 180;
		servo2 = 180;
//
//		color = Sensor.Obtener_color();
//		Start = 0;
//		switch (color) {
//		case SensorColor::BLUE:
//			g_out0 = Gpio::OFF;
//			g_out1 = Gpio::ON;
//			g_out2 = Gpio::OFF;
//			break;
//		case SensorColor::GREEN:
//			g_out0 = Gpio::ON;
//			g_out1 = Gpio::OFF;
//			g_out2 = Gpio::OFF;
//			break;
//		case SensorColor::RED:
//			g_out0 = Gpio::OFF;
//			g_out1 = Gpio::OFF;
//			g_out2 = Gpio::ON;
//			break;
//		case SensorColor::NADA:
//			g_out0 = Gpio::OFF;
//			g_out1 = Gpio::OFF;
//			g_out2 = Gpio::OFF;
//			break;
//		}
//
//		espera.TmrEvent();
	}
}
