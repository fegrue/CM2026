#include "mode_usb.h"

#ifdef MODE_USB

#include <Arduino.h>
#include "config.h"
#include "util.h"

void modeUsbEmit(int16_t rawX, int16_t rawY, int16_t rawZ) {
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
}

#endif
