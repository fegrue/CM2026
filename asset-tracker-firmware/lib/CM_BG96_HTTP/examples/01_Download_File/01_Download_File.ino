/*
 * CM_BG96_HTTP Example 01 — HTTP GET: download file to UFS
 *
 * Downloads a file from a URL and saves it to the BG96's internal
 * User File System (UFS). Then verifies it's there with listFiles().
 *
 * Hardware: Arduino MKR Zero + Quectel BG96
 * Requires: SIM card with data plan
 */

#include <CM_BG96.h>
#include <CM_BG96_HTTP.h>

CM_BG96      modem;
CM_BG96_HTTP http(modem);

char filelist[512];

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

    if (!modem.activateContext()) {
        Serial.println("ERROR: IP context failed");
        modem.powerOff();
        while (1);
    }

    http.begin();  // configure HTTP stack

    // Clean up any existing file from a previous run
    http.deleteFile("UFS:test.bin");

    Serial.println("Downloading file...");
    // Replace with a real URL accessible from your SIM's network
    int status = http.get("http://example.com/test.bin", "UFS:test.bin");
    Serial.print("HTTP status: "); Serial.println(status);

    if (status == 200) {
        Serial.println("Download OK. Files on UFS:");
        if (http.listFiles("*", filelist, sizeof(filelist))) {
            Serial.println(filelist);
        }
        // Clean up
        http.deleteFile("UFS:test.bin");
        Serial.println("File deleted.");
    }

    modem.deactivateContext();
    modem.powerOff();
    Serial.println("Done.");
}

void loop() {}
