/*
 * com_utils.h
 * Helper function definitions for Serial Communication.
 */

#ifndef COM_UTILS_H
#define COM_UTILS_H

#include <windows.h>

// Function Prototype: Promotes the "clear_serial_buffers" function
// so other files can use it.
void clear_serial_buffers(HANDLE hSerial);

#endif