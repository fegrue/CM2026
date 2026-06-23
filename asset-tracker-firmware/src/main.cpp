/*
 * LocCheck Asset Tracker — Firmware
 * Liest den BMA456-Beschleunigungssensor und schickt die Rohdaten (X/Y/Z in g)
 * periodisch per MQTT über das BG96-Mobilfunkmodem an einen Broker.
 *
 * Board: Arduino MKR Zero (ATSAMD21)
 * Ablauf:
 *   setup() : Sensor + Modem hochfahren -> ins Netz -> MQTT verbinden (einmalig)
 *   loop()  : alle PUBLISH_INTERVAL_MS eine Messung lesen und publishen
 */

#include <Arduino.h>
#include <CM_BMA456.h>
#include <CM_BG96.h>
#include <CM_BG96_MQTT.h>

// ============================================================================
//  >>> HIER DEINE WERTE EINTRAGEN <<<
// ============================================================================
static const char* APN        = "iot.1nce.net";        // APN deiner SIM-Karte
static const char* BROKER     = "broker.example.com";  // MQTT-Broker (Host/IP)
static const uint16_t MQTT_PORT = 1883;                 // MQTT-Port (meist 1883)
static const char* MQTT_USER  = nullptr;               // Benutzer, oder nullptr (anonym)
static const char* MQTT_PASS  = nullptr;               // Passwort, oder nullptr
static const char* TOPIC      = "loccheck/accel";      // Topic zum Senden

static const unsigned long PUBLISH_INTERVAL_MS = 1000; // Sende-Intervall (1 s)
// ============================================================================

// BMA456: Standard-Bereich ist 4G -> 16384 LSB pro g (siehe CM_BMA456.h)
static const float ACCEL_LSB_PER_G = 16384.0f;

CM_BG96      modem;
CM_BG96_MQTT mqtt(modem);
CM_BMA456    imu;

unsigned long lastPublish = 0;

// Bei einem nicht behebbaren Fehler: Meldung ausgeben und anhalten.
void halt(const char* msg) {
  Serial.print("FEHLER: ");
  Serial.println(msg);
  while (true) { delay(1000); }
}

// Stellt die MQTT-Verbindung (neu) her. true = verbunden.
bool connectMqtt() {
  Serial.println("Verbinde mit MQTT-Broker...");
  if (mqtt.connect(BROKER, MQTT_PORT, modem.getIMEI(), MQTT_USER, MQTT_PASS)) {
    Serial.println("MQTT verbunden.");
    return true;
  }
  Serial.println("MQTT-Verbindung fehlgeschlagen.");
  return false;
}

void setup() {
  Serial.begin(115200);
  while (!Serial) { ; }
  Serial.println("=== LocCheck Asset Tracker startet ===");

  // 1) Sensor
  imu.setDebugStream(&Serial);
  if (!imu.begin()) {
    halt("BMA456 konnte nicht initialisiert werden (Verkabelung pruefen).");
  }
  Serial.println("BMA456 bereit.");

  // 2) Modem hochfahren
  modem.setDebugStream(&Serial);
  mqtt.setDebugStream(&Serial);
  if (!modem.powerOn()) {
    halt("BG96 antwortet nicht.");
  }
  Serial.print("IMEI: ");
  Serial.println(modem.getIMEI());

  // 3) Ins Mobilfunknetz
  modem.setNetworkMode(CM_BG96_NetMode::LTE_M);   // LTE-M (Neustart ~8 s)
  modem.setAPN(APN);
  Serial.println("Warte auf Netz-Registrierung (bis zu 3 Min)...");
  if (!modem.waitForRegistration()) {
    halt("Netz-Registrierung fehlgeschlagen (SIM/Empfang pruefen).");
  }
  Serial.print("Signalqualitaet (CSQ): ");
  Serial.println(modem.getSignalQuality());

  // 4) IP-Kontext + MQTT
  if (!modem.activateContext()) {
    halt("IP-Kontext konnte nicht aktiviert werden.");
  }
  if (!connectMqtt()) {
    halt("Konnte nicht mit dem Broker verbinden.");
  }

  Serial.println("Setup fertig. Sende jetzt Sensordaten...");
}

void loop() {
  unsigned long now = millis();
  if (now - lastPublish < PUBLISH_INTERVAL_MS) {
    return;
  }
  lastPublish = now;

  // Beschleunigung lesen
  int16_t x, y, z;
  if (!imu.read(x, y, z)) {
    Serial.println("Lesefehler vom BMA456.");
    return;
  }

  // In g umrechnen
  float xg = x / ACCEL_LSB_PER_G;
  float yg = y / ACCEL_LSB_PER_G;
  float zg = z / ACCEL_LSB_PER_G;

  // Payload als CSV bauen:  zeit_ms,x,y,z
  char payload[64];
  snprintf(payload, sizeof(payload), "%lu,%.3f,%.3f,%.3f", now, xg, yg, zg);

  // Senden — bei Fehler einmal neu verbinden und erneut versuchen
  if (!mqtt.publish(TOPIC, payload)) {
    Serial.println("Publish fehlgeschlagen — versuche reconnect...");
    mqtt.disconnect();
    if (connectMqtt()) {
      mqtt.publish(TOPIC, payload);
    }
  } else {
    Serial.print("gesendet: ");
    Serial.println(payload);
  }
}
