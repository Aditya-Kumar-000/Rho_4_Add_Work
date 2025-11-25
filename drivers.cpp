/*
 * drivers.cpp - The Hardware Implementation (C++ Fixed Version)
 */

#define F_CPU 12000000UL           
#include <avr/io.h>                
#include <stdio.h>                 
#include "drivers.h"               

// --- Forward Declarations ---
// We must tell the compiler these exist BEFORE we use them in init_stdio
int uart_putchar(char c, FILE *stream);
int uart_getchar(FILE *stream);

// --- Global File Streams ---
// In C++, we define these simply here, then configure them inside init_stdio()
FILE uart_output;
FILE uart_input;

// ==========================================
// 1. PWM (Pulse Width Modulation) Driver
// ==========================================
void init_pwm(void) {
    PWM_DDR |= (1 << PWM_PIN);     
    TCCR0A = (1 << WGM00) | (1 << WGM01) | (1 << COM0A1);
    TCCR0B = (1 << CS01) | (1 << CS00); 
}

void set_pwm(uint8_t duty) {
    OCR0A = duty;                  
}

// ==========================================
// 2. ADC (Analogue to Digital Converter) Driver
// ==========================================
void init_adc(void) {
    ADMUX = (1 << REFS0);
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);
}

uint16_t read_adc(void) {
    ADCSRA |= (1 << ADSC);         
    while (ADCSRA & (1 << ADSC));  
    return ADC;                    
}

// ==========================================
// 3. UART (Serial Communication) Driver
// ==========================================
void init_uart(void) {
    unsigned int ubrr = 77;
    UBRR0H = (unsigned char)(ubrr >> 8); 
    UBRR0L = (unsigned char)ubrr;        
    UCSR0B = (1 << RXEN0) | (1 << TXEN0);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
}

void init_stdio(void) {
    // C++ Compatible Stream Setup
    // We initialize the streams at runtime instead of using the complex macro
    fdev_setup_stream(&uart_output, uart_putchar, NULL, _FDEV_SETUP_WRITE);
    fdev_setup_stream(&uart_input, NULL, uart_getchar, _FDEV_SETUP_READ);
    
    stdout = &uart_output;         
    stdin  = &uart_input;          
}

uint8_t uart_available(void) {
    if (UCSR0A & (1 << RXC0)) return 1;
    else return 0;
}

// Helper: Send Character
int uart_putchar(char c, FILE *stream) {
    if (c == '\n') uart_putchar('\r', stream);
    while (!(UCSR0A & (1 << UDRE0)));
    UDR0 = c;
    return 0;
}

// Helper: Read Character
int uart_getchar(FILE *stream) {
    while (!(UCSR0A & (1 << RXC0)));
    return UDR0;
}