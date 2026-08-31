# Herexamen Business Project: IR Temperatuursensor met OLED

**Auteur:** Senna Masselus  
**Klas:** 2ELa  
**Academiejaar:** 2025-2026  
**Opleiding:** Bachelor Elektronica-ICT (Hogeschool VIVES)

---

## 1. Projectbeschrijving
Dit project omvat een embedded systeem opgebouwd rond een STM32F091RC microcontroller. Het systeem leest contactloos temperaturen in via een Melexis MLX90614 infraroodsensor en geeft de waarden weer op een I2C OLED-scherm. 

Via het Nucleo Extension Shield kunnen vier verschillende modi worden geselecteerd:
* **Modus 1 (SW1):** Weergave van de objecttemperatuur.
* **Modus 2 (SW2):** Weergave van de omgevingstemperatuur (ambient) van de sensor.
* **Modus 3 (SW3):** Weergave van de geregistreerde minimum- en maximum objecttemperatuur.
* **Modus 4 (SW4):** Weergave van het temperatuurverschil (Object - Ambient).

---

## 2. Aansluitschema
Hieronder vind je het visuele aansluitschema van de hardware-opstelling. Zowel het OLED-scherm als de MLX90614 sensor communiceren via de I2C1-bus.

- GEEL: SCL
- ORANJE: SDA
- ROOD: VCC (3V3)
- BLAUW: GND

![Aansluitschema](images_README/Aansluitschema.png) 

---

## 3. Pinmappingtabel
Onderstaande tabel geeft het overzicht van de gebruikte pinnen op de STM32F091RC en hun bijhorende alternate functions of GPIO configuratie.

| Component / Pin | Nucleo Pin | Alternate Function / Config | Omschrijving |
| :--- | :--- | :--- | :--- |
| **MLX90614 & OLED** | `PB8` | AF1 (I2C1_SCL) | I2C Clock lijn (SCL) |
| **MLX90614 & OLED** | `PB9` | AF1 (I2C1_SDA) | I2C Data lijn (SDA) |
| **Drukknop SW1** | `PA1` | GPIO Input | Selecteert Modus 1 (Objecttemperatuur) |
| **Drukknop SW2** | `PA4` | GPIO Input | Selecteert Modus 2 (Omgevingstemperatuur) |
| **Drukknop SW3** | `PB0` | GPIO Input | Selecteert Modus 3 (Min/Max) |
| **Drukknop SW4** | `PC1` | GPIO Input | Selecteert Modus 4 (Verschilmeting) |
| **Voeding** | `3V3` | Power | Voeding voor de MLX90614 en het OLED-scherm |
| **GND** | `GND` | Ground | Gemeenschappelijke massa |

*(Opmerking: Voor de drukknoppen wordt gebruik gemaakt van de hardwarematige pull-up weerstanden (10kΩ) op het Nucleo Extension Shield V2).*

---

## 4. Blokschema
Hieronder vind je het visuele blokschema wat de verhouding tussen de sensor, scherm en microcontroller aantoont.

![Blokschema](images_README/Blokschema.png)

---

## 5. Flowchart
Hieronder vind je het visuele flowchart wat de logische stappen van de code aantoont.

![Flowchart](images_README/Flowchart.png)

---

## 6. Code Uitgelegd
### 6.1. MLX90614.c
```c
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
```
Zoals in code zelf staat er uitgelegd dat de fabrieksinstelling SMBus is, dit vind je terug in de datasheet pagina 1 "description onderaan.
In tabel 5 pagina 8 is ook te zien dat de sensor 250ms nodig heeft vooraleer de RAM-data geldig is na POR, Het opstartscherm (logo+welkom) is meer dan genoeg om dit te overbruggen.

In de datasheet sectie 4.1.8.2 pagina 30: staat een berekening voor een uitkomst in graden Celsius die geschikt is voor zowel To als Ta. We gebruiken integer math omdat dit sneller is voor de controller. Omdat de chip geen ingebouwde hardware heeft voor kommagetallen (floats), bespaart deze methode rekenkracht en geheugen.

De berekening is hetzelfde voor zowel To als Ta, de reden waarom dit verschilt is als volgt:
Dit komt doordat je een ander RAM-adres uitleest via de I2C-bus. (volgens datasheet sectie 4.1.3.4 Tabel pagina 16);
- Adres 0x06: bevat de data voor de omgevingstemperatuur(Ta),
- Adres 0x07: bevat de data voor de objecttemperatuur (Tobj1).

Dit word defined in MLX90614.h
```c
#define MLX90614_RAM_TA				0x06		// Omgevingstemperatuur (ambient).
#define MLX90614_RAM_TOBJ1			0x07		// Objecttemperatuur, sensor 1.
#define MLX90614_RAM_TOBJ2			0x08		// Objecttemperatuur, sensor 2 (enkel dual-zone versies).
```
---

