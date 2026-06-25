/*
 * CM_BG96_GNSS Example 02 — Assisted GPS (AGPS) for fast fix
 *
 * Downloads Qualcomm XTRA assistance data over LTE-M, injects it
 * into the BG96, then acquires a fix. AGPS reduces cold-fix time
 * from ~90 s to ~5–15 s outdoors.
 *
 * Requirements:
 *   - SIM card with data plan
 *   - GPS antenna with outdoor sky view
 *   - modem.getTime() must return a valid time (needs network sync first)
 *
 * Hardware: Arduino MKR Zero + Quectel BG96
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

    // Network needed to download AGPS data and sync time
    modem.setNetworkMode(CM_BG96_NetMode::LTE_M);
    modem.setAPN("iot.1nce.net");  // replace with your SIM's APN

    Serial.println("Waiting for registration...");
    if (!modem.waitForRegistration()) {
        Serial.println("ERROR: registration failed");
        modem.powerOff();
        while (1);
    }

    // Get current UTC time (synced via NITZ after registration)
    CM_BG96_Time t;
    if (!modem.getTime(t)) {
        Serial.println("WARNING: could not read time — AGPS data may be rejected");
    }

    // Enable AGPS feature and activate IP context for download
    gnss.enableAGPS(true);
    modem.activateContext();

    Serial.println("Downloading AGPS data (~100 KB, may take 30 s)...");
    if (!gnss.updateAssistanceData(t)) {
        Serial.println("WARNING: AGPS download failed — continuing with cold fix");
    } else {
        Serial.println("AGPS data injected OK");
    }

    modem.deactivateContext();

    // Start GPS engine AFTER AGPS data is injected
    Serial.println("Starting GPS engine...");
    gnss.begin();

    Serial.println("Waiting for fix (should be fast with AGPS)...");
    CM_BG96_Fix fix;
    if (gnss.getFix(fix, 60000)) {  // 60 s timeout with AGPS
        Serial.println("--- GNSS Fix ---");
        Serial.print("UTC:       "); Serial.println(fix.utc);
        Serial.print("Latitude:  "); Serial.println(fix.lat, 6);
        Serial.print("Longitude: "); Serial.println(fix.lon, 6);
        Serial.print("Altitude:  "); Serial.print(fix.alt); Serial.println(" m");
        Serial.print("Speed:     "); Serial.print(fix.speed); Serial.println(" km/h");
        Serial.print("Satellites:"); Serial.println(fix.nsat);
    } else {
        Serial.println("No fix within 60 s.");
    }

    gnss.end();
    modem.powerOff();
    Serial.println("Done.");
}

void loop() {}
