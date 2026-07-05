#include <Arduino.h>
#include <CM_BG96.h>
#include <CM_BG96_MQTT.h>
#include <CM_BMA456.h>
#include "secrets.h"

// ---------- Konfiguration ----------

#define APN          "iot.1nce.net"
#define BROKER       "sr-labor.ddns.net"
#define BROKER_PORT  1889
#define TEAM         "NullPointerSociety"
#define TOPIC        TEAM "/sensor/accel"
#define ACCEL_SCALE  16384.0f   // LSB pro g (BMA456, +-2g Modus)

// ---------- Modus waehlen ----------
//
// Genau EINE der drei Zeilen aktiv lassen, die anderen zwei auskommentieren!
// (Der Compiler bricht unten mit einer Fehlermeldung ab, falls das nicht
// stimmt - dann versehentlich zwei Modi gleichzeitig an oder keiner an.)
//
//   MODE_BATCH  -> mehrere Messungen sammeln, dann als ein Paket per
//                  BG96/LTE-M senden (Standard)
//   MODE_SINGLE -> jede Messung sofort einzeln per BG96/LTE-M senden
//                  (einfacher, aber langsamer)
//   MODE_USB    -> kein BG96/LTE-M, nur "zeit,x,y,z" ueber USB/Serial
//                  ausgeben. Fuer den Fall dass Modem/SIM nicht gehen,
//                  wird von bridge/serial_to_mqtt.py abgeholt.

// #define MODE_BATCH
// #define MODE_SINGLE
#define MODE_USB

#if (defined(MODE_BATCH) + defined(MODE_SINGLE) + defined(MODE_USB)) != 1
#error "Genau einen der drei MODE_... oben aktivieren, nicht mehrere und nicht keinen!"
#endif

#define SAMPLE_INTERVAL_MS  200   // wie oft der Sensor gelesen wird (ms), alle Modi

#ifdef MODE_BATCH
#define SEND_INTERVAL_MS      5000                        // wie oft gesendet wird (ms)
#define TX_BATCH_SIZE         6                            // Samples pro Paket
#define TX_SAMPLE_INTERVAL_MS (SEND_INTERVAL_MS / TX_BATCH_SIZE)

// Achtung: die Bibliothek CM_BG96_MQTT baut den AT-Sendebefehl in einem
// 256-Byte-Puffer (_cmd in CM_BG96_MQTT.h). Ist das JSON groesser, wird es
// dort einfach abgeschnitten, ohne Fehlermeldung -> kaputtes JSON am Broker.
// Deshalb TX_BATCH_SIZE nicht einfach hochsetzen ohne die Payload-Groesse
// neu zu pruefen (aktuell ca. 220-235 Byte bei 6 Samples).
static_assert(TX_BATCH_SIZE <= 6, "Payload wird sonst zu gross fuer den BG96-Sendepuffer (256 Byte)");
#endif

// ---------- globale Objekte ----------

#ifndef MODE_USB
CM_BG96      modem;
CM_BG96_MQTT mqtt(modem);
#endif
CM_BMA456    accel;

// ---------- globaler Zustand ----------

unsigned long lastSampleMs = 0;

#ifndef MODE_USB
unsigned long unixBase = 0;   // Unix-Zeit zum Zeitpunkt der Synchronisation
unsigned long bootMs   = 0;   // millis() zu diesem Zeitpunkt
unsigned long packetNr = 0;
#endif

#ifdef MODE_BATCH
struct Sample { int16_t x, y, z; };
Sample batch[TX_BATCH_SIZE];
uint8_t batchCount = 0;
unsigned long batchT0 = 0;         // Unix-Zeit vom ersten Sample im Paket
unsigned long lastTxSampleMs = 0;
#endif

// ---------- Hilfsfunktionen ----------

void halt(const char* reason) {
    Serial.println();
    Serial.print("FEHLER: ");
    Serial.println(reason);
    Serial.println("Board neu starten, um es erneut zu versuchen.");
    while (true) delay(1000);
}

