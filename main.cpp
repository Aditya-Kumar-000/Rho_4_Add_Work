/*
 * main.cpp - Robust Command Parser with LED Feedback
 */

#define F_CPU 12000000UL
#include <util/delay.h>
#include <stdio.h>
#include <stdlib.h> // Needed for atof
#include <string.h>
#include "drivers.h"
#include "pid.h"

// --- Global Buffer ---
char rx_buffer[32];
uint8_t rx_index = 0;

int main(void) {
    // --- Setup ---
    init_uart();
    init_stdio();
    init_pwm();
    init_adc();
    
    // Setup LED (PB7) for visual feedback
    DDRB |= (1 << PB7); 

    // Flash LED twice to show Reset
    PORTB |= (1 << PB7); _delay_ms(100); PORTB &= ~(1 << PB7); _delay_ms(100);
    PORTB |= (1 << PB7); _delay_ms(100); PORTB &= ~(1 << PB7);

    printf("SYSTEM_RESET_V2\n"); // Version 2 check

    PID_Config myPid;
    myPid.kp = 0.1;
    myPid.ki = 0.01;
    myPid.kd = 0.0;
    myPid.integral = 0;
    myPid.prev_error = 0;

    double target = 512.0;

    while (1) {
        // 1. Non-Blocking Reader
        if (uart_available()) {
            char c = getchar();
            
            // Handle Newline (Enter Key)
            if (c == '\n' || c == '\r') {
                rx_buffer[rx_index] = 0; // Cap the string
                
                if (rx_index > 0) { // Only parse if buffer isn't empty
                    
                    // VISUAL CONFIRMATION: Toggle LED when command received
                    PORTB ^= (1 << PB7);

                    char cmd = rx_buffer[0];       // First letter (S, P, I, D)
                    double val = atof(&rx_buffer[1]); // Convert rest to number
                    
                    if (cmd == 'S' || cmd == 's') {
                        target = val;
                        printf("MSG: Setpoint Updated to %.0f\n", target);
                    }
                    else if (cmd == 'P' || cmd == 'p') {
                        myPid.kp = val;
                        printf("MSG: Kp Updated to %.4f\n", val);
                    }
                    else if (cmd == 'I' || cmd == 'i') {
                        myPid.ki = val;
                        printf("MSG: Ki Updated to %.4f\n", val);
                    }
                    else if (cmd == 'D' || cmd == 'd') {
                        myPid.kd = val;
                        printf("MSG: Kd Updated to %.4f\n", val);
                    }
                    else {
                        printf("MSG: Unknown Command: %s\n", rx_buffer);
                    }
                }
                rx_index = 0; // Reset buffer
            } 
            else {
                // Store character
                if (rx_index < 31) {
                    rx_buffer[rx_index] = c;
                    rx_index++;
                }
            }
        }

        // 2. Control Loop
        uint16_t measured = read_adc();
        double output = compute_pid(&myPid, target, (double)measured);
        set_pwm((uint8_t)output);

        // 3. Telemetry (Added "DATA" prefix to identify this version)
        printf("DATA,%d,%d,%d\n", (int)target, measured, (int)output);

        _delay_ms(20);
    }
    return 0;
}