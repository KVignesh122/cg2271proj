#include "MKL25Z4.h" 
#include "Motor_Control.h"
#include "cmsis_os2.h"
#define ECHO		1
#define TRIGGER	2
#define MASK(x) (1 << (x))
//unsigned int counter = 0;
//volatile int intFlag = 0;
//static int end = 0;

void initUltrasound(void) {
	SIM->SCGC5 |= (SIM_SCGC5_PORTA_MASK);
	
	PORTA->PCR[TRIGGER] &= ~PORT_PCR_MUX_MASK;
	PORTA->PCR[TRIGGER] = PORT_PCR_MUX(1);
	
	PTA->PDDR |= MASK(TRIGGER);
	PTA->PCOR |= MASK(TRIGGER);
	
	PORTA->PCR[ECHO] &= ~PORT_PCR_MUX_MASK;
	PORTA->PCR[ECHO] |= (
		PORT_PCR_MUX(1) | // GPIO
		PORT_PCR_IRQC(0x09) | //1001 Interrupt on rising edge
		PORT_PCR_PE(1) |
		PORT_PCR_PS(0)
	);
	
	NVIC_SetPriority(PORTA_IRQn, 3);
  NVIC_ClearPendingIRQ(PORTA_IRQn);
  NVIC_DisableIRQ(PORTA_IRQn);
}

void USpulse() {
	PTA->PSOR |= MASK(TRIGGER);
	osDelay(1);
	PTA->PCOR |= MASK(TRIGGER);
}

//void PORTA_IRQHandler(void) {
//	NVIC_ClearPendingIRQ(PORTA_IRQn);
//	if ((PORTA->ISFR & MASK(ECHO)) && counter < 0x400) { //Ensure the wave received was only short amount of time of delay
//		stop();
//		leftTurn();
//		osDelay(800);
//		stop();
//		forward();
//		osDelay(2000);
//		stop();
//		rightTurn();
//		osDelay(800);
//		stop();
//		forward();
//		osDelay(2000);
//		stop();
//		rightTurn();
//		osDelay(800);
//		stop();
//		forward();
//		osDelay(2000);
//		stop();
//		rightTurn();
//		osDelay(800);
//		stop();
//		forward();
//		osDelay(2000);
//		stop();
//		rightTurn();
//		osDelay(800);
//		stop();
//		forward();
//		osDelay(2000);
//		stop();
//		leftTurn();
//		osDelay(800);
//		stop();
//		forward();
//		end = 1;
//	} else if ((PORTA->ISFR & MASK(ECHO)) && counter < 0x400 && end == 1) {
//		stop();
//	}
//	intFlag = 1;
//	PORTA->ISFR = 0xffffffff;
//}

//void wait_sensor(void){
//	while (counter < 0x7D00) { //Keep counting till wave is returned, but have a timing cut off
//		counter++;
//		if (intFlag == 1) {
//			intFlag = 0;
//			counter = 0;
//			return;
//		}
//	}
//	counter = 0;
//}

//void start_self_drive(void) {
//	while (1) {
//		forward();
//		PTA->PSOR |= MASK(TRIGGER);
//		osDelay(1);
//		PTA->PCOR |= MASK(TRIGGER);
//		wait_sensor();
//	}
//}
