/*
 * com_utils.cpp
 * Implementation of the helper functions.
 */

#include "com_utils.h"
#include <iostream>

// This function asks Windows to dump any old data sitting in the pipes
void clear_serial_buffers(HANDLE hSerial) {
    // PURGE_RXCLEAR: Clear the "Receive" buffer (Input)
    // PURGE_TXCLEAR: Clear the "Transmit" buffer (Output)
    // PURGE_RXABORT: Stop any current reads immediately
    // PURGE_TXABORT: Stop any current writes immediately
    
    if (PurgeComm(hSerial, PURGE_RXCLEAR | PURGE_TXCLEAR | PURGE_RXABORT | PURGE_TXABORT)) {
        std::cout << ">> [System] COM Port buffers flushed and ready." << std::endl;
    } else {
        std::cerr << ">> [Error] Failed to flush COM buffers." << std::endl;
    }
}