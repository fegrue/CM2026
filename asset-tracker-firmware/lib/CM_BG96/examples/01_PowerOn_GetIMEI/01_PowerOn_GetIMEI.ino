/*
 * CM_BG96 Example 01 — Power on and read module identity
 *
 * The simplest possible use of CM_BG96:
 *   1. Power on the BG96
 *   2. Read IMEI, firmware version, and SIM ICCID
 *   3. Power off
 *
 * Wiring (MKR Zero):
 *   Pin 2 → ENABLE_PWR_BG96 (modem power switch)
 *   Pin 4 → PWRK            (power key)
 *   Pin 5 → RESET_BG96      (hardware reset)
 *   TX1   → BG96 RXD
 *   RX1   → BG96 TXD
 */

#include <CM_BG96.h>

CM_BG96 modem;

void setup() {
    Serial.begin(115200);
    while (!Serial);

    modem.setDebugStream(&Serial); // show all AT traffic

    Serial.println("Powering on BG96...");
    if (!modem.powerOn()) {
        Serial.println("ERROR: BG96 did not respond. Check wiring.");
        while (1);
    }

    Serial.print("IMEI:     "); Serial.println(modem.getIMEI());
    Serial.print("Firmware: "); Serial.println(modem.getFirmware());
    Serial.print("SIM ID:   "); Serial.println(modem.getSimId());

    int rssi = modem.getSignalQuality();
    Serial.print("Signal:   "); Serial.println(rssi);

    modem.powerOff();
    Serial.println("Done.");
}

void loop() {}
