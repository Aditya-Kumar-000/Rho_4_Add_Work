/*
 * drivers.cpp - Hardware Abstraction Layer
 * Handles direct register manipulation for PWM, ADC, and High-Speed UART.
 *
 * Source References:
 * - PWM/ADC Registers: ATmega644P Datasheet (Chapters 13 & 20)
 * - UART Double Speed Calculation: ATmega644P Datasheet (Table 16-9)
 */

#define F_CPU 12000000UL
#include <avr/io.h>
#include <stdio.h>
#include "drivers.h"

// File stream objects for printf/scanf redirection
FILE uart_output;
FILE uart_input;

// ==========================================
// 1. PWM Driver (Timer 0)
// ==========================================
void init_pwm(void) {
    // Set PB3 (OC0A) as Output
    PWM_DDR |= (1 << PWM_PIN);

    // Configure Timer 0: Fast PWM Mode, Non-Inverting
    // WGM00 | WGM01 = Fast PWM
    // COM0A1 = Clear on Compare Match
    TCCR0A = (1 << WGM00) | (1 << WGM01) | (1 << COM0A1);

    // Set Prescaler to /64
    // Frequency = 12MHz / (256 * 64) approx 732Hz
    TCCR0B = (1 << CS01) | (1 << CS00);
}

void set_pwm(uint8_t duty) {
    OCR0A = duty; // Hardware updates pin automatically
}

// ==========================================
// 2. ADC Driver (Analog Input)
// ==========================================
void init_adc(void) {
    // Select AVcc as voltage reference
    ADMUX = (1 << REFS0);

    // Enable ADC, Set Prescaler to /128
    // 12MHz / 128 = 93.75kHz (Ideal range is 50-200kHz)
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);
}

uint16_t read_adc(void) {
    ADCSRA |= (1 << ADSC);        // Start Conversion
    while (ADCSRA & (1 << ADSC)); // Wait for completion
    return ADC;                   // Return 10-bit result
}

// ==========================================
// 3. UART Driver (High Speed 115200)
// ==========================================
void init_uart(void) {
    /* * Baud Rate Calculation for 115200 at 12MHz
     * Standard mode error is too high (>8%).
     * We MUST use Double Speed Mode (U2X0).
     * Formula: UBRR = (F_CPU / (8 * BAUD)) - 1
     * UBRR = (12,000,000 / (8 * 115200)) - 1 = 12.02 -> 12
     */
    unsigned int ubrr = 12;

    UBRR0H = (unsigned char)(ubrr >> 8);
    UBRR0L = (unsigned char)ubrr;

    // Enable Double Speed Mode
    UCSR0A |= (1 << U2X0);

    // Enable Receiver and Transmitter
    UCSR0B = (1 << RXEN0) | (1 << TXEN0);

    // Set Frame Format: 8 data, 1 stop bit
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
}

void init_stdio(void) {
    // Link standard IO functions to UART streams
    fdev_setup_stream(&uart_output, uart_putchar, NULL, _FDEV_SETUP_WRITE);
    fdev_setup_stream(&uart_input, NULL, uart_getchar, _FDEV_SETUP_READ);
    stdout = &uart_output;
    stdin  = &uart_input;
}

uint8_t uart_available(void) {
    // Check if Receive Complete (RXC0) flag is set
    return (UCSR0A & (1 << RXC0));
}

int uart_putchar(char c, FILE *stream) {
    if (c == '\n') uart_putchar('\r', stream);
    while (!(UCSR0A & (1 << UDRE0))); // Wait for buffer empty
    UDR0 = c;
    return 0;
}

int uart_getchar(FILE *stream) {
    while (!(UCSR0A & (1 << RXC0)));  // Wait for data
    return UDR0;
}