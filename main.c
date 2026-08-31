// Basiscode voor het starten van eender welk project op een Nucleo-F091RC met Nucleo Extension Shield V2.
// OPM:
// - via 'Project -> Manage -> Select software packs' kies je bij Keil::STM32F0xx_DFP voor versie 2.0.0.
// - via 'Options for Target -> C/C++' zet je de compiler op C11, optimizations op default en warnings op AC5-like.
// Versie: 20230206
// Includes.
#include "stm32f091xc.h"
#include "stdio.h"
#include "stdbool.h"
#include "leds.h"
#include "buttons.h"
#include "usart2.h"
#include "ad.h"
#include "i2c1.h"
#include "oled.h"
#include "vivesLogo.h"
#include "mlx90614.h"

// Functie prototypes.
void SystemClock_Config(void);
void InitIo(void);
void WaitForMs(uint32_t timespan);

// Modi die met de drukknoppen geselecteerd kunnen worden.
#define MODUS_1_OBJECTTEMPERATUUR	1
#define MODUS_2_AMBIENTTEMPERATUUR	2
#define MODUS_3_MINMAX				3
#define MODUS_4_VERSCHIL			4

// Variabelen aanmaken. 
// OPM: het keyword 'static', zorgt ervoor dat de variabele enkel binnen dit bestand gebruikt kan worden.
static uint8_t count = 0, data = 0;
static volatile uint32_t ticks = 0;
static char text[101];
static uint8_t huidigeModus = MODUS_1_OBJECTTEMPERATUUR;
static uint8_t vorigeModus = 0; // 0 komt met geen enkele MODUS_x overeen, dus de allereerste lus wist ook het scherm.
// Bijgehouden minimum en maximum van de objecttemperatuur (in honderdsten van een graad).
// Sentinelwaarden ver buiten het meetbereik van de sensor (-7000...+38200), zodat de
// eerste geldige meting deze meteen overschrijft.
static int32_t minObjTempX100 = 999999;
static int32_t maxObjTempX100 = -999999;

