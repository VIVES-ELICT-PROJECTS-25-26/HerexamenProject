#include "stm32f091xc.h"
#include "i2c1.h"

void InitI2C1(void)
{
	// Tijdens het communiceren naar 5V-apparaten kan het zijn dat de gewenste snelheid niet bereikt kan worden met de
	// interne pull-ups... Voorzie dus best externe pull-ups (naar 5V) op PB8 en PB9. Of voorzie een level shifter.
	
	// Pinnen van de I?C1 instellen als alternate function.	
	// PB8 => SCL-pin (5V tolerant)
	GPIOB->MODER = (GPIOB->MODER & ~GPIO_MODER_MODER8) | GPIO_MODER_MODER8_1;			// Alternate function op PB8.
	GPIOB->AFR[1] |= 0x00000001;																									// Alternate function AF1 (zie datasheet STM32F091RC, p44).
	//GPIOB->PUPDR |= GPIO_PUPDR_PUPDR8_0;																					// Pull-up van pin inschakelen (naar 3V3).
	GPIOB->OTYPER |= GPIO_OTYPER_OT_8;																						// Open-drain output (optioneel).

	// PB9 => SDA-pin (5V tolerant)
	GPIOB->MODER = (GPIOB->MODER & ~GPIO_MODER_MODER9) | GPIO_MODER_MODER9_1;			// Alternate function.
	GPIOB->AFR[1] |= 0x00000010;
	//GPIOB->PUPDR |= GPIO_PUPDR_PUPDR9_0;																					// Pull-up van pin inschakelen (naar 3V3).
	GPIOB->OTYPER |= GPIO_OTYPER_OT_9;																						// Open-drain output (optioneel).
	
	// HSI als input voor I2C1-module = 8MHz (default)
	RCC->CFGR3 &= ~RCC_CFGR3_I2C1SW;
	
	// I?C1-module van een klok voorzien
	RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;
	
	// 7-bit adres voor het communiceren met een slave (geen 10-bit) (optioneel).
	I2C1->CR2 &= ~I2C_CR2_ADD10;
	
	// Auto end mode uitzetten. Automatisch stop niet verzenden na versturen laatste byte, TC vlag pollen in de plaats, daarna stop genereren. (optioneel)
	I2C1->CR2 &= ~I2C_CR2_AUTOEND;
	
	// Timing correct instellen (via AN4235 en Excel bestand van ST).
	// 100kHz vertrekkende vanuit 8MHz (HSI)
	I2C1->TIMINGR = 0x00201D2B;
	
	// I?C1-module enable
	I2C1->CR1 |= I2C_CR1_PE;	
}

// Schrijf ??n byte naar een bepaald I?C-apparaat.
void I2C1WriteRegisterByte(uint8_t deviceAddress, uint8_t registerToWrite, uint8_t dataToWrite)
{
	// Schrijfactie.
	I2C1->CR2 &= ~I2C_CR2_RD_WRN;
	
	// Slave address waarmee gecommuniceerd moet worden invullen.
	I2C1->CR2 &= 0xFFFFFF00;													// Slave address resetten.
	I2C1->CR2 |= (deviceAddress << 1);								// Adres klaarzetten.
	
	// Aantal te versturen bytes, waarna een stop gegenereerd moet worden (TC vlag wordt gezet).
	I2C1->CR2 &= ~I2C_CR2_NBYTES;											// NBYTES wissen.
	I2C1->CR2 |= (2 << 16);														// 2 bytes te versturen, dus 2 in NBYTES plaatsen.			
	
	// Wachten tot vorige communicatie is afgelopen.
	while((I2C1->ISR & I2C_ISR_BUSY) == I2C_ISR_BUSY);

	// Start conditie.
	I2C1->CR2 |= I2C_CR2_START;
	
	// Bytes versturen.
	while((I2C1->ISR & I2C_ISR_TXE) != I2C_ISR_TXE);	// Is verzendbuffer leeg?	
	I2C1->TXDR = registerToWrite;
	while((I2C1->ISR & I2C_ISR_TXE) != I2C_ISR_TXE);	// Is verzendbuffer leeg?	
	I2C1->TXDR = dataToWrite;
	
	// Stop conditie.	
	while((I2C1->ISR & I2C_ISR_TC) != I2C_ISR_TC);		// Wacht op transmission complete.	
	I2C1->CR2 |= I2C_CR2_STOP;
}

