/*----------------------------------------------------------------------------
 * CMSIS-RTOS 'main' function template
 *---------------------------------------------------------------------------*/
 
#include "RTE_Components.h"
#include  CMSIS_device_header
#include "cmsis_os2.h"
#include "MKL25Z4.h"                    // Device header

#define RED_LED			18
#define GREEN_LED		19
#define BLUE_LED		1
#define MASK(val, places) 	((val) << (places))

#define BAUD_RATE 9600
#define UART_TX_PORTE22 22
#define UART_RX_PORTE23 23
#define UART_INT_PRIO 128

#define PTB0_Pin 0 // TPM1_CH0
#define PTB1_Pin 1 // TPM1_CH1
#define leftMotors TPM1_C0V // Yellow Wire, A1
#define rightMotors TPM1_C1V // Blue Wire, B1
 
/*----------------------------------------------------------------------------
 * Application main thread
 *---------------------------------------------------------------------------*/
 uint8_t rx_data;
 
 void initUART2(uint32_t baud_rate) {
	uint32_t divisor, bus_clock;
	
	SIM->SCGC4 |= SIM_SCGC4_UART2_MASK;
	SIM->SCGC5 |= SIM_SCGC5_PORTE_MASK;
	
	PORTE->PCR[UART_TX_PORTE22] &= ~PORT_PCR_MUX_MASK;
	PORTE->PCR[UART_TX_PORTE22] |= PORT_PCR_MUX(4);
	
	PORTE->PCR[UART_RX_PORTE23] &= ~PORT_PCR_MUX_MASK;
	PORTE->PCR[UART_RX_PORTE23] |= PORT_PCR_MUX(4);
	
	UART2->C2 &= ~((UART_C2_TE_MASK) | (UART_C2_RE_MASK));
	
	bus_clock = DEFAULT_SYSTEM_CLOCK / 2;
	divisor = bus_clock / (baud_rate * 16);
	UART2->BDH = UART_BDH_SBR(divisor >> 8);
	UART2->BDL = UART_BDL_SBR(divisor);
	
	UART2->C1 = 0;
	UART2->S2 = 0;
	UART2->C3 = 0;
	
	UART2->C2 |= ((UART_C2_TE_MASK) | (UART_C2_RE_MASK));
}
 
 typedef enum {
  green,
  red,
  blue
} color_t;
 
 void clearRGB() {
	PTB->PDOR |= (MASK(1, RED_LED) | MASK(1, GREEN_LED));
	PTD->PDOR |= MASK(1, BLUE_LED);
}

static void led_control(color_t color) {
	clearRGB();
	switch (color) {
		case green:
			PTB->PDOR = ~MASK(1, GREEN_LED);
			break;
		case red:
			PTB->PDOR = ~MASK(1, RED_LED);
			break;
		case blue:
			PTD->PDOR = ~MASK(1, BLUE_LED);
			break;
		default:
			clearRGB();
	}
}

void initPWM(void){
  
  // Enable Clock Gating for PORTB
  SIM_SCGC5 |= SIM_SCGC5_PORTB_MASK;
  
  // Configure Mode ALT3 for the PWM pin operation - Pg 162 & 184
  PORTB->PCR[PTB0_Pin] &= ~PORT_PCR_MUX_MASK;
  PORTB->PCR[PTB0_Pin] |= PORT_PCR_MUX(3);
  
  PORTB->PCR[PTB1_Pin] &= ~PORT_PCR_MUX_MASK;
  PORTB->PCR[PTB1_Pin] |= PORT_PCR_MUX(3);
  
  // Enable Clock Gating for Timers - Pg 208
  SIM->SCGC6 |= SIM_SCGC6_TPM1_MASK; // Enable clock gate for TPM1 module
  
  // Select clock for TPM module - Pg 196
  SIM->SOPT2 &= ~SIM_SOPT2_TPMSRC_MASK;
  SIM->SOPT2 |= SIM_SOPT2_TPMSRC(1); // MCGFLLCLK clock or MCGPLLCLK/2 selected
  
  // Set Modulo Value [(Clk Speed)/(Prescalar)]/MOD = PWM Frequency
  // 48MHz/128 = 375kHz/3750 = 100Hz << Something wrong with calculations, currently f = 82Hz
  // The TPM period when using up counting is (MOD + 0x0001) × period of the TPM counter clock.
  TPM1->MOD = 2000; // Pg 554
  
  // Edge-Aligned PWM - Pg 553
  TPM1->SC &= ~((TPM_SC_CMOD_MASK) | (TPM_SC_PS_MASK));
  TPM1->SC |= (TPM_SC_CMOD(1) | TPM_SC_PS(7)); // LPTPM counter increments on every LPTPM counter clock, Prescalar = 128
  TPM1->SC &= ~(TPM_SC_CPWMS_MASK); 
  TPM1->SC |= TPM_SC_CPWMS(0); // LPTPM counter operates in up counting mode.
  
  // Enable PWM on TPM1 Channel 0 & 1 -> PTB0 - Pg 556
  TPM1_C0SC &= ~((TPM_CnSC_ELSB_MASK) | (TPM_CnSC_ELSA_MASK) | (TPM_CnSC_MSB_MASK) | (TPM_CnSC_MSA_MASK));
  TPM1_C0SC |= (TPM_CnSC_MSB(1) | TPM_CnSC_MSA(0) | TPM_CnSC_ELSB(1) | TPM_CnSC_ELSA(0)); // Edge-aligned PWM, High-true pulses (clear Output on match, set Output on reload)
  
  TPM1_C1SC &= ~((TPM_CnSC_ELSB_MASK) | (TPM_CnSC_ELSA_MASK) | (TPM_CnSC_MSB_MASK) | (TPM_CnSC_MSA_MASK));
  TPM1_C1SC |= (TPM_CnSC_MSB(1) | TPM_CnSC_MSA(0) | TPM_CnSC_ELSB(1) | TPM_CnSC_ELSA(0)); // Edge-aligned PWM, High-true pulses (clear Output on match, set Output on reload)

}