// Entry point.
int main(void)
{
// Initialisaties.
SystemClock_Config();
InitIo();
InitButtons();
InitLeds();
InitUsart2(9600);
InitAd();
InitI2C1();
OLED_Init();
MLX90614_Init();

// Laten weten dat we opgestart zijn, via de USART2 (USB).
StringToUsart2("Reboot\r\n");
// Scherm wissen.
OLED_FillScreen(0);

// Logo tonen.
OLED_ImageToScreen((uint8_t(*)[OLED_WIDTH])vivesLogoInverted);
WaitForMs(2000);

// Scherm wissen.
OLED_FillScreen(0);

// Welkom...
OLED_StringToPage("VIVES - Kortrijk", 1, false);
OLED_StringToPage("Elektronica - ICT", 3, false);
WaitForMs(2000);

// Scherm wissen.
OLED_FillScreen(0);

// Oneindige lus starten.
while (1)
{
// Drukknoppen pollen om van modus te wisselen.
// Bij elke lus wordt gecontroleerd of een knop is ingedrukt; zo ja, dan wordt de
// bijhorende modus geselecteerd. Is geen enkele knop ingedrukt, dan blijft de
// huidige modus behouden (geen reset naar modus 1).
if(SW1Active())
{
	huidigeModus = MODUS_1_OBJECTTEMPERATUUR;
}
else if(SW2Active())
{
	huidigeModus = MODUS_2_AMBIENTTEMPERATUUR;
}
else if(SW3Active())
{
	huidigeModus = MODUS_3_MINMAX;
}
else if(SW4Active())
{
	huidigeModus = MODUS_4_VERSCHIL;
}

// Bij een effectieve moduswissel het volledige scherm wissen, zodat er geen
// restanten van de vorige modus (op pagina's die de nieuwe modus niet gebruikt) blijven staan.
if(huidigeModus != vorigeModus)
{
	OLED_FillScreen(0);
	vorigeModus = huidigeModus;
}

// Juiste modus uitvoeren.
// Kleine pauze om de I2C-bus even rust te geven tussen de laatste OLED-schrijfactie
// en de volgende MLX90614-leesactie (zie ook datasheet MLX90614 sectie 4.1.4.3.13).
WaitForMs(5);
switch(huidigeModus)
{
	case MODUS_1_OBJECTTEMPERATUUR:
	{
		// --- Modus 1: objecttemperatuur weergeven (SMBus, geen PWM) ---
		bool sensorFout = false;
		int32_t tempX100 = MLX90614_ReadObjectTempCx100(&sensorFout);
		// Absolute waarde nemen en opsplitsen in gehele graden en honderdsten,
		// zodat de temperatuur zonder floating point (sprintf %d) weergegeven kan worden.
		bool negatief = (tempX100 < 0);
		int32_t absTemp = negatief ? -tempX100 : tempX100;
		int32_t heleGraden = absTemp / 100;
		int32_t honderdsten = absTemp % 100;
		OLED_StringToPage("Modus 1: Object", 1, true);
		if(sensorFout)
		{
			OLED_StringToPage("Sensorfout!", 4, true);
		}
		else
		{
			sprintf(text, "Temp: %s%d.%02d C", negatief ? "-" : "", (int)heleGraden, (int)honderdsten);
			OLED_StringToPage(text, 4, true);
		}
		break;
	}
	case MODUS_2_AMBIENTTEMPERATUUR:
	{
		// --- Modus 2: omgevingstemperatuur (ambient) weergeven (SMBus, geen PWM) ---
		bool sensorFout = false;
		int32_t tempX100 = MLX90614_ReadAmbientTempCx100(&sensorFout);
		// Zelfde omzetting als in Modus 1: opsplitsen in gehele graden en honderdsten.
		bool negatief = (tempX100 < 0);
		int32_t absTemp = negatief ? -tempX100 : tempX100;
		int32_t heleGraden = absTemp / 100;
		int32_t honderdsten = absTemp % 100;
		OLED_StringToPage("Modus 2: Ambient", 1, true);
		if(sensorFout)
		{
			OLED_StringToPage("Sensorfout!", 4, true);
		}
		else
		{
			sprintf(text, "Temp: %s%d.%02d C", negatief ? "-" : "", (int)heleGraden, (int)honderdsten);
			OLED_StringToPage(text, 4, true);
		}
		break;
	}
	case MODUS_3_MINMAX:
	{
		// --- Modus 3: minimum en maximum van de objecttemperatuur ---
		bool sensorFout = false;
		int32_t tempX100 = MLX90614_ReadObjectTempCx100(&sensorFout);
		
		// Enkel bijwerken bij een geldige meting.
		if(!sensorFout)
		{
			if(tempX100 < minObjTempX100)
				minObjTempX100 = tempX100;
			if(tempX100 > maxObjTempX100)
				maxObjTempX100 = tempX100;
		}
		
		OLED_StringToPage("Modus 3: Min/Max", 1, true);
		if(sensorFout)
		{
			OLED_StringToPage("Sensorfout!", 4, true);
		}
		else
		{
			// Min-waarde opsplitsen in gehele graden en honderdsten voor weergave.
			bool negMin = (minObjTempX100 < 0);
			int32_t absMin = negMin ? -minObjTempX100 : minObjTempX100;
			sprintf(text, "Min: %s%d.%02d C", negMin ? "-" : "", (int)(absMin / 100), (int)(absMin % 100));
			OLED_StringToPage(text, 3, true);
			
			// Idem voor de max-waarde.
			bool negMax = (maxObjTempX100 < 0);
			int32_t absMax = negMax ? -maxObjTempX100 : maxObjTempX100;
			sprintf(text, "Max: %s%d.%02d C", negMax ? "-" : "", (int)(absMax / 100), (int)(absMax % 100));
			OLED_StringToPage(text, 5, true);
		}
		break;
	}
	case MODUS_4_VERSCHIL:
	{
		// --- Modus 4: verschil tussen object- en omgevingstemperatuur ---
		bool objectFout = false, ambientFout = false;
		int32_t objectX100 = MLX90614_ReadObjectTempCx100(&objectFout);
		int32_t ambientX100 = MLX90614_ReadAmbientTempCx100(&ambientFout);
		
		OLED_StringToPage("Modus 4: Verschil", 1, true);
		if(objectFout || ambientFout)
		{
			OLED_StringToPage("Sensorfout!", 4, true);
		}
		else
		{
			// Verschil = objecttemperatuur - omgevingstemperatuur.
			// Positief betekent dat het object warmer is dan de omgeving, negatief kouder.
			int32_t verschilX100 = objectX100 - ambientX100;
			bool negatief = (verschilX100 < 0);
			int32_t absVerschil = negatief ? -verschilX100 : verschilX100;
			sprintf(text, "Verschil: %s%d.%02d C", negatief ? "-" : "", (int)(absVerschil / 100), (int)(absVerschil % 100));
			OLED_StringToPage(text, 4, true);
		}
		break;
	}
	default:
	{
		// Kan normaal niet voorkomen (huidigeModus is altijd één van de MODUS_x waarden), maar
		// wordt voorzien voor het geval de compiler een waarschuwing geeft over een ontbrekend
		// default-geval.
		break;
	}
}

WaitForMs(500);
}
// Terugkeren zonder fouten... (unreachable).
return 0;
}

