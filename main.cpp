/*
 * main.cpp - Rho5 High-Performance Firmware
 * Acts as the "Engine" for the Cyber-Physical System.
 *
 * Features:
 * 1. Non-Blocking Command Parser (Listens while controlling).
 * 2. High-Speed Telemetry (100Hz update rate).
 * 3. Robust Error Handling (Buffer overflow protection).
 */

#define F_CPU 12000000UL

#include <avr/io.h>
#include <util/delay.h>
#include <stdio.h>
#include <stdlib.h>    // Required for atoi (text->int) and atof (text->double)
#include <string.h>    // Required for string manipulation
#include "drivers.h"   // Hardware abstraction layer
#include "pid.h"       // Control logic

// --- Global Buffer for Serial Data ---
// We use a small buffer to store incoming characters until 'Enter' is pressed.
#define BUFFER_SIZE 32
char rx_buffer[BUFFER_SIZE];
uint8_t rx_index = 0;

int main(void) {
    // --- 1. Hardware Initialization ---
    init_uart();       // Start High-Speed Serial (115200 baud)
    init_stdio();      // Link printf to UART
    init_pwm();        // Start Timer 0 for Voltage Output
    init_adc();        // Start ADC for Voltage Reading

    // Visual Confirmation: Flash LED on Reset
    DDRB |= (1 << PB7);
    PORTB |= (1 << PB7); _delay_ms(50); PORTB &= ~(1 << PB7); _delay_ms(50);
    PORTB |= (1 << PB7); _delay_ms(50); PORTB &= ~(1 << PB7);

    printf("Rho5_System_Ready\n");

    // --- 2. Control System Setup ---
    // Initialize PID with conservative starting values
    PID_Config myPid = {
        .kp = 0.1,
        .ki = 0.01,
        .kd = 0.0,
        .integral = 0.0,
        .prev_error = 0.0
    };

    double target = 512.0; // Default Setpoint (~1.65V)

    // --- 3. The Infinite Control Loop ---
    while (1) {
        
        // --- A. Non-Blocking Command Parser ---
        // Check if data is available without stopping the CPU
        if (uart_available()) {
            char c = getchar();

            // Check for End of Line (Enter Key)
            if (c == '\n' || c == '\r') {
                rx_buffer[rx_index] = 0; // Null-terminate the string
                
                if (rx_index > 0) {
                    char cmd = rx_buffer[0]; // Extract Command Letter
                    
                    // Optimization: Use 'atoi' for Setpoint (Integer math is faster)
                    // Use 'atof' for Gains (Floating point precision required)
                    if (cmd == 'S' || cmd == 's') {
                        target = (double)atoi(&rx_buffer[1]);
                    }
                    else if (cmd == 'P' || cmd == 'p') {
                        myPid.kp = atof(&rx_buffer[1]);
                    }
                    else if (cmd == 'I' || cmd == 'i') {
                        myPid.ki = atof(&rx_buffer[1]);
                    }
                    else if (cmd == 'D' || cmd == 'd') {
                        myPid.kd = atof(&rx_buffer[1]);
                    }
                }
                rx_index = 0; // Reset buffer for next message
            } 
            else {
                // Buffer Overflow Protection: Drop characters if full
                if (rx_index < (BUFFER_SIZE - 1)) {
                    rx_buffer[rx_index] = c;
                    rx_index++;
                }
            }
        }

        // --- B. Execute Control Logic (100Hz) ---
        uint16_t measured = read_adc();
        
        // Compute new output
        double output = compute_pid(&myPid, target, (double)measured);
        
        // Update Hardware
        set_pwm((uint8_t)output);

        // --- C. Telemetry Streaming ---
        // Format: DATA,Target,Measured,PWM
        // The GUI looks for the "DATA" tag to parse values for the graph.
        printf("DATA,%d,%d,%d\n", (int)target, measured, (int)output);

        // --- D. Loop Pacing ---
        _delay_ms(10); // Maintain approx 100Hz loop frequency
    }

    return 0;
}