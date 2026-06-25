#include <Arduino.h>
#include <CM_BG96.h>
#include <CM_BG96_MQTT.h>
#include <CM_BMA456.h>
#include "secrets.h"

// ─── Konfiguration ────────────────────────────────────────────────────────────

#define APN              "iot.1nce.net"
#define BROKER           "sr-labor.ddns.net"
#define BROKER_PORT      1889
#define TEAM             "NullPointerSociety"
#define TOPIC            TEAM "/sensor/accel"
#define ACCEL_SCALE      16384.0f   // LSB pro g (BMA456, ±2g Modus)

// ─── Modus-Schalter ───────────────────────────────────────────────────────────
// Einzel-Modus:  jede Messung sofort senden (langsam durch LTE-M Round-Trip)
// Batch-Modus:   BATCH_SIZE Messungen sammeln, dann einmal senden
//
//   #define BATCH_MODE auskommentieren → Einzel-Modus
//   #define BATCH_MODE einkommentieren → Batch-Modus
#define BATCH_MODE

#define SAMPLE_INTERVAL_MS  250    // Abstand zwischen Einzelmessungen (beide Modi)
#define BATCH_SIZE          10     // Messungen pro Paket (nur Batch-Modus)

// ─── Objekte ──────────────────────────────────────────────────────────────────

CM_BG96      modem;
CM_BG96_MQTT mqtt(modem);
CM_BMA456    accel;

// ─── Zustand ──────────────────────────────────────────────────────────────────

unsigned long lastSampleMs = 0;
unsigned long unixBase     = 0;   // Unix-Sekunden zum Zeitpunkt der Synchronisation
unsigned long bootMs       = 0;   // millis() bei der Synchronisation
unsigned long packetNr     = 0;

#ifdef BATCH_MODE
struct Sample { unsigned long ts; int16_t x, y, z; };
static Sample batch[BATCH_SIZE];
static uint8_t batchCount = 0;
#endif

// ─── Hilfsfunktionen ─────────────────────────────────────────────────────────

void halt(const char* reason) {
    Serial.println();
    Serial.print("FEHLER: ");
    Serial.println(reason);
    Serial.println("Board neu starten, um es erneut zu versuchen.");
    while (true) delay(1000);
}

unsigned long nowUnix() {
    if (unixBase == 0) return millis() / 1000;
    return unixBase + (millis() - bootMs) / 1000;
}

// SAMD21-Workaround: snprintf unterstützt %f nicht → float manuell formatieren
void formatFloat(char* buf, size_t len, float val) {
    long whole = (long)val;
    long frac  = (long)(fabsf(val - (float)whole) * 10000.0f + 0.5f);
    if (val < 0.0f && whole == 0)
        snprintf(buf, len, "-0.%04ld", frac);
    else
        snprintf(buf, len, "%ld.%04ld", whole, frac);
}

void syncTime() {
    Serial.print("[4/5] Uhrzeit synchronisieren");
    for (int i = 0; i < 8; i++) {
        delay(1500);
        Serial.print(".");

        char buf[64];
        modem.sendAT("AT+CCLK?", buf, sizeof(buf), 2000);
        const char* p = strchr(buf, '"');
        if (!p) continue;

        int yr, mo, dy, hr, mi, sc;
        if (sscanf(p + 1, "%d/%d/%d,%d:%d:%d", &yr, &mo, &dy, &hr, &mi, &sc) != 6) continue;
        if (yr == 80) continue;

        int y = 2000 + yr - (mo <= 2 ? 1 : 0);
        long era = (y >= 0 ? y : y - 399) / 400;
        long yoe = y - era * 400;
        long doy = (153 * (mo + (mo > 2 ? -3 : 9)) + 2) / 5 + dy - 1;
        long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
        unixBase = (unsigned long)(era * 146097L + doe - 719468L) * 86400UL
                 + (unsigned long)(hr * 3600 + mi * 60 + sc);
        bootMs = millis();

        Serial.print(" OK  (20");
        Serial.print(yr); Serial.print("-");
        if (mo < 10) Serial.print("0"); Serial.print(mo); Serial.print("-");
        if (dy < 10) Serial.print("0"); Serial.print(dy);
        Serial.print("  Unix: "); Serial.print(unixBase);
        Serial.println(")");
        return;
    }
    Serial.println(" WARNUNG: keine Netzzeit erhalten!");
}

