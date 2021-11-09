/*----------------------------------------------------------------------------
 * CMSIS-RTOS 'main' function template
 *---------------------------------------------------------------------------*/
 
#include "RTE_Components.h"
#include CMSIS_device_header
#include "cmsis_os2.h"
#include "MKL25Z4.h"                    // Device header
#include "Motor_Control.h"
#include "LED_Control.h"
#include "myUART.h"
#include "myUltrasound.h"
#include "Audio_Control.h"
#define MASK(x) (1 << (x))

 
/*----------------------------------------------------------------------------
 * Application main thread
 *---------------------------------------------------------------------------*/
volatile unsigned int rx_data = 0x0U;
volatile unsigned int counter = 0;
volatile unsigned int noObstacle = 1;
 
osThreadId_t motorThreadID;
osThreadId_t brainThreadID;
osThreadId_t LEDThreadID;
osThreadId_t musicThreadID;
osThreadId_t SelfDriveID;;

osEventFlagsId_t instructionFlag;
osEventFlagsId_t LEDControlFlag;
osEventFlagsId_t MusicControlFlag;
osEventFlagsId_t SelfDriveControlFlag;
 
 const osThreadAttr_t highPriority = {
	.priority = osPriorityHigh
};

const osThreadAttr_t aboveNormalPriority = {
	.priority = osPriorityAboveNormal
};

const osThreadAttr_t realTime = {
	.priority = osPriorityRealtime
};


static void delay(volatile uint32_t nof) {
  while(nof!=0) {
    __asm("NOP");
    nof--;
  }
}

void UART2_IRQHandler(void) {
	NVIC_ClearPendingIRQ(UART2_IRQn);
	if (UART2->S1 & UART_S1_RDRF_MASK) {
		rx_data = (UART2->D);
		osEventFlagsSet(instructionFlag, 0x01U);
	}
	if (UART2->S1 & (UART_S1_OR_MASK | UART_S1_NF_MASK | UART_S1_FE_MASK | UART_S1_PF_MASK)) {
		uint8_t temp = UART2->D;
	}
}

void PORTA_IRQHandler(void) {
	NVIC_ClearPendingIRQ(PORTA_IRQn);
	if ((PORTA->ISFR & MASK(ECHO)) && counter < 0x400 && counter > 0) { //Ensure the wave received was only short amount of time of delay
		noObstacle = 0;
		NVIC_DisableIRQ(PORTA_IRQn);
	}
	counter = 0x7D00;
	PORTA->ISFR = 0xffffffff;
}

void avoidObstacle() {
	rx_data = 0x1E;
	osEventFlagsSet(instructionFlag, 0x01U);
	osDelay(1000);
	
	// leftTurn 100 deg
	rx_data = 0x14;
	osEventFlagsSet(instructionFlag, 0x01U);
	osDelay(810);
	
	rx_data = 0x1E;
	osEventFlagsSet(instructionFlag, 0x01U);
	osDelay(1000);
	
	// loop around
	rx_data = 0x1A;
	osEventFlagsSet(instructionFlag, 0x01U);
	osDelay(5600);
	rx_data = 0x1E;
	osEventFlagsSet(instructionFlag, 0x01U);
	osDelay(1000);
	
	// leftTurn 90 deg
	rx_data = 0x14;
	osEventFlagsSet(instructionFlag, 0x01U);
	osDelay(650);
	
	rx_data = 0x1E;
	osEventFlagsSet(instructionFlag, 0x01U);
	osDelay(1000);
}

void self_drive (void *argument) {
	osEventFlagsWait(SelfDriveControlFlag, 0x2U, osFlagsWaitAll, osWaitForever);
	
	osEventFlagsSet(MusicControlFlag, 0x2U);
	osEventFlagsClear(MusicControlFlag, 0x1U);
	osEventFlagsClear(MusicControlFlag, 0x4U);
	osEventFlagsSet(LEDControlFlag, 0x4U);
	osEventFlagsClear(LEDControlFlag, 0x2U);
	
	avoidObstacle();
	osEventFlagsClear(SelfDriveControlFlag, 0x2U); 
	
//	while (1) {
//		if (noObstacle) {
//			counter = 0;
//			forward();
//			PTA->PSOR |= MASK(TRIGGER);
//			osDelay(1);
//			PTA->PCOR |= MASK(TRIGGER);
//			while (counter < 0x7D00) {
//				counter++;
//			}
		//} else {
			//avoidObstacle();
			//noObstacle = 1;
		//}
	//}
}


