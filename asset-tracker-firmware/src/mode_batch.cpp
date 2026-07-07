#include "mode_batch.h"

#ifdef MODE_BATCH

#include <Arduino.h>
#include "config.h"
#include "util.h"
#include "time_sync.h"
#include "mqtt_link.h"
#include "globals.h"

void modeBatchEmit(int16_t rawX, int16_t rawY, int16_t rawZ) {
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

    publishWithRetry(payload);
}

#endif
