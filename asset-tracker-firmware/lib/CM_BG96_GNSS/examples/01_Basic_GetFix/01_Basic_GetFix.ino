/*
 * CM_BG96_GNSS Example 01 — Basic GNSS fix acquisition
 *
 * Powers on the BG96, starts the GPS engine, waits up to 2.5 minutes
 * for a fix, prints the result, then powers off.
 *
 * Note: Cold fix (no AGPS) typically takes 30–90 seconds outdoors with
 * a clear view of the sky. See Example 02 for faster fix with AGPS.
 *
 * Hardware: Arduino MKR Zero + Quectel BG96 (GPS antenna required)
 */

#include <CM_BG96.h>
#include <CM_BG96_GNSS.h>

CM_BG96      modem;
CM_BG96_GNSS gnss(modem);

void setup() {
    Serial.begin(115200);
    while (!Serial);

    modem.setDebugStream(&Serial);
    gnss.setDebugStream(&Serial);

    Serial.println("Powering on BG96...");
    if (!modem.powerOn()) {
        Serial.println("ERROR: modem not responding");
        while (1);
    }

    Serial.println("Starting GPS engine...");
    if (!gnss.begin()) {
        Serial.println("ERROR: could not start GPS engine");
        modem.powerOff();
        while (1);
    }

    Serial.println("Waiting for fix (up to 2.5 min)...");
    CM_BG96_Fix fix;
    if (gnss.getFix(fix)) {
        Serial.println("--- GNSS Fix ---");
        Serial.print("UTC:       "); Serial.println(fix.utc);
        Serial.print("Latitude:  "); Serial.println(fix.lat, 6);
        Serial.print("Longitude: "); Serial.println(fix.lon, 6);
        Serial.print("Altitude:  "); Serial.print(fix.alt); Serial.println(" m");
        Serial.print("Speed:     "); Serial.print(fix.speed); Serial.println(" km/h");
        Serial.print("HDOP:      "); Serial.println(fix.hdop, 1);
        Serial.print("Satellites:"); Serial.println(fix.nsat);
    } else {
        Serial.println("No fix within timeout.");
    }

    gnss.end();
    modem.powerOff();
    Serial.println("Done.");
}

void loop() {}