// Schrijf array naar een bepaald I?C-apparaat op een bepaald register.
void I2C1WriteRegisterArray(uint8_t deviceAddress, uint8_t registerToWrite, uint8_t* data, uint8_t length)
{
	uint8_t index = 0;
	
	// Schrijfactie.
	I2C1->CR2 &= ~I2C_CR2_RD_WRN;
	
	// Slave address waarmee gecommuniceerd moet worden invullen.
	I2C1->CR2 &= 0xFFFFFF00;														// Slave address resetten.
	I2C1->CR2 |= (deviceAddress << 1);									// Adres klaarzetten.
	
	// Aantal te versturen bytes, waarna een stop gegenereerd moet worden (TC vlag wordt gezet).
	I2C1->CR2 &= ~I2C_CR2_NBYTES;												// NBYTES wissen.
	
	// LET OP: hier ??n byte bijtellen!
	I2C1->CR2 |= ((length + 1) << 16);									// x bytes te versturen, dus x in NBYTES plaatsen.	
	
	// Wachten tot vorige communicatie is afgelopen.
	while((I2C1->ISR & I2C_ISR_BUSY) == I2C_ISR_BUSY);

	// Start conditie.
	I2C1->CR2 |= I2C_CR2_START;
	
	// Byte met register versturen.
	while((I2C1->ISR & I2C_ISR_TXE) != I2C_ISR_TXE);		// Is verzendbuffer leeg?	
	I2C1->TXDR = registerToWrite;											
	
	// Bytes versturen.
	for(index = 0; index < length; index++)
	{
		while((I2C1->ISR & I2C_ISR_TXE) != I2C_ISR_TXE);	// Is verzendbuffer leeg?	
		I2C1->TXDR = data[index];													// Data versturen.
	}
	
	// Stop conditie.	
	while((I2C1->ISR & I2C_ISR_TC) != I2C_ISR_TC);			// Wacht op transmission complete.	
	I2C1->CR2 |= I2C_CR2_STOP;
}

// Schrijf array naar een bepaald I?C-apparaat.
void I2C1WriteArray(uint8_t deviceAddress, uint8_t* data, uint8_t length)
{
	uint8_t index = 0;
	
	// Schrijfactie.
	I2C1->CR2 &= ~I2C_CR2_RD_WRN;
	
	// Slave address waarmee gecommuniceerd moet worden invullen.
	I2C1->CR2 &= 0xFFFFFF00;														// Slave address resetten.
	I2C1->CR2 |= (deviceAddress << 1);									// Adres klaarzetten.
	
	// Aantal te versturen bytes, waarna een stop gegenereerd moet worden (TC vlag wordt gezet).
	I2C1->CR2 &= ~I2C_CR2_NBYTES;												// NBYTES wissen.
	
	// Aantal te verzenden bytes.
	I2C1->CR2 |= (length << 16);												// x bytes te versturen, dus x in NBYTES plaatsen.	
	
	// Wachten tot vorige communicatie is afgelopen.
	while((I2C1->ISR & I2C_ISR_BUSY) == I2C_ISR_BUSY);

	// Start conditie.
	I2C1->CR2 |= I2C_CR2_START;								
	
	// Bytes versturen.
	for(index = 0; index < length; index++)
	{
		while((I2C1->ISR & I2C_ISR_TXE) != I2C_ISR_TXE);	// Is verzendbuffer leeg?	
		I2C1->TXDR = data[index];													// Data versturen.
	}
	
	// Stop conditie.	
	while((I2C1->ISR & I2C_ISR_TC) != I2C_ISR_TC);			// Wacht op transmission complete.	
	I2C1->CR2 |= I2C_CR2_STOP;
}

