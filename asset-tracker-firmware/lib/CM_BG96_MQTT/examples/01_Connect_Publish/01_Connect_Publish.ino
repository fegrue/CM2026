/*
 * CM_BG96_MQTT Example 01 — Connect to a broker and publish one message
 *
 * Steps:
 *   1. Power on BG96, set LTE-M mode and APN
 *   2. Wait for network registration
 *   3. Activate IP context
 *   4. Connect to MQTT broker
 *   5. Publish a test message
 *   6. Disconnect and power off
 *
 * Hardware: Arduino MKR Zero + Quectel BG96 (wiring in CM_BG96 README)
 */

#include <CM_BG96.h>
#include <CM_BG96_MQTT.h>

CM_BG96      modem;
CM_BG96_MQTT mqtt(modem);

void setup() {
    Serial.begin(115200);
    while (!Serial);

    modem.setDebugStream(&Serial);
    mqtt.setDebugStream(&Serial);

    Serial.println("Powering on BG96...");
    if (!modem.powerOn()) {
        Serial.println("ERROR: modem not responding. Check wiring.");
        while (1);
    }

    Serial.print("IMEI: "); Serial.println(modem.getIMEI());

    // Set LTE-M mode (restarts modem — takes ~8 s)
    modem.setNetworkMode(CM_BG96_NetMode::LTE_M);

    // Set your SIM card's APN here
    modem.setAPN("iot.1nce.net");

    Serial.println("Waiting for network registration (up to 3 min)...");
    if (!modem.waitForRegistration()) {
        Serial.println("ERROR: registration failed");
        modem.powerOff();
        while (1);
    }

    Serial.print("Signal quality: "); Serial.println(modem.getSignalQuality());

    if (!modem.activateContext()) {
        Serial.println("ERROR: could not activate IP context");
        modem.powerOff();
        while (1);
    }

    Serial.println("Connecting to MQTT broker...");
    // Replace with your broker, port, credentials
    if (!mqtt.connect("broker.example.com", 1883, modem.getIMEI(),
                      "user", "password")) {
        Serial.println("ERROR: MQTT connect failed");
        modem.deactivateContext();
        modem.powerOff();
        while (1);
    }

    Serial.println("Publishing...");
    if (mqtt.publish("test/hello", "Hello from BG96!")) {
        Serial.println("Published OK");
    } else {
        Serial.println("Publish failed");
    }

    mqtt.disconnect();
    modem.deactivateContext();
    modem.powerOff();
    Serial.println("Done.");
}

void loop() {}