bool connectMqtt() {
    return mqtt.connect(BROKER, BROKER_PORT, modem.getIMEI(),
                        SECRET_MQTT_USER, SECRET_MQTT_PASS);
}

// ─── Setup ───────────────────────────────────────────────────────────────────

void setup() {
    Serial.begin(115200);
    while (!Serial);

    Serial.println();
    Serial.println("================================");
    Serial.println("  NullPointerSociety");
    Serial.println("  LocCheck Asset Tracker");
#ifdef BATCH_MODE
    Serial.print  ("  Modus    : Batch (");
    Serial.print(BATCH_SIZE); Serial.println(" Samples/Paket)");
#else
    Serial.println("  Modus    : Einzel");
#endif
    Serial.println("================================");
    Serial.println();

    Serial.println("[1/5] Beschleunigungssensor (BMA456)...");
    if (!accel.begin()) halt("BMA456 nicht erreichbar.");
    Serial.println("      OK");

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
    Serial.println("────────────────────────────────");
    Serial.print  ("  Topic    : "); Serial.println(TOPIC);
    Serial.print  ("  Intervall: "); Serial.print(SAMPLE_INTERVAL_MS); Serial.println(" ms");
#ifdef BATCH_MODE
    Serial.print  ("  Batch    : "); Serial.print(BATCH_SIZE); Serial.println(" Samples");
#endif
    Serial.println("────────────────────────────────");
    Serial.println();
}

// ─── Loop ────────────────────────────────────────────────────────────────────

void loop() {
    if (millis() - lastSampleMs < SAMPLE_INTERVAL_MS) return;
    lastSampleMs = millis();

    int16_t rawX, rawY, rawZ;
    if (!accel.read(rawX, rawY, rawZ)) {
        Serial.println("[WARN] Sensor-Lesefehler — überspringe.");
        return;
    }

#ifdef BATCH_MODE

    // Sample in Puffer speichern
    batch[batchCount++] = {nowUnix(), rawX, rawY, rawZ};
    Serial.print("[sample "); Serial.print(batchCount);
    Serial.print("/"); Serial.print(BATCH_SIZE); Serial.println("]");

    if (batchCount < BATCH_SIZE) return;    // Puffer noch nicht voll

    // Batch-JSON bauen: {"user":"...","unit":"g","samples":[{"t":...,"x":...},…]}
    char payload[640];
    int pos = snprintf(payload, sizeof(payload),
        "{\"user\":\"%s\",\"unit\":\"g\",\"samples\":[", TEAM);

    for (uint8_t i = 0; i < BATCH_SIZE; i++) {
        char sx[12], sy[12], sz[12];
        formatFloat(sx, sizeof(sx), batch[i].x / ACCEL_SCALE);
        formatFloat(sy, sizeof(sy), batch[i].y / ACCEL_SCALE);
        formatFloat(sz, sizeof(sz), batch[i].z / ACCEL_SCALE);
        pos += snprintf(payload + pos, sizeof(payload) - pos,
            "%s{\"t\":%lu,\"x\":%s,\"y\":%s,\"z\":%s}",
            i ? "," : "", batch[i].ts, sx, sy, sz);
    }
    snprintf(payload + pos, sizeof(payload) - pos, "]}");
    batchCount = 0;

#else

    float ax = rawX / ACCEL_SCALE;
    float ay = rawY / ACCEL_SCALE;
    float az = rawZ / ACCEL_SCALE;
    char sx[12], sy[12], sz[12];
    formatFloat(sx, sizeof(sx), ax);
    formatFloat(sy, sizeof(sy), ay);
    formatFloat(sz, sizeof(sz), az);
    char payload[256];
    snprintf(payload, sizeof(payload),
        "{"
            "\"user\":\"%s\","
            "\"accel_x\":%s,"
            "\"accel_y\":%s,"
            "\"accel_z\":%s,"
            "\"unit\":\"g\","
            "\"timestamp\":%lu"
        "}",
        TEAM, sx, sy, sz, nowUnix());

#endif

    packetNr++;
    bool ok = mqtt.publish(TOPIC, payload);

    Serial.print("[#"); Serial.print(packetNr); Serial.println("]");
    Serial.print("  Payload : "); Serial.println(payload);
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