// Lees ??n byte van een bepaald I?C-apparaat.
uint8_t I2C1ReadRegisterByte(uint8_t deviceAddress, uint8_t registerToRead)
{
	// Tijdelijke variabele voor het opslaan van I?C-data.
	uint8_t temp = 0;
	
	// Leesactie starten via een schrijfactie: registeradres klaarzetten om later uit te lezen.
	I2C1->CR2 &= ~I2C_CR2_RD_WRN;
	
	// Slave address waarmee gecommuniceerd moet worden invullen.
	I2C1->CR2 &= 0xFFFFFF00;													// Slave address resetten.
	I2C1->CR2 |= (deviceAddress << 1);								// Adres klaarzetten.
	
	// Aantal te versturen bytes, waarna een RESTART gegenereerd moet worden (TC vlag wordt gezet).
	I2C1->CR2 &= ~I2C_CR2_NBYTES;											// NBYTES wissen.
	I2C1->CR2 |= (1 << 16);														// 1 byte te versturen, dus 1 in NBYTES plaatsen.

	// Wachten tot vorige communicatie is afgelopen.
	while((I2C1->ISR & I2C_ISR_BUSY) == I2C_ISR_BUSY);	

	// Start conditie.
	I2C1->CR2 |= I2C_CR2_START;
	
	// Byte versturen.		
	while((I2C1->ISR & I2C_ISR_TXE) != I2C_ISR_TXE);	// Is verzendbuffer leeg?	
	I2C1->TXDR = registerToRead;
	
	// Wacht op transmission complete. Daarna restart doen.	
	while((I2C1->ISR & I2C_ISR_TC) != I2C_ISR_TC);
	
	// Leesactie van resultaat.
	I2C1->CR2 |= I2C_CR2_RD_WRN;
	
	// Slave address waarmee gecommuniceerd moet worden invullen.
	I2C1->CR2 &= 0xFFFFFF00;													// Slave address resetten.
	I2C1->CR2 |= (deviceAddress << 1);								// Adres van de module meegeven, de module antwoordt dan terug met de gevraagde gegevens.
																								
	// Aantal te ontvangen bytes, waarna een stop gegenereerd moet worden (TC vlag wordt gezet).
	I2C1->CR2 &= ~I2C_CR2_NBYTES;											// NBYTES wissen.
	I2C1->CR2 |= (1 << 16);														// 1 byte te ontvangen, dus 1 in NBYTES plaatsen.
	
	// RESTART conditie.
	I2C1->CR2 |= I2C_CR2_START;
	
	// Ontvangen data uitlezen.
	while(!(I2C1->ISR & I2C_ISR_RXNE));								// Wachten tot RX buffer not empty is.
	temp = (uint8_t)I2C1->RXDR;												// Ontvangen byte opslaan en vlaggen wissen.
	
	// Stop conditie.	
	while((I2C1->ISR & I2C_ISR_TC) != I2C_ISR_TC);		// Wacht op transmission complete.	
	I2C1->CR2 |= I2C_CR2_STOP;
	
	return temp;
}

