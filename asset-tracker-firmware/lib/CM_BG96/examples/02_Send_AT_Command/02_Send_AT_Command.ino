/*
 * CM_BG96 Example 02 — Raw AT command access
 *
 * Shows how to send any AT command directly using sendAT().
 * Useful for exploring the BG96 or using features not yet in a sub-library.
 *
 * Reference: Quectel BG96 AT Commands Manual
 *   https://www.quectel.com/wp-content/uploads/2020/09/Quectel_BG96_AT_Commands_Manual_V2.3.pdf
 */

#include <CM_BG96.h>

CM_BG96 modem;

char response[1024]; // caller-provided buffer for AT responses

void setup() {
    Serial.begin(115200);
    while (!Serial);

    if (!modem.powerOn()) {
        Serial.println("ERROR: BG96 not responding.");
        while (1);
    }

    // Example 1: query registered operator
    modem.sendAT("AT+COPS?", response, sizeof(response), 1000);
    Serial.print("Operator: "); Serial.println(response);

    // Example 2: query SIM status
    modem.sendAT("AT+CPIN?", response, sizeof(response));
    Serial.print("SIM: "); Serial.println(response);

    // Example 3: list files on BG96 user file system
    modem.sendAT("AT+QFLST=\"*\"", response, sizeof(response), 500);
    Serial.print("Files: "); Serial.println(response);

    // Example 4: check if response is OK
    modem.sendAT("AT", response, sizeof(response));
    if (CM_BG96::isOK(response, strlen(response))) {
        Serial.println("AT -> OK");
    }

    modem.powerOff();
}

void loop() {}
