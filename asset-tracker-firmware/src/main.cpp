#include <Arduino.h>
#include <CM_BMA456.h>
#include <CM_BG96.h>
#include <CM_BG96_MQTT.h>
#include "secrets.h"

static const char*    APN       = "iot.1nce.net";
static const char*    BROKER    = "sr-labor.ddns.net";
static const uint16_t MQTT_PORT = 1889;
static const char*    TEAM      = "NullPointerSociety";

static const float         ACCEL_LSB_PER_G  = 16384.0f;
static const unsigned long SEND_INTERVAL_MS = 1000;

CM_BG96      modem;
CM_BG96_MQTT mqtt(modem);
CM_BMA456    imu;

unsigned long lastSend  = 0;
unsigned long unixBase  = 0;
unsigned long bootMs    = 0;
unsigned long pktCount  = 0;
char payload[160];
char topic[64];

// ── Hilfsfunktionen ──────────────────────────────────────────────────────────

void halt(const char* msg) {
  Serial.print("[FEHLER] "); Serial.println(msg);
  Serial.println(">>> Programm gestoppt. Board neu starten. <<<");
  while (true) delay(1000);
}

unsigned long toUnix(const CM_BG96_Time& t) {
  int y = 2000 + t.year, m = t.month, d = t.day;
  y -= (m <= 2);
  long era = (y >= 0 ? y : y - 399) / 400;
  long yoe = y - era * 400;
  long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  long days = era * 146097 + doe - 719468;
  return (unsigned long)days * 86400UL + t.hour * 3600UL + t.minute * 60UL + t.second;
}

unsigned long nowUnix() {
  return unixBase ? unixBase + (millis() - bootMs) / 1000 : millis() / 1000;
}

bool connectMqtt() {
  Serial.print("[MQTT]  Verbinde mit ");
  Serial.print(BROKER); Serial.print(":"); Serial.print(MQTT_PORT);
  Serial.print(" als '"); Serial.print(TEAM); Serial.println("'...");
  if (mqtt.connect(BROKER, MQTT_PORT, modem.getIMEI(), SECRET_MQTT_USER, SECRET_MQTT_PASS)) {
    Serial.println("[MQTT]  Verbunden! Sende Daten...");
    return true;
  }
  Serial.println("[MQTT]  Verbindung fehlgeschlagen.");
  return false;
}

bool publishAxis(const char* axis, float value, unsigned long ts) {
  snprintf(topic,   sizeof(topic),   "%s/sensor/%s", TEAM, axis);
  snprintf(payload, sizeof(payload),
    "{\"user\":\"%s\",\"topic\":\"sensor/%s\",\"value\":%.4f,\"unit\":\"g\",\"timestamp\":%lu}",
    TEAM, axis, value, ts);
  Serial.print("  [PUB] topic  : "); Serial.println(topic);
  Serial.print("  [PUB] payload: "); Serial.println(payload);
  bool ok = mqtt.publish(topic, payload);
  Serial.print("  [PUB] result : "); Serial.println(ok ? "OK" : "FEHLER");
  return ok;
}

// ── Setup ────────────────────────────────────────────────────────────────────

