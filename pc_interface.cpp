/*
 * pc_interface.cpp - The PC Side Control Station
 * This program runs on the Computer. It opens the USB Serial Port,
 * sends commands (S 512, P 0.1) to the Il Matto, and reads the live data.
 \\\\.\\COM34
 */

#include <windows.h>    // Needed for Serial Port communication on Windows
#include <iostream>     // Needed for cin/cout (User Input/Output)
#include <string>       // Needed for text handling
#include "com_utils.h"  // <--- NEW: Include our custom helper file

using namespace std;

// --- Configuration ---
// CHANGE THIS TO MATCH YOUR DEVICE MANAGER PORT!
const char *portName = "\\\\.\\COM34"; 
const int baudRate = 9600;

// --- Serial Port Handle ---
HANDLE hSerial;

// --- Function to Open Serial Port ---
bool initSerial() {
    // 1. Open the port
    hSerial = CreateFile(portName,
                         GENERIC_READ | GENERIC_WRITE,
                         0,
                         0,
                         OPEN_EXISTING,
                         FILE_ATTRIBUTE_NORMAL,
                         0);

    if (hSerial == INVALID_HANDLE_VALUE) {
        cerr << "Error: Could not open serial port " << portName << endl;
        return false;
    }

    // 2. Configure Settings (Baud Rate, Stop Bits, etc.)
    DCB dcbSerialParams = {0};
    dcbSerialParams.DCBlength = sizeof(dcbSerialParams);

    if (!GetCommState(hSerial, &dcbSerialParams)) {
        cerr << "Error: Could not get serial state" << endl;
        return false;
    }

    dcbSerialParams.BaudRate = baudRate;
    dcbSerialParams.ByteSize = 8;
    dcbSerialParams.StopBits = ONESTOPBIT;
    dcbSerialParams.Parity = NOPARITY;

    if (!SetCommState(hSerial, &dcbSerialParams)) {
        cerr << "Error: Could not set serial state" << endl;
        return false;
    }

    // 3. Configure Timeouts (Don't wait forever for data)
    COMMTIMEOUTS timeouts = {0};
    timeouts.ReadIntervalTimeout = 50;
    timeouts.ReadTotalTimeoutConstant = 50;
    timeouts.ReadTotalTimeoutMultiplier = 10;
    timeouts.WriteTotalTimeoutConstant = 50;
    timeouts.WriteTotalTimeoutMultiplier = 10;

    if (!SetCommTimeouts(hSerial, &timeouts)) {
        cerr << "Error: Could not set timeouts" << endl;
        return false;
    }

    return true;
}

// --- Function to Send Command ---
void sendCommand(string cmd) {
    // Add a newline because our Il Matto expects it
    cmd += "\n";
    DWORD bytesWritten;
    // Send the text to the board
    if (!WriteFile(hSerial, cmd.c_str(), cmd.length(), &bytesWritten, NULL)) {
        cerr << "Error: Failed to write to serial port." << endl;
    }
}

// --- Function to Read Data ---
void readData() {
    char tempChar;
    char buffer[256]; // Temporary storage
    DWORD bytesRead;
    int i = 0;

    // Read one character at a time until we hit a newline or run out of data
    do {
        ReadFile(hSerial, &tempChar, 1, &bytesRead, NULL);
        if (bytesRead > 0) {
            if (tempChar == '\n') break; // Stop at new line
            buffer[i] = tempChar;
            i++;
        }
    } while (bytesRead > 0 && i < 255);
    
    buffer[i] = '\0'; // Null-terminate the string
    if (i > 0) {
        cout << "Received: " << buffer << endl;
    }
}

// --- Main Menu ---
int main() {
    cout << "--- Il Matto Control Station ---" << endl;
    
    if (!initSerial()) {
        cout << "Failed to connect. Check COM port in code!" << endl;
        return 1;
    }

    // --- CLEANER: Flush any garbage data from previous runs ---
    clear_serial_buffers(hSerial);
    // ----------------------------------------------------------
    
    cout << "Connected to " << portName << " at " << baudRate << " baud." << endl;
    cout << "Commands: [S]etpoint, [P]Kp, [I]Ki, [D]Kd, [Q]uit" << endl;
    cout << "Example: Type 'S 500' to set voltage to 500." << endl;

    string input;
    while (true) {
        // 1. Show Prompt
        cout << ">> ";
        
        // 2. Get User Input
        getline(cin, input);
        
        if (input == "Q" || input == "q") break;

        // 3. Send to Board
        sendCommand(input);
        
        // 4. Wait a moment and read reply (Telemetry)
        Sleep(100); // Wait 100ms for board to reply
        readData();
    }

    CloseHandle(hSerial);
    return 0;
}