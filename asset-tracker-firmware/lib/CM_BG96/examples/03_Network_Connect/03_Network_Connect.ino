/*
 * CM_BG96 Example 03 — Network registration + serving cell info
 *
 * Connects to LTE-M, waits for registration, then reads:
 *   - Signal quality (RSSI)
 *   - Serving cell (MCC, MNC, Cell ID, TAC)
 *
 * This is the foundation used by CM_BG96_MQTT, CM_BG96_GNSS, CM_BG96_HTTP —
 * those sub-libraries call modem.setAPN() + modem.activateContext() internally.
 */

#include <CM_BG96.h>

CM_BG96 modem;

void setup() {
    Serial.begin(115200);
    while (!Serial);

    modem.setDebugStream(&Serial);

    if (!modem.powerOn()) {
        Serial.println("ERROR: BG96 not responding.");
        while (1);
    }

    // Set LTE-M mode (restarts modem to apply)
    Serial.println("Setting network mode to LTE-M...");
    modem.setNetworkMode(CM_BG96_NetMode::LTE_M);

    // Set APN for your SIM card
    // Common APNs: "iot.1nce.net" (1NCE), "internet.m2mportal.de" (Telekom M2M)
    modem.setAPN("iot.1nce.net");

    // Wait up to 3 minutes for network registration
    Serial.println("Waiting for network registration...");
    if (!modem.waitForRegistration()) {
        Serial.println("ERROR: Network registration failed.");
        modem.powerOff();
        while (1);
    }

    Serial.print("Signal quality (RSSI): ");
    Serial.println(modem.getSignalQuality());

    CM_BG96_CellInfo cell;
    if (modem.getServingCell(cell)) {
        Serial.println("--- Serving Cell ---");
        Serial.print("Access: "); Serial.println(cell.access);
        Serial.print("MCC:    "); Serial.println(cell.mcc);
        Serial.print("MNC:    "); Serial.println(cell.mnc);
        Serial.print("Cell ID:"); Serial.println(cell.cellid);
        Serial.print("TAC/LAC:"); Serial.println(cell.lac);
        if (cell.rssi[0]) {
            Serial.print("RSSI:   "); Serial.println(cell.rssi);
        }
    } else {
        Serial.println("Could not read serving cell (still searching?)");
    }

    modem.powerOff();
}

void loop() {}
