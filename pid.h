/*
 * pid.h - The Control System Definitions
 * This header defines the data structure we use to store PID settings
 * and promises that a calculation function exists.
 */

#ifndef PID_H                       // Check if 'PID_H' has not been defined yet
#define PID_H                       // If not, define it now to prevent double-loading

// --- Data Structure Definition ---
// We create a custom data type called 'PID_Config'.
// This allows us to pass all these variables around as a single package.
typedef struct {
    // 1. The "Tuning" Knobs (We set these once)
    double kp;                      // Variable to hold the Proportional Gain (Speed)
    double ki;                      // Variable to hold the Integral Gain (Accuracy)
    double kd;                      // Variable to hold the Derivative Gain (Stability)
    
    // 2. The "Memory" Variables (The code updates these)
    double integral;                // Accumulator to remember the total error over time
    double prev_error;              // Memory to store what the error was in the last loop
} PID_Config;                       // Name this structure 'PID_Config'

// --- Function Promise (Prototype) ---
// This tells main.cpp that a function named 'compute_pid' exists.
// Inputs: 
//   1. A pointer to our configuration box (pid)
//   2. The voltage we want (setpoint)
//   3. The voltage we actually have (measured)
// Output: 
//   The new PWM power level (double)
double compute_pid(PID_Config *pid, double setpoint, double measured);

#endif                              // End of the file check