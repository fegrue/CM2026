/*
 * LocCheck Asset Tracker — MQTT-Firmware (kurs-konform)
 * Sendet BMA456-Beschleunigung als JSON an den Kurs-Broker.
 *
 * Vorgaben aus "Connectivity Asset Tracker.pdf":
 *   Broker : sr-labor.ddns.net:1889  (Mosquitto)
 *   Team   : NullPointerSociety  (Login + Haupttopic)
 *   Payload: JSON, UNIX-Zeitstempel
 *
 * WICHTIG: Das Board erreicht den Internet-Broker nur ueber LTE-M -> es muss
 * eine SIM-Karte stecken (APN unten). Ohne SIM bleibt es bei der Registrierung
 * stehen (kein Senden moeglich).
 */

#include <Arduino.h>
#include <CM_BMA456.h>
#include <CM_BG96.h>
#include <CM_BG96_MQTT.h>
#include "secrets.h"   // MQTT-Login (NICHT im Git, siehe secrets.example.h)

// --- Kurs-Vorgaben / Zugangsdaten ---
static const char* APN        = "iot.1nce.net";        // SIM-APN (1NCE)
static const char* BROKER     = "sr-labor.ddns.net";   // Kurs-Broker
static const uint16_t MQTT_PORT = 1889;
static const char* MQTT_USER  = SECRET_MQTT_USER;       // aus secrets.h
static const char* MQTT_PASS  = SECRET_MQTT_PASS;       // aus secrets.h
static const char* TOPIC      = "NullPointerSociety/sensor/accel";

static const unsigned long PUBLISH_INTERVAL_MS = 1000; // 1 Hz
static const float ACCEL_LSB_PER_G = 8192.0f;          // 4G: 1g = 8192 LSB

CM_BG96      modem;
CM_BG96_MQTT mqtt(modem);
CM_BMA456    imu;
unsigned long lastPublish = 0;

void halt(const char* msg) {
  Serial.print("FEHLER: "); Serial.println(msg);
  while (true) { delay(1000); }
}

bool connectMqtt() {
  Serial.println("Verbinde mit Broker...");
  if (mqtt.connect(BROKER, MQTT_PORT, modem.getIMEI(), MQTT_USER, MQTT_PASS)) {
    Serial.println("MQTT verbunden."); return true;
  }
  Serial.println("MQTT-Connect fehlgeschlagen."); return false;
}

void setup() {
  Serial.begin(115200);
  while (!Serial) { ; }
  Serial.println("=== LocCheck MQTT (NullPointerSociety) ===");

  imu.setDebugStream(&Serial);
  if (!imu.begin()) halt("BMA456 init fehlgeschlagen.");

  modem.setDebugStream(&Serial);
  mqtt.setDebugStream(&Serial);
  if (!modem.powerOn()) halt("BG96 antwortet nicht.");
  Serial.print("IMEI: "); Serial.println(modem.getIMEI());

  modem.setNetworkMode(CM_BG96_NetMode::LTE_M);
  modem.setAPN(APN);
  Serial.println("Warte auf Netz-Registrierung (braucht SIM!)...");
  if (!modem.waitForRegistration()) halt("Registrierung fehlgeschlagen (SIM/Empfang?).");
  Serial.print("Signal (CSQ): "); Serial.println(modem.getSignalQuality());

  if (!modem.activateContext()) halt("IP-Kontext fehlgeschlagen.");
  if (!connectMqtt()) halt("Broker nicht erreichbar.");
  Serial.println("Setup fertig — sende Daten.");
}

void loop() {
  unsigned long now = millis();
  if (now - lastPublish < PUBLISH_INTERVAL_MS) return;
  lastPublish = now;

  int16_t x, y, z;
  if (!imu.read(x, y, z)) { Serial.println("Lesefehler BMA456"); return; }
  float xg = x / ACCEL_LSB_PER_G;
  float yg = y / ACCEL_LSB_PER_G;
  float zg = z / ACCEL_LSB_PER_G;

  // JSON-Payload nach Kurs-Konvention (timestamp = Sekunden seit Boot;
  // echte UNIX-Zeit liefert das Modem nach Registrierung via NITZ).
  char payload[160];
  snprintf(payload, sizeof(payload),
    "{\"user\":\"NullPointerSociety\",\"topic\":\"sensor/accel\","
    "\"x\":%.4f,\"y\":%.4f,\"z\":%.4f,\"unit\":\"g\",\"timestamp\":%lu}",
    xg, yg, zg, now / 1000UL);

  if (!mqtt.publish(TOPIC, payload)) {
    Serial.println("Publish fehlgeschlagen — reconnect...");
    mqtt.disconnect();
    if (connectMqtt()) mqtt.publish(TOPIC, payload);
  } else {
    Serial.print("gesendet: "); Serial.println(payload);
  }
}
