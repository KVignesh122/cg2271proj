#include "MKL25Z4.h" 
#define ECHO		1
#define TRIGGER	2
#define LED 4
#define MASK(x) (1 << (x))
unsigned int counter = 0;
volatile int intFlag = 0;

static void delay(volatile uint32_t nof) {
  while(nof!=0) {
    __asm("NOP");
    nof--;
  }
}

void initUltrasound(void) {
	SIM->SCGC5 |= (SIM_SCGC5_PORTA_MASK);
	
	//LED CODE
	PORTA->PCR[LED] &= ~PORT_PCR_MUX_MASK;
	PORTA->PCR[LED] = PORT_PCR_MUX(1);
	
	PORTA->PCR[LED] &= ~PORT_PCR_MUX_MASK;
	PORTA->PCR[LED] = PORT_PCR_MUX(1);
	
	PTA->PDDR |= MASK(LED);
	//LED CODE END
	
	
	PORTA->PCR[TRIGGER] &= ~PORT_PCR_MUX_MASK;
	PORTA->PCR[TRIGGER] = PORT_PCR_MUX(1);
	
	PORTA->PCR[TRIGGER] &= ~PORT_PCR_MUX_MASK;
	PORTA->PCR[TRIGGER] = PORT_PCR_MUX(1);
	
	PTA->PDDR |= MASK(TRIGGER);
	PTA->PCOR |= MASK(TRIGGER);
	
	PORTA->PCR[ECHO] &= ~PORT_PCR_MUX_MASK;
	PORTA->PCR[ECHO] |= (
		PORT_PCR_MUX(1) | // GPIO
		PORT_PCR_IRQC(0x0a) //1001 Interrupt on rising edge
   );
	
	NVIC_SetPriority(PORTA_IRQn, 1);
  NVIC_ClearPendingIRQ(PORTA_IRQn);
  NVIC_EnableIRQ(PORTA_IRQn);
}

void PORTA_IRQHandler(void) {
	NVIC_ClearPendingIRQ(PORTA_IRQn);
	if ((PORTA->ISFR & MASK(ECHO)) && counter < 0x400) { //Ensure the wave received was only short amount of time of delay
		PTA->PSOR |= MASK(LED);
	} else {
		PTA->PCOR |= MASK(LED);
	}
	intFlag = 1;
	PORTA->ISFR = 0xffffffff;
}

void wait_sensor(void){
	while (counter < 0x7D00) { //Keep counting till wave is returned, but have a timing cut off
		counter++;
		if (intFlag == 1) {
			intFlag = 0;
			counter = 0;
			return;
		}
	}
	counter = 0;
}

int main(void) {
initUltrasound();
	while (1) {
		PTA->PSOR |= MASK(TRIGGER);
		delay(0x2000);
		PTA->PCOR |= MASK(TRIGGER);
		wait_sensor();
	}
}
