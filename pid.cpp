/*
 * pid.cpp - The Control Logic Implementation
 * This file performs the math to calculate the best PWM output
 * based on the difference between what we want (Setpoint) and what we have (Measured).
 */

#include "pid.h"                  // Include our blueprint so we know what 'PID_Config' looks like

double compute_pid(PID_Config *pid, double setpoint, double measured) {
    
    // Step 1: Calculate the Error
    // The error is simply the difference between our goal and reality.
    double error = setpoint - measured;

    // Step 2: Calculate the Proportional Term (P)
    // "How far off are we right now?"
    // Multiply error by Kp. Large error = Large reaction.
    double p_term = pid->kp * error;

    // Step 3: Calculate the Integral Term (I)
    // "How long have we been wrong?"
    // We add the current error to our running total (accumulator).
    pid->integral += error;
    
    // Multiply the total accumulated error by Ki.
    // This pushes the output harder if a small error persists for a long time.
    double i_term = pid->ki * pid->integral;

    // Step 4: Calculate the Derivative Term (D)
    // "How fast are we approaching the goal?"
    // Subtract the previous error from the current error to find the speed of change.
    double d_term = pid->kd * (error - pid->prev_error);

    // Save the current error to 'prev_error' so we can use it in the next loop
    pid->prev_error = error;

    // Step 5: Calculate Total Output
    // Sum up all three components to get the final request.
    double output = p_term + i_term + d_term;

    // Step 6: Output Clamping (Anti-Windup) - CRITICAL for Distinction
    // The PWM hardware can only handle numbers between 0 and 255.
    // If the math asks for "500", we must limit it to 255.
    
    if (output > 255.0) {
        output = 255.0;           // Cap the output at the maximum possible value
        
        // Anti-Windup: If we are already at max power, stop the Integral from growing.
        // We subtract the error we just added to prevent the 'memory' from getting too big.
        pid->integral -= error;   
        
    } else if (output < 0.0) {
        output = 0.0;             // Cap the output at the minimum possible value (0)
        
        // Anti-Windup: Same here, if we are at 0 power, stop the Integral from growing negative.
        pid->integral -= error;
    }

    // Step 7: Return the Result
    return output;                // Send the calculated, safe value back to main.cpp
}