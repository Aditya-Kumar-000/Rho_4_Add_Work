/*
 * controller.c - Pure C Version
 * Runs on systems with broken C++ libraries.
 */

#include <windows.h>
#include <stdio.h>
#include <string.h>

// --- CONFIGURATION ---
// CHANGE THIS to your COM port (e.g. COM34)
const char *PORT_NAME = "\\\\.\\COM34";
const int BAUD_RATE = 9600;

HANDLE hSerial;

// --- HELPER: Clear Buffers ---
void clear_serial_buffers() {
    if (PurgeComm(hSerial, PURGE_RXCLEAR | PURGE_TXCLEAR | PURGE_RXABORT | PURGE_TXABORT)) {
        printf(">> [System] Buffers flushed.\n");
    }
}

// --- HELPER: Init Serial ---
int initSerial() {
    hSerial = CreateFile(PORT_NAME, GENERIC_READ | GENERIC_WRITE, 0, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    if (hSerial == INVALID_HANDLE_VALUE) return 0;

    DCB dcbSerialParams = {0};
    dcbSerialParams.DCBlength = sizeof(dcbSerialParams);

    if (!GetCommState(hSerial, &dcbSerialParams)) return 0;

    dcbSerialParams.BaudRate = BAUD_RATE;
    dcbSerialParams.ByteSize = 8;
    dcbSerialParams.StopBits = ONESTOPBIT;
    dcbSerialParams.Parity = NOPARITY;

    if (!SetCommState(hSerial, &dcbSerialParams)) return 0;

    COMMTIMEOUTS timeouts = {0};
    timeouts.ReadIntervalTimeout = 50;
    timeouts.ReadTotalTimeoutConstant = 50;
    timeouts.ReadTotalTimeoutMultiplier = 10;
    timeouts.WriteTotalTimeoutConstant = 50;
    timeouts.WriteTotalTimeoutMultiplier = 10;

    if (!SetCommTimeouts(hSerial, &timeouts)) return 0;

    return 1;
}

// --- HELPER: Send Command ---
void sendCommand(char *cmd) {
    char buffer[128];
    // Add newline carefully
    sprintf(buffer, "%s\n", cmd);
    
    DWORD bytesWritten;
    WriteFile(hSerial, buffer, strlen(buffer), &bytesWritten, NULL);
}

// --- HELPER: Read Data ---
void readData() {
    char tempChar;
    char buffer[256];
    DWORD bytesRead;
    int i = 0;

    do {
        if (ReadFile(hSerial, &tempChar, 1, &bytesRead, NULL) && bytesRead > 0) {
            if (tempChar == '\n') break;
            buffer[i++] = tempChar;
        }
    } while (bytesRead > 0 && i < 255);

    buffer[i] = '\0';
    if (i > 0) printf("Received: %s\n", buffer);
}

int main() {
    printf("--- Il Matto Control Station (C Version) ---\n");

    if (!initSerial()) {
        printf("Error: Could not connect to %s\n", PORT_NAME);
        return 1;
    }

    clear_serial_buffers();
    printf("Connected to %s. Type 'Q' to quit.\n", PORT_NAME);

    char input[100];
    while (1) {
        printf(">> ");
        if (fgets(input, sizeof(input), stdin) == NULL) break;

        // Remove newline from input
        input[strcspn(input, "\n")] = 0;

        if (strcasecmp(input, "q") == 0) break;

        sendCommand(input);
        Sleep(100);
        readData();
    }

    CloseHandle(hSerial);
    return 0;
}