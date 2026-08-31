#include "stm32f091xc.h"
#include "stdbool.h"
#include "stdint.h"
#include "mlx90614.h"
#include "i2c1.h"

void MLX90614_Init(void)
{
	// Niets te doen: I2C1-hardware wordt apart geinitialiseerd via InitI2C1().
	// SMBus is de fabrieksinstelling na power-on-reset (zie mlx90614.h / datasheet p1 "description)
	// , dus geen schrijfactie naar de MLX90614 nodig.
	//
	// OPM: na power-up heeft de sensor tot 250ms nodig vooraleer de RAM-data geldig is
	// (datasheet Table 5, Tvalid = 250ms na POR). De WaitForMs()-schermen in main.c
	// (logo + welkomstscherm) overbruggen dit ruimschoots vooraleer de eerste meting gebeurt.
}

int32_t MLX90614_ReadTemperatureRaw(uint8_t ramAddress, bool* error)
{
	uint16_t raw = I2C1ReadRegisterWord(MLX90614_ADDRESS, ramAddress);

	// Bit 15 = foutvlag (active high) voor de gelineariseerde temperaturen Ta/Tobj1/Tobj2
	// (datasheet sectie 4.1.4.3.6). Onderste 15 bits = de eigenlijke data.
	if(error != 0)
		*error = ((raw & 0x8000) == 0x8000);

	return (int32_t)(raw & 0x7FFF);
}

int32_t MLX90614_ReadObjectTempCx100(bool* error)
{
	int32_t raw = MLX90614_ReadTemperatureRaw(MLX90614_RAM_TOBJ1, error);

	// Datasheet sectie 4.1.8.2: 1 LSb = 0.02°C, waarde in Kelvin -> T[°C] = raw * 0.02 - 273.15.
	// Om floating point te vermijden (geen printf-float-configuratie nodig in Keil)
	// werken we in honderdsten van een graad: T[°C]*100 = raw*2 - 27315.
	return (raw * 2) - 27315;
}

int32_t MLX90614_ReadAmbientTempCx100(bool* error)
{
	int32_t raw = MLX90614_ReadTemperatureRaw(MLX90614_RAM_TA, error);
	return (raw * 2) - 27315;
}