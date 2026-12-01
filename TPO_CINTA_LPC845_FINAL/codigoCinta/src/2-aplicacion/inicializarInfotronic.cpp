/*******************************************************************************************************************************//**
 *
 * @file		inicializar.cpp
 * @brief		Descripcion del modulo
 * @date		5 jul. 2022
 * @author		Ing. Marcelo Trujillo
 *
 **********************************************************************************************************************************/

/***********************************************************************************************************************************
 *** INCLUDES
 **********************************************************************************************************************************/

#include "inicializarInfotronic.h"
#include "aplicacion.h"

/***********************************************************************************************************************************
 *** TABLAS PRIVADAS AL MODULO
 **********************************************************************************************************************************/

/**********************************************************************************
 *** OBJETOS GLOBALES PUBLICOS
 **********************************************************************************/

//!<	ENTRADAS DIGITALES
Gpio g_in0(Gpio::PORT0, 4, Gpio::PUSHPULL, Gpio::INPUT, Gpio::LOW);
Gpio g_in1(Gpio::PORT0, 3, Gpio::PUSHPULL, Gpio::INPUT, Gpio::HIGH);

//!< GPIO SALIDAS DE PROPOSITO GENERAL
Gpio g_out0(Gpio::PORT1, 0, Gpio::PUSHPULL, Gpio::OUTPUT, Gpio::LOW); //verde
Gpio g_out1(Gpio::PORT1, 1, Gpio::PUSHPULL, Gpio::OUTPUT, Gpio::LOW); //azul
Gpio g_out2(Gpio::PORT1, 2, Gpio::PUSHPULL, Gpio::OUTPUT, Gpio::LOW); //rojo

// terminal MCUXpresso
Uart uart0(0, 				// PortTx
		25, 				// Pin Tx
		0,					// PortRx
		24, 				// Pin Rx
		0,					// uart seleccionada
		9600,				// baudios
		Uart::ocho_bits,	// bits de datos
		Uart::NoParidad,	// tipo de paridad
		64,					// tamaño de buffer de Rx
		64);				// tamaño de buffer de Tx


//sensor de color
Timer espera(Timer::DEC,Wait);

volatile uint8_t Start;
volatile uint8_t Parada;
volatile uint8_t Paso;
volatile uint8_t control;
void Wait(void)
{
	Start=1;
	espera.TimerStart(1);
}


uint8_t  pines[2]={ //SDA (DR), CLOCK (CT)
		6,15
};
uint8_t puertos[2]{
	Gpio::PORT0,Gpio::PORT0
};

SensorColor Sensor(pines,puertos);

void InicializarInfotronic(void) {
	Inic_OSC(); //con servo usaba este
	//Inicializar_PLL();

	SysTick_InstalarCallBack(Sheduller);
	SysTick_Inicializar(1);
}