void setup() {
  Serial.begin(115200);
  while (!Serial) { ; }

  Serial.println();
  Serial.println("╔══════════════════════════════════════════════╗");
  Serial.println("║  LocCheck Asset Tracker — NullPointerSociety ║");
  Serial.println("╚══════════════════════════════════════════════╝");

  // BMA456 Accelerometer
  Serial.println("[1/4] BMA456 Beschleunigungssensor...");
  if (!imu.begin()) halt("BMA456 init fehlgeschlagen.");
  Serial.println("[1/4] BMA456 OK");

  // BG96 Modem
  Serial.println("[2/4] BG96 Modem einschalten...");
  if (!modem.powerOn()) halt("BG96 antwortet nicht.");
  Serial.print("[2/4] BG96 OK  |  IMEI: ");
  Serial.println(modem.getIMEI());

  // LTE-M Netzwerk
  Serial.println("[3/4] LTE-M Netzregistrierung...");
  modem.setNetworkMode(CM_BG96_NetMode::LTE_M);
  modem.setAPN(APN);
  if (!modem.waitForRegistration()) halt("Netzregistrierung fehlgeschlagen.");
  Serial.print("[3/4] Netz OK  |  Signal (CSQ): ");
  Serial.print(modem.getSignalQuality());
  Serial.println(" (99=kein Signal, 1-31=gut)");

  // Uhrzeit vom Netz holen
  CM_BG96_Time t;
  if (modem.getTime(t)) {
    unixBase = toUnix(t); bootMs = millis();
    Serial.print("[3/4] Zeit OK  |  UTC: 20");
    Serial.print(t.year); Serial.print("-");
    Serial.print(t.month); Serial.print("-");
    Serial.print(t.day);  Serial.print(" ");
    Serial.print(t.hour); Serial.print(":");
    Serial.print(t.minute); Serial.print(":");
    Serial.println(t.second);
  } else {
    Serial.println("[3/4] Zeit: nicht verfügbar (Millis-Fallback)");
  }

  // IP-Kontext aktivieren
  Serial.println("[4/4] IP-Kontext aktivieren...");
  {
    char buf[128];
    modem.sendAT("AT+QIACT=1", buf, sizeof(buf), 30000);
    delay(500);
    modem.sendAT("AT+QIACT?",  buf, sizeof(buf), 5000);
    if (!strstr(buf, "+QIACT: 1,1,1,")) halt("IP-Kontext fehlgeschlagen.");
    // IP-Adresse aus Antwort extrahieren und anzeigen
    const char* ip = strstr(buf, "1,1,1,\"");
    if (ip) {
      ip += 7;
      char ipStr[32] = {0};
      for (int i = 0; i < 31 && ip[i] && ip[i] != '"'; i++) ipStr[i] = ip[i];
      Serial.print("[4/4] IP-Kontext OK  |  IP: "); Serial.println(ipStr);
    } else {
      Serial.println("[4/4] IP-Kontext OK");
    }
  }

  // MQTT verbinden
  if (!connectMqtt()) halt("MQTT-Broker nicht erreichbar.");

  Serial.println();
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
  Serial.print("  Topic-Prefix : "); Serial.print(TEAM); Serial.println("/sensor/accel_[x|y|z]");
  Serial.print("  Intervall    : "); Serial.print(SEND_INTERVAL_MS); Serial.println(" ms");
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
  Serial.println();
}

// ── Loop ─────────────────────────────────────────────────────────────────────

void loop() {
  unsigned long now = millis();
  if (now - lastSend < SEND_INTERVAL_MS) return;
  lastSend = now;

  int16_t x, y, z;
  if (!imu.read(x, y, z)) {
    Serial.println("[WARN] BMA456 read fehlgeschlagen — überspringe.");
    return;
  }

  float xg = x / ACCEL_LSB_PER_G;
  float yg = y / ACCEL_LSB_PER_G;
  float zg = z / ACCEL_LSB_PER_G;
  unsigned long ts = nowUnix();
  pktCount++;

  Serial.println("─────────────────────────────────────────────");
  Serial.print("[#"); Serial.print(pktCount);
  Serial.print("]  ts="); Serial.print(ts);
  Serial.print("  X="); Serial.print(xg, 4);
  Serial.print("g  Y="); Serial.print(yg, 4);
  Serial.print("g  Z="); Serial.print(zg, 4); Serial.println("g");
  Serial.println("  Sende an Broker...");

  bool ok = publishAxis("accel_x", xg, ts)
          & publishAxis("accel_y", yg, ts)
          & publishAxis("accel_z", zg, ts);

  if (ok) {
    Serial.println("  → Alle 3 Achsen erfolgreich gesendet.");
  } else {
    Serial.println("  → FEHLER beim Senden — starte reconnect...");
    mqtt.disconnect();
    if (connectMqtt()) {
      Serial.println("  Wiederhole Sendung nach reconnect...");
      publishAxis("accel_x", xg, ts);
      publishAxis("accel_y", yg, ts);
      publishAxis("accel_z", zg, ts);
    }
  }
}
