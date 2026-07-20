/*
 * TEMPORÄR: Carrera-Logger (Batterie -> RAM-Puffer -> USB-Dump)
 *
 * Workflow:
 *   1. USB ab, Board laeuft auf Batterie -> puffert laufend die letzten ~60s.
 *   2. Auf der Bahn fahren.
 *   3. Danach USB anstecken + Serial Monitor (oder cat) -> CSV-Dump der letzten ~60s.
 *
 * Wiederherstellen danach:  git checkout -- src/main.cpp
 */

#include <Arduino.h>
#include <CM_BMA456.h>

static const unsigned long SAMPLE_INTERVAL_MS = 20;   // 50 Hz
static const float ACCEL_LSB_PER_G = 8192.0f;         // 4G-Bereich

static const int N = 3000;          // 3000 * 6 Byte = 18 KB  -> ~60s bei 50Hz
int16_t buf[N][3];                  // Ringpuffer (x,y,z roh)
long head = 0;                      // naechste Schreibposition
long total = 0;                     // insgesamt aufgenommene Samples
bool dumped = false;

CM_BMA456 imu;
unsigned long lastSample = 0;

void dumpBuffer() {
  long valid = (total < N) ? total : N;
  long start = (total < N) ? 0 : head;   // aeltestes Sample

  Serial.println("rel_ms,x_g,y_g,z_g");
  for (long i = 0; i < valid; i++) {
    long idx = (start + i) % N;
    Serial.print(i * SAMPLE_INTERVAL_MS);            Serial.print(',');
    Serial.print(buf[idx][0] / ACCEL_LSB_PER_G, 4);  Serial.print(',');
    Serial.print(buf[idx][1] / ACCEL_LSB_PER_G, 4);  Serial.print(',');
    Serial.println(buf[idx][2] / ACCEL_LSB_PER_G, 4);
  }
  Serial.print("# Dump fertig, Samples="); Serial.println(valid);
}

void setup() {
  Serial.begin(115200);            // KEIN while(!Serial): laeuft auch ohne USB
  imu.begin();                     // Sensor starten (Batteriebetrieb)
}

void loop() {
  unsigned long now = millis();

  // 1) laufend aufnehmen (Ringpuffer)
  if (now - lastSample >= SAMPLE_INTERVAL_MS) {
    lastSample = now;
    int16_t x, y, z;
    if (imu.read(x, y, z)) {
      buf[head][0] = x; buf[head][1] = y; buf[head][2] = z;
      head = (head + 1) % N;
      total++;
    }
  }

  // 2) sobald USB/Serial verbunden: einmal dumpen
  if (Serial) {
    if (!dumped) { dumpBuffer(); dumped = true; }
  } else {
    dumped = false;                // beim naechsten Anstecken wieder dumpen
  }
}
