#include "mqtt_link.h"

#ifndef MODE_USB

#include "config.h"
#include "globals.h"
#include "secrets.h"

bool connectMqtt() {
    return mqtt.connect(BROKER, BROKER_PORT, modem.getIMEI(),
                        SECRET_MQTT_USER, SECRET_MQTT_PASS);
}

void publishWithRetry(const char* payload) {
    packetNr++;
    bool ok = mqtt.publish(TOPIC, payload);

    Serial.print("[#"); Serial.print(packetNr); Serial.println("]");
    Serial.print("  Payload : "); Serial.println(payload);
    Serial.print("  Groesse : "); Serial.print(strlen(payload)); Serial.println(" Byte");
    Serial.print("  Gesendet: "); Serial.println(ok ? "OK" : "FEHLER");
    Serial.println();

    if (!ok) {
        Serial.println("  Verbindung verloren — reconnect...");
        mqtt.disconnect();
        if (connectMqtt()) {
            Serial.println("  Reconnect OK — sende erneut.");
            mqtt.publish(TOPIC, payload);
        } else {
            Serial.println("  Reconnect fehlgeschlagen.");
        }
    }
}

#endif
