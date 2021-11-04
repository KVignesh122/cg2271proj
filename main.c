/*----------------------------------------------------------------------------
 * CMSIS-RTOS 'main' function template
 *---------------------------------------------------------------------------*/
 
#include "RTE_Components.h"
#include  CMSIS_device_header
#include "cmsis_os2.h"
#include "MKL25Z4.h"                    // Device header
#include "Motor_Control.h"
#include "LED_Control.h"
#include "myUART.h"
#include "myUltrasound.h"
#include "Audio_Control.h"
#define MASK(val, places) ((val) << (places))

 
/*----------------------------------------------------------------------------
 * Application main thread
 *---------------------------------------------------------------------------*/
 uint8_t rx_data;
 
osThreadId_t motorThreadID;
osThreadId_t brainThreadID;
osThreadId_t LEDThreadID;
osThreadId_t musicThreadID;

osEventFlagsId_t instructionFlag;
osEventFlagsId_t LEDControlFlag;
osEventFlagsId_t MusicControlFlag;
 
 const osThreadAttr_t highPriority = {
	.priority = osPriorityHigh
};

const osThreadAttr_t aboveNormalPriority = {
	.priority = osPriorityAboveNormal
};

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

void brain (void *argument) {
	for (;;) {
		osEventFlagsWait(instructionFlag, 0x01U, osFlagsWaitAll, osWaitForever);
		
		/** Read rx_data and set other thread flags */
		
		// Movement command
		if (rx_data & 0b00010000) {
			osThreadFlagsSet(motorThreadID, 0x1FU);
			osEventFlagsSet(MusicControlFlag, 0x2U);
			
			// Stop movement command
			if (rx_data & 0b01111000){
				osEventFlagsSet(LEDControlFlag, 0x2U);
				osEventFlagsClear(LEDControlFlag, 0x4U);
			}
			
			// Movement in any direction
			else {
				osEventFlagsSet(LEDControlFlag, 0x4U);
				osEventFlagsClear(LEDControlFlag, 0x2U);
			}
		}
		
		// Connected
		else if (rx_data & 0b00000001) {
			osEventFlagsSet(LEDControlFlag, 0x1U);
			osEventFlagsSet(MusicControlFlag, 0x1U);
		}
		
		// Finished
		else if (rx_data & 0b00000100) {
			osEventFlagsClear(MusicControlFlag, 0x3U);
			osEventFlagsSet(MusicControlFlag, 0x4U);
		}
	}
}

void music(void *argument) {
	while(1) {
		unsigned int instructions = osEventFlagsWait(MusicControlFlag, 0x7U, osFlagsWaitAny | osFlagsNoClear, osWaitForever);
		if (instructions == 0b001) {
			playStart();
			osDelay(500);
			osEventFlagsClear(MusicControlFlag, 0x1U);
			osEventFlagsSet(MusicControlFlag, 0x2U);
		}
		else if (instructions == 0b010) {
			playMain();
		}
		else if (instructions == 0b100) {
			playCelebrate();	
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
		
		// Stationary
		else if  (instructions == 0b010) {
			led_stationary();
		}
		
		// Moving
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
			osThreadFlagsWait(0x01FU, osFlagsWaitAny, osWaitForever);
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
			
			else if (rx_data == 0x1E) { //left 90d 0b00011110
				stop();
			}
			
			else if (rx_data == 0x20) { //need set proper value
				self_drive();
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

	// Initialize registers
	initPWM();
	initUART2(BAUD_RATE);
	initLED();
	initBuzzer();

	// Create new threads
	LEDThreadID = osThreadNew(LED, NULL, NULL);
  brainThreadID = osThreadNew(brain, NULL, &highPriority);
	motorThreadID = osThreadNew(motors, NULL, &aboveNormalPriority);
	musicThreadID = osThreadNew(music, NULL,NULL);

	// Start thread execution
	osKernelStart();                     
	for (;;) {}
}
