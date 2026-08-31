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

---