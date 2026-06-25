/*
 * CM_BG96_HTTP Example 02 — Write a file to UFS then POST it to a server
 *
 * Creates a small CSV file on the BG96's internal User File System (UFS),
 * then uploads it via HTTP POST. Demonstrates the full write → post → delete
 * cycle used for data upload.
 *
 * Hardware: Arduino MKR Zero + Quectel BG96
 * Requires: SIM card with data plan + a server that accepts POST
 */

#include <CM_BG96.h>
#include <CM_BG96_HTTP.h>

CM_BG96      modem;
CM_BG96_HTTP http(modem);

// Small CSV payload to upload
static const char CSV_DATA[] = "timestamp,value\r\n1700000000,42.5\r\n";

void setup() {
    Serial.begin(115200);
    while (!Serial);

    modem.setDebugStream(&Serial);
    http.setDebugStream(&Serial);

    Serial.println("Powering on BG96...");
    if (!modem.powerOn()) {
        Serial.println("ERROR: modem not responding");
        while (1);
    }

    modem.setNetworkMode(CM_BG96_NetMode::LTE_M);
    modem.setAPN("iot.1nce.net");  // replace with your SIM's APN

    Serial.println("Waiting for registration...");
    if (!modem.waitForRegistration()) {
        Serial.println("ERROR: registration failed");
        modem.powerOff();
        while (1);
    }

    modem.activateContext();
    http.begin();

    // --- Step 1: write CSV to UFS ---
    http.deleteFile("UFS:upload.csv");  // remove stale file if any

    int fh = http.openFile("UFS:upload.csv", 1);  // mode 1 = write/create
    if (fh < 0) {
        Serial.println("ERROR: could not open UFS file for writing");
        modem.deactivateContext();
        modem.powerOff();
        while (1);
    }

    http.writeFile(fh, (const uint8_t*)CSV_DATA, strlen(CSV_DATA));
    http.closeFile(fh);
    Serial.println("CSV written to UFS.");

    // --- Step 2: POST file to server ---
    Serial.println("Uploading...");
    // Replace with your server's upload endpoint
    int status = http.post("http://example.com/api/upload", "UFS:upload.csv");
    Serial.print("HTTP status: "); Serial.println(status);

    // --- Step 3: cleanup ---
    http.deleteFile("UFS:upload.csv");

    modem.deactivateContext();
    modem.powerOff();
    Serial.println("Done.");
}

void loop() {}
