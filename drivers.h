/*
 * drivers.h - Hardware Configuration Header
 * Defines pin mappings and function prototypes for the Il Matto board.
 *
 * Hardware Map:
 * - PWM Output: Pin PB3 (Connected to Timer 0 OC0A)
 * - ADC Input:  Pin PA0 (ADC Channel 0)
 * - UART:       Pins PD0/PD1 (Standard) or PD2/PD3 (if using UART1)
 */

#ifndef DRIVERS_H
#define DRIVERS_H

#include <avr/io.h>
#include <stdio.h>

// --- Configuration Constants ---
// We define the baud rate here for reference, though drivers.cpp 
// uses a specific optimized UBRR value for this speed.
#define BAUD_RATE 115200

// --- Pin Definitions ---
// Uses standard AVR naming conventions (PORT, DDR, PIN)

// PWM Pin: Must be PB3 because that is physically where Timer 0's Output Compare A (OC0A) lives.
#define PWM_PIN    PB3
#define PWM_PORT   PORTB
#define PWM_DDR    DDRB

// ADC Pin: We use Channel 0 (PA0) for simplicity.
#define ADC_PIN    PA0
#define ADC_PORT   PORTA
#define ADC_DDR    DDRA

// --- Function Prototypes (The Public API) ---

// Initialization Functions (Call these once in setup)
void init_uart(void);
void init_stdio(void);
void init_pwm(void);
void init_adc(void);

// Operational Functions (Call these in the loop)
void set_pwm(uint8_t duty);    // Hardware PWM control
uint16_t read_adc(void);       // Hardware ADC reading
uint8_t uart_available(void);  // Non-blocking data check

// Internal Helper Functions (Used by printf/scanf)
int uart_putchar(char c, FILE *stream);
int uart_getchar(FILE *stream);

#endif // DRIVERS_H