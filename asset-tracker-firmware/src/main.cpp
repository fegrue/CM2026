#include <Arduino.h>
#include <CM_BG96.h>
#include <CM_BG96_MQTT.h>
#include <CM_BMA456.h>
#include "config.h"
#include "mode_select.h"
#include "globals.h"
#include "util.h"
#include "time_sync.h"
#include "mqtt_link.h"
#include "mode_usb.h"
#include "mode_single.h"
#include "mode_batch.h"

// ---------- Setup ----------

void setup() {
    Serial.begin(115200);
    while (!Serial);

    Serial.println();
    Serial.println("================================");
    Serial.println("  NullPointerSociety");
    Serial.println("  LocCheck Asset Tracker");
#ifdef MODE_USB
    Serial.println("  Modus    : USB/Serial (kein BG96)");
#elif defined(MODE_BATCH)
    Serial.print  ("  Modus    : Batch (");
    Serial.print(TX_BATCH_SIZE); Serial.println(" Samples/Paket)");
#else
    Serial.println("  Modus    : Einzel");
#endif
    Serial.println("================================");
    Serial.println();

    Serial.println("[1/5] Beschleunigungssensor (BMA456)...");
    if (!accel.begin()) halt("BMA456 nicht erreichbar.");
    Serial.println("      OK");

#ifdef MODE_USB
    Serial.println();
    Serial.println("USB/Serial-Modus aktiv: kein Modem, keine Netzverbindung.");
    Serial.println("Ausgabe: millis(),x,y,z ueber Serial");
    Serial.println("Abholen mit: bridge/serial_to_mqtt.py");
    Serial.println();
#else
    Serial.println("[2/5] Modem einschalten (BG96)...");
    if (!modem.powerOn()) halt("BG96 antwortet nicht — Verkabelung prüfen.");
    Serial.print("      OK  (IMEI: "); Serial.print(modem.getIMEI()); Serial.println(")");

    Serial.println("[3/5] LTE-M Netzwerk aufbauen...");
    modem.setNetworkMode(CM_BG96_NetMode::LTE_M);
    modem.setAPN(APN);
    if (!modem.waitForRegistration()) halt("Netzregistrierung fehlgeschlagen — SIM prüfen.");
    Serial.print("      OK  (Signal CSQ: "); Serial.print(modem.getSignalQuality()); Serial.println(")");

    syncTime();

    Serial.println("[5/5] MQTT-Broker verbinden...");
    if (!modem.activateContext()) halt("IP-Kontext fehlgeschlagen.");
    if (!connectMqtt()) halt("MQTT-Verbindung fehlgeschlagen.");
    Serial.print("      OK  ("); Serial.print(BROKER); Serial.print(":"); Serial.print(BROKER_PORT); Serial.println(")");

    Serial.println();
    Serial.print("Topic    : "); Serial.println(TOPIC);
    Serial.print("Intervall: "); Serial.print(SAMPLE_INTERVAL_MS); Serial.println(" ms");
#ifdef MODE_BATCH
    Serial.print("Sendetakt: alle "); Serial.print(SEND_INTERVAL_MS);
    Serial.print("ms, "); Serial.print(TX_BATCH_SIZE); Serial.println(" Samples/Paket");
#endif
    Serial.println();
#endif
}

// ---------- Loop ----------

void loop() {
    if (millis() - lastSampleMs < SAMPLE_INTERVAL_MS) return;
    lastSampleMs = millis();

    int16_t rawX, rawY, rawZ;
    if (!accel.read(rawX, rawY, rawZ)) {
#ifndef MODE_USB
        Serial.println("[WARN] Sensor-Lesefehler — überspringe.");
#endif
        return;
    }

#ifdef MODE_USB
    modeUsbEmit(rawX, rawY, rawZ);
#elif defined(MODE_BATCH)
    modeBatchEmit(rawX, rawY, rawZ);
#else
    modeSingleEmit(rawX, rawY, rawZ);
#endif
}