void brain (void *argument) {
	for (;;) {
		osEventFlagsWait(instructionFlag, 0x01U, osFlagsWaitAll, osWaitForever);
		/** Read rx_data and set other thread flags */
		
		// Movement command
		if (rx_data & 0b00010000) {
			osThreadFlagsSet(motorThreadID, 0x1FU);
			osEventFlagsSet(MusicControlFlag, 0x2U);
			
			 //Stop movement command
			if (rx_data == 0b00011110){
				osEventFlagsSet(LEDControlFlag, 0x2U);
				osEventFlagsClear(LEDControlFlag, 0x4U);
			} 
			
			// Movement in any direction
			else {
				osEventFlagsSet(LEDControlFlag, 0x4U);
				osEventFlagsClear(LEDControlFlag, 0x2U);
			}
		}
		
		//Self-Driving
		else if (rx_data == 0b00000010) {
			NVIC_EnableIRQ(PORTA_IRQn);
			osEventFlagsSet(SelfDriveControlFlag, 0x2U); 
		}
		
		// Connected
		else if (rx_data == 0b00000001) {
			osEventFlagsSet(LEDControlFlag, 0x1U);
			osEventFlagsSet(MusicControlFlag, 0x1U);
		}
		
		// Finished
		else if (rx_data == 0b100) {
			osEventFlagsClear(MusicControlFlag, 0x2U);
			stop();
			osEventFlagsSet(MusicControlFlag, 0x4U);
		}
	}
}


void music(void *argument) {
	while (1) {
		unsigned int instructions = osEventFlagsWait(MusicControlFlag, 0x7U, osFlagsWaitAny | osFlagsNoClear, osWaitForever);
		if (instructions == 0b001) {
			playStart();
			osDelay(500);
			osEventFlagsClear(MusicControlFlag, 0x1U);
			osEventFlagsSet(MusicControlFlag, 0x2U);
		}
		else if (instructions == 0b010) {
				static int thisNote = 0;
				playIt(thisNote);
				thisNote += 2;
				thisNote %= 196;
			}
		else if (instructions == 0b100) {
			playCelebrate();
			osEventFlagsClear(MusicControlFlag, 0x4U);
		}
	}
}

void LED(void *argument) {
	for (;;) {
		unsigned int instructions = osEventFlagsWait(LEDControlFlag, 0x7U, osFlagsWaitAny | osFlagsNoClear, osWaitForever);
		
		// Connected
		if (instructions == 0b001) {
			led_start();
			osDelay(500);
			osEventFlagsClear(LEDControlFlag, 0x1U);
			osEventFlagsSet(LEDControlFlag, 0x2U);
		}
		
		// stationary
		else if  (instructions == 0b010) {
			led_stationary();
		}
		
		// moving
		else if (instructions == 0b100) {
			led_moving();
		}
	}
}

void motors(void *argument) {
	while(1) {
          /*
           Perform necessary if-else checks to compare rx_data with expected values.
           Take appropriate action if any expected value is received
           */
			osThreadFlagsWait(0x1FU, osFlagsWaitAny, osWaitForever);
			if (rx_data == 0x10) { //forward 0b00010000
				forward();
			} 
			
			else if (rx_data == 0x12) { //backward 0b00010010
				reverse();
			} 
			
			else if (rx_data == 0x14) { //left 90d 0b00010100
				leftTurn();
			} 
			
			else if (rx_data == 0x16) { //left 90d 0b00010110
				rightTurn();
			} 
			
			else if (rx_data == 0x18) { //left 90d 0b00011000
				fLeft();
			} 
			
			else if (rx_data == 0x1A) { //left 90d 0b00011001
				fRight();
			} 
			
			else if (rx_data == 0x1E) { //stop 0b00011110
				stop();
			}
	}
}

int main (void) {
	// System Initialization
	SystemCoreClockUpdate();
	
	// Initialize CMSIS-RTOS
	osKernelInitialize();
	
	// Initialize thread and event Flags
	instructionFlag = osEventFlagsNew(NULL);
	LEDControlFlag = osEventFlagsNew(NULL);
	MusicControlFlag = osEventFlagsNew(NULL);
	SelfDriveControlFlag = osEventFlagsNew(NULL);

	// Initialize registers
	initPWM();
	initUART2(BAUD_RATE);
	initLED();
	initBuzzer();
	initUltrasound();

	// Create new threads
	LEDThreadID = osThreadNew(LED, NULL, NULL);
  brainThreadID = osThreadNew(brain, NULL, &realTime);
	motorThreadID = osThreadNew(motors, NULL, &aboveNormalPriority);
	musicThreadID = osThreadNew(music, NULL,NULL);
	SelfDriveID = osThreadNew(self_drive, NULL, &highPriority);

	// Start thread execution
	osKernelStart();                     
	for (;;) {}
}
