/*
 * CM_BG96_MQTT Example 02 — Subscribe and receive incoming messages
 *
 * Connects to a broker, subscribes to a topic, then calls mqtt.loop()
 * from the Arduino loop to fire a callback on each incoming message.
 *
 * Test with: mosquitto_pub -h broker.example.com -t "test/cmd" -m "hello"
 *
 * Hardware: Arduino MKR Zero + Quectel BG96
 */

#include <CM_BG96.h>
#include <CM_BG96_MQTT.h>

CM_BG96      modem;
CM_BG96_MQTT mqtt(modem);

// Called by mqtt.loop() each time a message arrives on a subscribed topic
void onMessage(const char* topic, const char* payload) {
    Serial.print("[");
    Serial.print(topic);
    Serial.print("] ");
    Serial.println(payload);
}

void setup() {
    Serial.begin(115200);
    while (!Serial);

    modem.setDebugStream(&Serial);

    if (!modem.powerOn()) {
        Serial.println("ERROR: modem not responding");
        while (1);
    }

    modem.setNetworkMode(CM_BG96_NetMode::LTE_M);
    modem.setAPN("iot.1nce.net");

    Serial.println("Waiting for registration...");
    if (!modem.waitForRegistration()) {
        Serial.println("ERROR: registration failed");
        modem.powerOff();
        while (1);
    }

    modem.activateContext();

    Serial.println("Connecting to broker...");
    if (!mqtt.connect("broker.example.com", 1883, modem.getIMEI(),
                      "user", "password")) {
        Serial.println("ERROR: MQTT connect failed");
        while (1);
    }

    // Subscribe — wildcard '#' matches all sub-topics
    mqtt.subscribe("test/#", onMessage);
    Serial.println("Subscribed. Waiting for messages...");
}

void loop() {
    // Call frequently to receive incoming +QMTRECV: URCs from Serial1
    mqtt.loop();
}
