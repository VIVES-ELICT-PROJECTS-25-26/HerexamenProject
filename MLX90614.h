#include "stm32f091xc.h"
#include "stdbool.h"
#include "stdint.h"

#if !defined(MLX90614_DEFINED)
	#define MLX90614_DEFINED

	// 7-bit SMBus-adres, fabrieksinstelling (datasheet Table 5: Slave address SA = 5A hex).
	#define MLX90614_ADDRESS				0x5A

	// RAM-adressen, rechtstreeks bruikbaar als command byte bij een RAM-leesactie
	// (RAM-opcode = "000x xxxx", zie datasheet Table 14 en sectie 4.1.4.3.6).
	#define MLX90614_RAM_TA					0x06		// Omgevingstemperatuur (ambient).
	#define MLX90614_RAM_TOBJ1			0x07		// Objecttemperatuur, sensor 1.
	#define MLX90614_RAM_TOBJ2			0x08		// Objecttemperatuur, sensor 2 (enkel dual-zone versies).

	// Initialiseert de MLX90614.
	// OPM: na power-on-reset staat de sensor standaard in SMBus-modus (PWM is in EEPROM
	// standaard uitgeschakeld, zie datasheet Table 7 NOTE 2: "power-up factory default is SMBus").
	// Er is dus geen EEPROM-herconfiguratie nodig.
	void MLX90614_Init(void);

	// Leest een ruwe 16-bit RAM-waarde en scheidt de foutvlag (bit 15) af.
	// 'error' mag NULL zijn indien de foutvlag niet gebruikt wordt.
	int32_t MLX90614_ReadTemperatureRaw(uint8_t ramAddress, bool* error);

	// Objecttemperatuur (Tobj1) in honderdsten van een graad Celsius (bv. 2344 = 23.44°C).
	int32_t MLX90614_ReadObjectTempCx100(bool* error);

	// Omgevingstemperatuur (Ta) in honderdsten van een graad Celsius.
	int32_t MLX90614_ReadAmbientTempCx100(bool* error);
#endif