#ifndef MODE_USB
unsigned long nowUnix() {
    if (unixBase == 0) return millis() / 1000;
    return unixBase + (millis() - bootMs) / 1000;
}
#endif

// snprintf kann auf dem SAMD21 kein %f -> Float von Hand formatieren
void formatFloat(char* buf, size_t len, float val) {
    long whole = (long)val;
    long frac  = (long)(fabsf(val - (float)whole) * 10000.0f + 0.5f);
    if (val < 0.0f && whole == 0)
        snprintf(buf, len, "-0.%04ld", frac);
    else
        snprintf(buf, len, "%ld.%04ld", whole, frac);
}

#ifndef MODE_USB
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
        if (yr == 80) continue;   // Modem hat noch keine Netzzeit

        // Datum -> Unix-Zeitstempel (Tage seit 1970 berechnen)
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
#endif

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

    // Eine Zeile "zeit,x,y,z" pro Messung, genau das Format das
    // bridge/serial_to_mqtt.py erwartet. Der Zeitstempel wird von der
    // Bridge sowieso durch die Laptop-Uhrzeit ersetzt, millis() reicht.
    char sx[12], sy[12], sz[12];
    formatFloat(sx, sizeof(sx), rawX / ACCEL_SCALE);
    formatFloat(sy, sizeof(sy), rawY / ACCEL_SCALE);
    formatFloat(sz, sizeof(sz), rawZ / ACCEL_SCALE);

    Serial.print(millis()); Serial.print(',');
    Serial.print(sx); Serial.print(',');
    Serial.print(sy); Serial.print(',');
    Serial.println(sz);

#elif defined(MODE_BATCH)

    // Nur alle TX_SAMPLE_INTERVAL_MS ein Sample ins Paket uebernehmen,
    // auch wenn der Sensor oefter (SAMPLE_INTERVAL_MS) gelesen wird.
    if (millis() - lastTxSampleMs < TX_SAMPLE_INTERVAL_MS) return;
    lastTxSampleMs = millis();

    if (batchCount == 0) batchT0 = nowUnix();
    batch[batchCount++] = {rawX, rawY, rawZ};
    Serial.print("[sample "); Serial.print(batchCount);
    Serial.print("/"); Serial.print(TX_BATCH_SIZE); Serial.println("]");

    if (batchCount < TX_BATCH_SIZE) return;   // Paket noch nicht voll

    // Kompaktes JSON: ein gemeinsamer Zeitstempel + festes Delta statt
    // eines Zeitstempels pro Sample, Werte als [x,y,z]-Array statt Objekt.
    // Bleibt so auch mit TX_BATCH_SIZE Samples sicher unter 256 Byte:
    // {"user":"...","unit":"g","t0":...,"dt_ms":...,"xyz":[[x,y,z],...]}
    char payload[288];
    int pos = snprintf(payload, sizeof(payload),
        "{\"user\":\"%s\",\"unit\":\"g\",\"t0\":%lu,\"dt_ms\":%d,\"xyz\":[",
        TEAM, batchT0, (int)TX_SAMPLE_INTERVAL_MS);

    for (uint8_t i = 0; i < TX_BATCH_SIZE; i++) {
        char sx[12], sy[12], sz[12];
        formatFloat(sx, sizeof(sx), batch[i].x / ACCEL_SCALE);
        formatFloat(sy, sizeof(sy), batch[i].y / ACCEL_SCALE);
        formatFloat(sz, sizeof(sz), batch[i].z / ACCEL_SCALE);
        pos += snprintf(payload + pos, sizeof(payload) - pos,
            "%s[%s,%s,%s]", i ? "," : "", sx, sy, sz);
    }
    snprintf(payload + pos, sizeof(payload) - pos, "]}");
    batchCount = 0;

#else // MODE_SINGLE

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

#ifndef MODE_USB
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
#endif
}
