/*
 * drivers.h - The Hardware Definitions
 * This header file lists all the available hardware functions 
 * and gives human-readable names to the physical pins.
 */

#ifndef DRIVERS_H              // Check if this file has already been included
#define DRIVERS_H              // If not, define it now (prevents duplicate errors)

#include <avr/io.h>            // Include standard AVR input/output definitions
#include <stdio.h>             // Include standard types for input/output

// --- Pin Configuration (Human-Readable Names) ---

// We are using PB3 because it connects to Timer 0 (OC0A)
#define PWM_PIN    PB3         // Give the name 'PWM_PIN' to physical pin B3
#define PWM_PORT   PORTB       // The port register where PWM_PIN lives
#define PWM_DDR    DDRB        // The direction register (Input/Output) for Port B

// We are using PA0 because it is ADC Channel 0
#define ADC_PIN    PA0         // Give the name 'ADC_PIN' to physical pin A0
#define ADC_PORT   PORTA       // The port register where ADC_PIN lives
#define ADC_DDR    DDRA        // The direction register for Port A

// --- Function Promises (Prototypes) ---
// These tell main.cpp: "Trust me, these functions exist in drivers.cpp"

// Serial Communication (PC Interface)
void init_uart(void);          // Function to start the serial connection
void init_stdio(void);         // Function to link 'printf' to our serial connection
uint8_t uart_available(void);  // Function to check if the PC sent a key press

// PWM (Voltage Output)
void init_pwm(void);           // Function to configure Timer 0 for PWM generation
void set_pwm(uint8_t duty);    // Function to set the PWM duty cycle (0 to 255)

// ADC (Voltage Input)
void init_adc(void);           // Function to turn on the Analogue-to-Digital Converter
uint16_t read_adc(void);       // Function to read the current voltage (returns 0-1023)

#endif                         // End of the file check