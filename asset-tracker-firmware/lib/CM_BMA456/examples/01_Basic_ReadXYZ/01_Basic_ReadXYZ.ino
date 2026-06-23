/*
 * CM_BMA456 Example 01 — Basic accelerometer read
 *
 * Reads X/Y/Z acceleration every 100 ms and prints raw values + g-converted values.
 *
 * Wiring (MKR Zero):
 *   SDA (pin 11) → BMA456 SDI
 *   SCL (pin 12) → BMA456 SCK
 *   3.3V         → BMA456 VDD, VDDIO
 *   GND          → BMA456 GND, SDO
 */

#include <CM_BMA456.h>

CM_BMA456 imu;

void setup() {
    Serial.begin(115200);
    while (!Serial); // wait for USB serial

    imu.setDebugStream(&Serial); // show init messages

    if (!imu.begin()) {
        Serial.println("ERROR: BMA456 init failed. Check wiring.");
        while (1);
    }

    Serial.println("BMA456 ready. Reading at 100 Hz...");
    Serial.println("X_raw\tY_raw\tZ_raw\tX_g\tY_g\tZ_g");
}

void loop() {
    int16_t x, y, z;

    if (imu.read(x, y, z)) {
        // Convert to g: default range is G4, divisor = 8192
        float xg = x / 8192.0f;
        float yg = y / 8192.0f;
        float zg = z / 8192.0f;

        Serial.print(x);   Serial.print("\t");
        Serial.print(y);   Serial.print("\t");
        Serial.print(z);   Serial.print("\t");
        Serial.print(xg, 3); Serial.print("\t");
        Serial.print(yg, 3); Serial.print("\t");
        Serial.println(zg, 3);
    } else {
        Serial.println("Read error");
    }

    delay(100);
}