// Lees een 16-bit woord van een bepaald I?C-apparaat volgens het SMBus "Read Word"-protocol.
// Nodig voor bv. de MLX90614: die stuurt bij een leesactie steeds LSB, MSB en een PEC-byte terug
// (zie MLX90614 datasheet ?4.1.4.3.7, Figuur 6 - "SMBus read word"). Volgens het SMBus-protocol
// moet de master de laatste ontvangen byte (de PEC) NACK'en i.p.v. ACK'en, vandaar dat deze functie
// niet zomaar I2C1ReadRegisterByte() kan hergebruiken (die ontvangt maar ??n byte).
uint16_t I2C1ReadRegisterWord(uint8_t deviceAddress, uint8_t registerToRead)
{
	uint8_t lsb = 0, msb = 0, pec = 0;
	
	// Leesactie starten via een schrijfactie: registeradres (command) klaarzetten om later uit te lezen.
	I2C1->CR2 &= ~I2C_CR2_RD_WRN;
	
	// Slave address waarmee gecommuniceerd moet worden invullen.
	I2C1->CR2 &= 0xFFFFFF00;													// Slave address resetten.
	I2C1->CR2 |= (deviceAddress << 1);								// Adres klaarzetten.
	
	// Aantal te versturen bytes (het command-byte), waarna een RESTART gegenereerd moet worden.
	I2C1->CR2 &= ~I2C_CR2_NBYTES;											// NBYTES wissen.
	I2C1->CR2 |= (1 << 16);														// 1 byte te versturen, dus 1 in NBYTES plaatsen.

	// Wachten tot vorige communicatie is afgelopen.
	while((I2C1->ISR & I2C_ISR_BUSY) == I2C_ISR_BUSY);	

	// Start conditie.
	I2C1->CR2 |= I2C_CR2_START;
	
	// Command-byte versturen.		
	while((I2C1->ISR & I2C_ISR_TXE) != I2C_ISR_TXE);	// Is verzendbuffer leeg?	
	I2C1->TXDR = registerToRead;
	
	// Wacht op transmission complete. Daarna restart doen.	
	while((I2C1->ISR & I2C_ISR_TC) != I2C_ISR_TC);
	
	// Leesactie van resultaat: 3 bytes ontvangen (LSB, MSB, PEC).
	I2C1->CR2 |= I2C_CR2_RD_WRN;
	
	// Slave address waarmee gecommuniceerd moet worden invullen.
	I2C1->CR2 &= 0xFFFFFF00;													// Slave address resetten.
	I2C1->CR2 |= (deviceAddress << 1);								// Adres van de module meegeven.
																								
	// Aantal te ontvangen bytes, waarna een stop gegenereerd moet worden (TC vlag wordt gezet).
	I2C1->CR2 &= ~I2C_CR2_NBYTES;											// NBYTES wissen.
	I2C1->CR2 |= (3 << 16);														// 3 bytes te ontvangen (LSB, MSB, PEC).
	
	// Verzeker dat de eerste ontvangen bytes normaal ge-ACKt worden.
	I2C1->CR2 &= ~I2C_CR2_NACK;
	
	// RESTART conditie.
	I2C1->CR2 |= I2C_CR2_START;
	
	// LSB uitlezen (wordt automatisch ge-ACKt).
	while(!(I2C1->ISR & I2C_ISR_RXNE));
	lsb = (uint8_t)I2C1->RXDR;
	
	// MSB uitlezen (wordt automatisch ge-ACKt).
	while(!(I2C1->ISR & I2C_ISR_RXNE));
	msb = (uint8_t)I2C1->RXDR;
	
	// De PEC-byte moet door de master geNACKt worden (SMBus-vereiste, zie datasheet ?4.1.4.3.1).
	// Dit moet gebeuren v??r de 9de kloktik van deze laatste byte, dus meteen na het lezen van MSB.
	I2C1->CR2 |= I2C_CR2_NACK;
	
	// PEC uitlezen (wordt geNACKt, zoals hierboven ingesteld).
	while(!(I2C1->ISR & I2C_ISR_RXNE));
	pec = (uint8_t)I2C1->RXDR;
	
	// Stop conditie.	
	while((I2C1->ISR & I2C_ISR_TC) != I2C_ISR_TC);		// Wacht op transmission complete.	
	I2C1->CR2 |= I2C_CR2_STOP;
	
	// OPM: de PEC (CRC-8, polynoom X8+X2+X1+1) wordt hier enkel correct uitgelezen (protocolconform),
	// maar nog niet geverifieerd. Voor dit project is dat niet vereist, maar het zou een mogelijke
	// uitbreiding zijn (zie datasheet ?4.1.4.3.1) om communicatiefouten te detecteren.
	(void)pec;
	
	return (uint16_t)((msb << 8) | lsb);
}