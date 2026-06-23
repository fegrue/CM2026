# CM_BMA456

Arduino library for the **Bosch BMA456MM** accelerometer (motion module variant).  
Target board: **Arduino MKR Zero** (ATSAMD21), I²C on the default `Wire` bus.

The Bosch BMA456 SensorAPI is bundled inside this library — no separate download needed.

---

## Wiring (MKR Zero → BMA456)

| MKR Zero Pin | BMA456 Pin | Purpose     |
|--------------|-----------|-------------|
| VCC (3.3 V)  | VDD, VDDIO | Power      |
| GND          | GND        | Ground      |
| SDA (Pin 11) | SDI        | I²C Data    |
| SCL (Pin 12) | SCK        | I²C Clock   |
| Pin 0        | INT1       | Motion / High-G interrupt |
| Pin 1        | INT2       | FIFO watermark interrupt  |

SDO → GND selects I²C address `0x18` (primary, default in this library).

---

## Quick Start

```cpp
#include <CM_BMA456.h>

CM_BMA456 imu;

void setup() {
    Serial.begin(115200);
    imu.setDebugStream(&Serial); // optional — shows init status
    if (!imu.begin()) {
        Serial.println("BMA456 init failed!");
        while (1);
    }
    Serial.println("BMA456 ready");
}

void loop() {
    int16_t x, y, z;
    if (imu.read(x, y, z)) {
        Serial.print(x); Serial.print("\t");
        Serial.print(y); Serial.print("\t");
        Serial.println(z);
    }
    delay(100);
}
```

Raw values are in sensor LSB. To convert to g, divide by the full-scale divisor for your range:

| Range setting | Divisor | Example |
|---|---|---|
| `G2`  | 16384 | `float x_g = x / 16384.0f;` |
| `G4`  | 8192  | `float x_g = x / 8192.0f;` |
| `G8`  | 4096  | `float x_g = x / 4096.0f;` |
| `G16` | 2048  | `float x_g = x / 2048.0f;` |

---

## API Reference

### Lifecycle

| Method | Description |
|--------|-------------|
| `bool begin()` | Init with defaults: 4G, 100 Hz, AVG4, CIC_AVG |
| `bool begin(Range, ODR, Bandwidth, PerfMode)` | Init with explicit settings |

### Accelerometer

| Method | Description |
|--------|-------------|
| `bool read(int16_t &x, int16_t &y, int16_t &z)` | Read raw X/Y/Z values |
| `bool enableAccel(bool)` | Enable / disable accelerometer |

### Power

| Method | Description |
|--------|-------------|
| `bool enableAdvancedPowerSave(bool)` | Low-power idle between samples |
| `bool setupAutoLowPower(...)` | Auto-switch to low-power on no-motion / timeout |

### FIFO

| Method | Description |
|--------|-------------|
| `bool setupFIFO(uint16_t watermark, bool fifoFull)` | Configure FIFO + INT2 |
| `uint32_t readFIFO(uint8_t *buf, uint32_t bufSize)` | Read FIFO into caller buffer |
| `void flushFIFO()` | Clear FIFO |
| `uint16_t fifoLength()` | Bytes currently in FIFO |

Each FIFO sample is a `bma4_accel` struct (6 bytes, `int16_t x, y, z`). Cast the buffer:
```cpp
struct bma4_accel *samples = (struct bma4_accel *)buf;
```

### Interrupts

| Method | Description |
|--------|-------------|
| `bool setMotionConfig(moThresh, moDurMs, noMoThresh, noMoDurMs)` | Motion/no-motion on INT1. Pass (0,0,0,0) to disable. |
| `bool setHighGConfig(threshold, durationMs)` | High-G on INT1. Pass (0,0) to disable. |
| `int32_t readInterruptStatus()` | Bitmask: `BMA456MM_ANY_MOT_INT`, `BMA456MM_HIGH_G_INT`, `BMA4_FIFO_WM_INT`, etc. |

Use the conversion macros for readable threshold/duration values:
```cpp
// Set motion at 1.5g threshold, 0 ms minimum duration
imu.setMotionConfig(CM_BMA456_THRESHOLD_MG(1500), 0, 0, 0);
// Set high-G at 2g, instant
imu.setHighGConfig(CM_BMA456_HG_THRESHOLD_MG(2000), 0);
```

### Debug

```cpp
imu.setDebugStream(&Serial); // call before begin()
```

---

## Examples

| Sketch | Description |
|--------|-------------|
| `01_Basic_ReadXYZ` | Read X/Y/Z and print every 100 ms |
| `02_Motion_Interrupt` | Motion and high-G interrupt with ISR |
| `03_FIFO_Logger` | Record FIFO bursts triggered by watermark interrupt |

---

## Common Pitfalls

- **Black screen / init fails**: Check wiring, confirm SDO is pulled to GND for address `0x18`.
- **Interrupt not firing**: Confirm `pinMode(pin, INPUT_PULLUP)` before calling `attachInterrupt`.
- **FIFO always empty**: Call `enableAccel(true)` after `setupFIFO()` — the accelerometer is disabled in power-save mode by default after `begin()`.
- **Garbage values**: `read()` can return stale data if called faster than the ODR. At 100 Hz one new sample every 10 ms.

---

## License

Library wrapper: MIT.  
Bosch BMA456 SensorAPI (`src/bosch/`): BSD-3-Clause (see `src/bosch/LICENSE`).