void forward(void){
  leftMotors = 500;
  rightMotors = 500;
}

void backward(void){
}

void stop(void){
  leftMotors = 0;
  rightMotors = 0;
}

void leftTurn(void){
  leftMotors = 500;
  rightMotors = 0;
}

void rightTurn(void){
  leftMotors = 0;
  rightMotors = 500;
}

void fRight(void){
  leftMotors = 400;
  rightMotors = 500;
}

void fLeft(void){
  leftMotors = 500;
  rightMotors = 400;
}

void initLED(void)
{
	// Enable Clock to PORTB and PORTD
	SIM->SCGC5 |= ((SIM_SCGC5_PORTB_MASK) | (SIM_SCGC5_PORTD_MASK));
	
	// Configure MUX settings to make all 3 pins GPIO
	PORTB->PCR[RED_LED] &= ~PORT_PCR_MUX_MASK;
	PORTB->PCR[RED_LED] |= PORT_PCR_MUX(1);
	
	PORTB->PCR[GREEN_LED] &= ~PORT_PCR_MUX_MASK;
	PORTB->PCR[GREEN_LED] |= PORT_PCR_MUX(1);
	
	PORTD->PCR[BLUE_LED] &= ~PORT_PCR_MUX_MASK;
	PORTD->PCR[BLUE_LED] |= PORT_PCR_MUX(1);
	
	// Set Data Direction Registers for PortB and PortD
	PTB->PDDR |= (MASK(1, RED_LED) | MASK(1, GREEN_LED));
	PTD->PDDR |= MASK(1, BLUE_LED);
}
 
void app_main (void *argument) {
 
  // ...
  for (;;) {}
}

uint8_t UART2_receive_poll(void) {
	while (!(UART2->S1 & UART_S1_RDRF_MASK));
	return (UART2->D);
}
 
int main (void) {
 
  // System Initialization
  SystemCoreClockUpdate();
	initLED();
	initUART2(BAUD_RATE);
	initPWM();
//  // ...
// 
//  osKernelInitialize();                 // Initialize CMSIS-RTOS
//  osThreadNew(app_main, NULL, NULL);    // Create application main thread
//  osKernelStart();                      // Start thread execution
//  for (;;) {}
	while(1) {
      rx_data = UART2_receive_poll();
          /*
           Perform necessary if-else checks to compare rx_data with expected values.
           Take appropriate action if any expected value is received
           */
			if (rx_data == 0x10) { //forward
				forward();
			}
			if (rx_data == 0x12) { //backward
				led_control(green);
			}
			if (rx_data == 0x14) { //left 90d
				leftTurn();
			}
			if (rx_data == 0x16) { //left 90d
				rightTurn();
			}
			if (rx_data == 0x18) { //left 90d
				fLeft();
			}
			if (rx_data == 0x1A) { //left 90d
				fRight();
			}
			if (rx_data == 0x1E) { //left 90d
				stop();
			}
	}
}