// Functie om extra IO's te initialiseren.
void InitIo(void)
{

}

// Handler die iedere 1ms afloopt. Ingesteld met SystemCoreClockUpdate() en SysTick_Config().
void SysTick_Handler(void)
{
	ticks++;
}

// Wachtfunctie via de SysTick.
void WaitForMs(uint32_t timespan)
{
	uint32_t startTime = ticks;
	while(ticks < startTime + timespan);
}

// Klokken instellen. Deze functie niet wijzigen, tenzij je goed weet wat je doet.
void SystemClock_Config(void)
{
	RCC->CR |= RCC_CR_HSITRIM_4; // HSITRIM op 16 zetten, dit is standaard (ook na reset).
	RCC->CR  |= RCC_CR_HSION; // Internal high speed oscillator enable (8MHz)
	while((RCC->CR & RCC_CR_HSIRDY) == 0); // Wacht tot HSI zeker ingeschakeld is
	RCC->CFGR &= ~RCC_CFGR_SW; // System clock op HSI zetten (SWS is status geupdatet door hardware)
	while((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSI); // Wachten to effectief HSI in actie is getreden
	RCC->CR &= ~RCC_CR_PLLON; // Eerst PLL uitschakelen
	while((RCC->CR & RCC_CR_PLLRDY) != 0); // Wacht tot PLL zeker uitgeschakeld is
	RCC->CFGR |= RCC_CFGR_PLLSRC_HSI_PREDIV; // 01: HSI/PREDIV selected as PLL input clock
	RCC->CFGR2 |= RCC_CFGR2_PREDIV_DIV2; // prediv = /2 => 4MHz
	RCC->CFGR |= RCC_CFGR_PLLMUL12; // PLL multiplied by 12 => 48MHz
	FLASH->ACR |= FLASH_ACR_LATENCY; //  meer dan 24 MHz, dus latency op 1 (p 67)
	RCC->CR |= RCC_CR_PLLON; // PLL inschakelen
	while((RCC->CR & RCC_CR_PLLRDY) == 0); // Wacht tot PLL zeker ingeschakeld is
	RCC->CFGR |= RCC_CFGR_SW_PLL; // PLLCLK selecteren als SYSCLK (48MHz)
	while((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL); // Wait until the PLL is switched on
	RCC->CFGR |= RCC_CFGR_HPRE_DIV1; // SYSCLK niet meer delen, dus HCLK = 48MHz
	RCC->CFGR |= RCC_CFGR_PPRE_DIV1; // HCLK niet meer delen, dus PCLK = 48MHz
	SystemCoreClockUpdate(); // Nieuwe waarde van de core frequentie opslaan in SystemCoreClock variabele
	SysTick_Config(48000); // Interrupt genereren. Zie core_cm0.h, om na ieder 1ms een interrupt 
	// te hebben op SysTick_Handler()
}