#include "mode_single.h"

#ifdef MODE_SINGLE

#include <Arduino.h>
#include "config.h"
#include "util.h"
#include "time_sync.h"
#include "mqtt_link.h"

void modeSingleEmit(int16_t rawX, int16_t rawY, int16_t rawZ) {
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

    publishWithRetry(payload);
}

#endif
