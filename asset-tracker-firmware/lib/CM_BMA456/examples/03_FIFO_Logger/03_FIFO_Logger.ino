/*
 * CM_BMA456 Example 03 — FIFO burst logger
 *
 * Configures the BMA456 FIFO with a watermark at 100 samples.
 * When the watermark interrupt fires on INT2 (MKR Zero pin 1), the FIFO is
 * read into a local buffer and the samples are printed over Serial.
 *
 * This is the same pattern used in the LocCheck firmware for recording
 * raw accelerometer data to the BG96 file system.
 *
 * Wiring (MKR Zero):
 *   SDA (pin 11) → BMA456 SDI
 *   SCL (pin 12) → BMA456 SCK
 *   Pin 1        → BMA456 INT2   (FIFO watermark, pull-up enabled)
 *   3.3V         → BMA456 VDD, VDDIO
 *   GND          → BMA456 GND, SDO
 */

#include <CM_BMA456.h>

CM_BMA456 imu;

#define INT2_PIN        1
#define FIFO_WATERMARK  100                    // samples before interrupt fires
#define BUF_SIZE        (FIFO_WATERMARK * 6)   // 6 bytes per bma4_accel sample

volatile bool fifoReady = false;

void fifoISR() {
    fifoReady = true;
}

void setup() {
    Serial.begin(115200);
    while (!Serial);

    pinMode(INT2_PIN, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(INT2_PIN), fifoISR, FALLING);

    if (!imu.begin()) {
        Serial.println("ERROR: BMA456 init failed.");
        while (1);
    }

    // Set up FIFO — watermark interrupt on INT2
    if (!imu.setupFIFO(FIFO_WATERMARK)) {
        Serial.println("ERROR: FIFO setup failed.");
        while (1);
    }

    // Enable accelerometer (disabled in power-save after begin())
    imu.enableAccel(true);

    Serial.println("FIFO logger ready. Waiting for watermark...");
    Serial.println("idx\tx\ty\tz");
}

void loop() {
    if (!fifoReady) return;
    fifoReady = false;

    // Read FIFO into local buffer
    uint8_t buf[BUF_SIZE];
    uint32_t bytesRead = imu.readFIFO(buf, sizeof(buf));
    uint32_t samples   = bytesRead / sizeof(struct bma4_accel);

    // Cast buffer to array of bma4_accel structs for easy access
    const struct bma4_accel *data = (const struct bma4_accel *)buf;

    for (uint32_t i = 0; i < samples; i++) {
        Serial.print(i);          Serial.print("\t");
        Serial.print(data[i].x);  Serial.print("\t");
        Serial.print(data[i].y);  Serial.print("\t");
        Serial.println(data[i].z);
    }
}
