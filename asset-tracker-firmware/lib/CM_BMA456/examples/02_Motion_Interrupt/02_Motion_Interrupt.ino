/*
 * CM_BMA456 Example 02 — Motion and High-G interrupts
 *
 * Configures:
 *   - Any-motion (tap/shake) interrupt on INT1 (MKR Zero pin 0)
 *   - High-G (impact / drop detection) interrupt on INT1 (same pin)
 *
 * Both share INT1. The interrupt status register tells which event fired.
 *
 * Wiring (MKR Zero):
 *   SDA (pin 11) → BMA456 SDI
 *   SCL (pin 12) → BMA456 SCK
 *   Pin 0        → BMA456 INT1   (pull-up enabled in sketch)
 *   3.3V         → BMA456 VDD, VDDIO
 *   GND          → BMA456 GND, SDO
 */

#include <CM_BMA456.h>

CM_BMA456 imu;

#define INT1_PIN 0

volatile bool intFired = false;

void motionISR() {
    intFired = true;
}

void setup() {
    Serial.begin(115200);
    while (!Serial);

    pinMode(INT1_PIN, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(INT1_PIN), motionISR, FALLING);

    if (!imu.begin()) {
        Serial.println("ERROR: BMA456 init failed.");
        while (1);
    }

    // Motion: any-motion at 1.5g threshold, instant trigger
    imu.setMotionConfig(
        CM_BMA456_THRESHOLD_MG(1500), 0,   // motion threshold + duration
        0, 0                                // no-motion: disabled
    );

    // High-G: 2g threshold, instant
    imu.setHighGConfig(CM_BMA456_HG_THRESHOLD_MG(2000), 0);

    Serial.println("Waiting for motion or high-G event...");
}

void loop() {
    if (intFired) {
        intFired = false;

        int32_t status = imu.readInterruptStatus();

        if (status & BMA456MM_ANY_MOT_INT) {
            Serial.println(">>> Motion detected!");
        }
        if (status & BMA456MM_NO_MOT_INT) {
            Serial.println(">>> No-motion detected");
        }
        if (status & BMA456MM_HIGH_G_INT) {
            Serial.println(">>> HIGH-G event!");
        }
    }
}
