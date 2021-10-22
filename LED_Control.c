#include "MKL25Z4.h"
#define GREEN_LED_1 11 // PortC Pin 7
#define GREEN_LED_2 10 // PortC Pin 0
#define GREEN_LED_3 6  // PortC Pin 3
#define GREEN_LED_4 5  // PortC Pin 4
#define GREEN_LED_5 4  // PortC Pin 5
#define GREEN_LED_6 3  // PortC Pin 6
#define GREEN_LED_7 0  // PortC Pin 10
#define GREEN_LED_8 7  // PortC Pin 11
#define RED_LED 1      // portC Pin 1
#define MASK(x) (1 << (x))


static void delay(volatile uint32_t nof) {
  while(nof!=0) {
    __asm("NOP");
    nof--;
  }
}

void initLED() {
	// Enable Clock to PORTB and PORTD
	SIM->SCGC5 |= (SIM_SCGC5_PORTC_MASK);
	
	// Configure MUX settings to make all 3 pins GPIO
	PORTC->PCR[GREEN_LED_1] &= ~PORT_PCR_MUX_MASK;
	PORTC->PCR[GREEN_LED_1] |= PORT_PCR_MUX(1);
	
	PORTC->PCR[GREEN_LED_2] &= ~PORT_PCR_MUX_MASK;
	PORTC->PCR[GREEN_LED_2] |= PORT_PCR_MUX(1);
	
	PORTC->PCR[GREEN_LED_3] &= ~PORT_PCR_MUX_MASK;
	PORTC->PCR[GREEN_LED_3] |= PORT_PCR_MUX(1);
	
	PORTC->PCR[GREEN_LED_4] &= ~PORT_PCR_MUX_MASK;
	PORTC->PCR[GREEN_LED_4] |= PORT_PCR_MUX(1);
	
	PORTC->PCR[GREEN_LED_5] &= ~PORT_PCR_MUX_MASK;
	PORTC->PCR[GREEN_LED_5] |= PORT_PCR_MUX(1);
	
	PORTC->PCR[GREEN_LED_6] &= ~PORT_PCR_MUX_MASK;
	PORTC->PCR[GREEN_LED_6] |= PORT_PCR_MUX(1);
	
	PORTC->PCR[GREEN_LED_7] &= ~PORT_PCR_MUX_MASK;
	PORTC->PCR[GREEN_LED_7] |= PORT_PCR_MUX(1);
	
	PORTC->PCR[GREEN_LED_8] &= ~PORT_PCR_MUX_MASK;
	PORTC->PCR[GREEN_LED_8] |= PORT_PCR_MUX(1);
	
	PORTC->PCR[RED_LED] &= ~PORT_PCR_MUX_MASK;
	PORTC->PCR[RED_LED] |= PORT_PCR_MUX(1);
	
	// Set Data Direction Registers for PortC
	PTC->PDDR |= MASK(GREEN_LED_1);
	PTC->PDDR |= MASK(GREEN_LED_2);
	PTC->PDDR |= MASK(GREEN_LED_3);
	PTC->PDDR |= MASK(GREEN_LED_4);
	PTC->PDDR |= MASK(GREEN_LED_5);
	PTC->PDDR |= MASK(GREEN_LED_6);
	PTC->PDDR |= MASK(GREEN_LED_7);
	PTC->PDDR |= MASK(GREEN_LED_8);
	PTC->PDDR |= MASK(RED_LED);	
}


void led_red_stopped() {
	PTC->PSOR |= MASK(RED_LED);
	delay(0x80000);  //to change to osDelay
	PTC->PCOR |= MASK(RED_LED);
	delay(0x80000);  //to change to osDelay
}

void led_red_moving() {
	PTC->PSOR |= MASK(RED_LED);
	delay(0x80000);  //to change to osDelay
	PTC->PCOR |= MASK(RED_LED);
	delay(0x80000);  //to change to osDelay
}

void led_green_moving(){
	PTC->PSOR |= MASK(GREEN_LED_1);
	delay(0x80000);
	PTC->PSOR |= MASK(GREEN_LED_2);
	delay(0x80000);
	PTC->PSOR |= MASK(GREEN_LED_3);
	delay(0x80000);
	PTC->PSOR |= MASK(GREEN_LED_4);
	delay(0x80000);
	PTC->PSOR |= MASK(GREEN_LED_5);
	delay(0x80000);
	PTC->PSOR |= MASK(GREEN_LED_6);
	delay(0x80000);
	PTC->PSOR |= MASK(GREEN_LED_7);
	delay(0x80000);
	PTC->PSOR |= MASK(GREEN_LED_8);
	delay(0x80000);
}

void led_green_stationary(){
	PTC->PSOR |= MASK(GREEN_LED_1);
	PTC->PSOR |= MASK(GREEN_LED_2);
	PTC->PSOR |= MASK(GREEN_LED_3);
	PTC->PSOR |= MASK(GREEN_LED_4);
	PTC->PSOR |= MASK(GREEN_LED_5);
	PTC->PSOR |= MASK(GREEN_LED_6);
	PTC->PSOR |= MASK(GREEN_LED_7);
	PTC->PSOR |= MASK(GREEN_LED_8);
}


void led_green_off(){
	PTC->PCOR |= MASK(GREEN_LED_1);
	PTC->PCOR |= MASK(GREEN_LED_2);
	PTC->PCOR |= MASK(GREEN_LED_3);
	PTC->PCOR |= MASK(GREEN_LED_4);
	PTC->PCOR |= MASK(GREEN_LED_5);
	PTC->PCOR |= MASK(GREEN_LED_6);
	PTC->PCOR |= MASK(GREEN_LED_7);
	PTC->PCOR |= MASK(GREEN_LED_8);
}

int main(void)
{
	initLED();
	SystemCoreClockUpdate();
	while(1)
	{
		led_green_moving();
		led_green_off();
		//led_green_stationary();
		led_red_moving();
	}
}


