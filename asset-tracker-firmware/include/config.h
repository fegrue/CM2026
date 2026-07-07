#pragma once

// ---------- Konfiguration ----------

#define APN          "iot.1nce.net"
#define BROKER       "sr-labor.ddns.net"
#define BROKER_PORT  1889
#define TEAM         "NullPointerSociety"
#define TOPIC        TEAM "/sensor/accel"
#define ACCEL_SCALE  16384.0f   // LSB pro g (BMA456, +-2g Modus)

#define SAMPLE_INTERVAL_MS  200   // wie oft der Sensor gelesen wird (ms), alle Modi
