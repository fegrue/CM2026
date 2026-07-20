/*
 * CM_BMA456 — Arduino library for the Bosch BMA456 accelerometer
 * Target: Arduino MKR Zero (ATSAMD21), I2C on Wire
 *
 * Drop lib/CM_BMA456/ into your project's lib/ folder, then:
 *   #include <CM_BMA456.h>
 *   CM_BMA456 imu;
 */

#pragma once
#include <Arduino.h>
#include <Wire.h>
#include "bosch/bma4_defs.h"
#include "bosch/bma456mm.h"

// Convenience macros: convert human-friendly units to BMA456 register values
#define CM_BMA456_THRESHOLD_MG(mg)      ((uint16_t)((mg) * 2048u / 1000u))
#define CM_BMA456_DURATION_MS(ms)       ((uint16_t)((ms) / 20u))
#define CM_BMA456_HG_THRESHOLD_MG(mg)  CM_BMA456_THRESHOLD_MG(mg)
#define CM_BMA456_HG_DURATION_MS(ms)   ((uint16_t)((ms) / 5u))

class CM_BMA456 {
public:

    // -------------------------------------------------------------------------
    // Enumerations (wrapping Bosch constants with friendly names)
    // -------------------------------------------------------------------------

    enum Range {
        G2  = BMA4_ACCEL_RANGE_2G,
        G4  = BMA4_ACCEL_RANGE_4G,
        G8  = BMA4_ACCEL_RANGE_8G,
        G16 = BMA4_ACCEL_RANGE_16G
    };

    enum ODR {
        ODR_0_78HZ  = BMA4_OUTPUT_DATA_RATE_0_78HZ,
        ODR_1_5HZ   = BMA4_OUTPUT_DATA_RATE_1_56HZ,
        ODR_3_1HZ   = BMA4_OUTPUT_DATA_RATE_3_12HZ,
        ODR_6_25HZ  = BMA4_OUTPUT_DATA_RATE_6_25HZ,
        ODR_12_5HZ  = BMA4_OUTPUT_DATA_RATE_12_5HZ,
        ODR_25HZ    = BMA4_OUTPUT_DATA_RATE_25HZ,
        ODR_50HZ    = BMA4_OUTPUT_DATA_RATE_50HZ,
        ODR_100HZ   = BMA4_OUTPUT_DATA_RATE_100HZ,
        ODR_200HZ   = BMA4_OUTPUT_DATA_RATE_200HZ,
        ODR_400HZ   = BMA4_OUTPUT_DATA_RATE_400HZ,
        ODR_800HZ   = BMA4_OUTPUT_DATA_RATE_800HZ,
        ODR_1600HZ  = BMA4_OUTPUT_DATA_RATE_1600HZ
    };

    enum Bandwidth {
        AVG1  = BMA4_ACCEL_OSR4_AVG1,
        AVG2  = BMA4_ACCEL_OSR2_AVG2,
        AVG4  = BMA4_ACCEL_NORMAL_AVG4,
        AVG8  = BMA4_ACCEL_CIC_AVG8,
        AVG16 = BMA4_ACCEL_RES_AVG16,
        AVG32 = BMA4_ACCEL_RES_AVG32,
        AVG64 = BMA4_ACCEL_RES_AVG64,
        AVG128= BMA4_ACCEL_RES_AVG128
    };

    enum PerfMode {
        CIC_AVERAGING  = BMA4_CIC_AVG_MODE,
        CONTINUOUS_MODE= BMA4_CONTINUOUS_MODE
    };

    CM_BMA456() : _debug(nullptr) {}

    // -------------------------------------------------------------------------
    // Lifecycle
    // -------------------------------------------------------------------------

    /** Initialise with defaults: 4G range, 100 Hz ODR, AVG4 bandwidth, CIC_AVG mode.
     *  @return true on success */
    bool begin(void);

    /** Initialise with explicit settings.
     *  @return true on success */
    bool begin(Range range, ODR odr, Bandwidth bw, PerfMode mode);

    // -------------------------------------------------------------------------
    // Acceleration read
    // -------------------------------------------------------------------------

    /** Read raw accelerometer values (16-bit signed, in sensor LSB units).
     *  Divide by (32768 >> range) to get values in g.
     *  Example for G4: x_g = x / (32768 >> 1) = x / 16384
     *  @return true on success */
    bool read(int16_t &x, int16_t &y, int16_t &z);

    // -------------------------------------------------------------------------
    // Power control
    // -------------------------------------------------------------------------

    /** Enable or disable the accelerometer hardware. */
    bool enableAccel(bool enable);

    /** Enable/disable advanced power save mode (low-power idle between samples). */
    bool enableAdvancedPowerSave(bool enable);

    /** Configure and enable/disable automatic low-power mode.
     *  @param enable        activate auto-low-power feature
     *  @param noMotion      trigger low-power on no-motion detected
     *  @param timeoutEn     trigger low-power after timeout
     *  @param timeoutDur    timeout duration (value × 20 ms)
     *  @param lp_odr        ODR in low-power state (0 = 25/16 Hz)
     *  @param pwr_mgt       use default Titan core ODR in low-power state */
    bool setupAutoLowPower(bool enable, bool noMotion, bool timeoutEn,
                           uint16_t timeoutDur, uint8_t lp_odr, bool pwr_mgt);

    // -------------------------------------------------------------------------
    // FIFO
    // -------------------------------------------------------------------------

    /** Configure FIFO with accelerometer + header + sensortime frames.
     *  Watermark interrupt → INT2. FIFO-full interrupt → INT2 (optional).
     *  @param watermark  sample count at which the watermark interrupt fires
     *  @param fifoFull   also fire on FIFO full event
     *  @return true on success */
    bool setupFIFO(uint16_t watermark, bool fifoFull = false);

    /** Read FIFO into caller-provided byte buffer.
     *  Each sample is sizeof(bma4_accel) bytes (6 bytes: int16 x, y, z).
     *  @param buf      caller-owned buffer to fill
     *  @param bufSize  size of buf in bytes
     *  @return number of bytes written (samples * sizeof(bma4_accel)) */
    uint32_t readFIFO(uint8_t *buf, uint32_t bufSize);

    /** Flush the FIFO (discard all pending data). */
    void flushFIFO(void);

    /** Return the number of bytes currently in the FIFO. */
    uint16_t fifoLength(void);

    // -------------------------------------------------------------------------
    // Interrupts — motion/no-motion (INT1)
    // -------------------------------------------------------------------------

    /** Configure any-motion and no-motion interrupts on INT1.
     *  Pass (0, 0, 0, 0) to disable both.
     *  Use CM_BMA456_THRESHOLD_MG() and CM_BMA456_DURATION_MS() macros.
     *  @return true on success */
    bool setMotionConfig(uint16_t motionThresh, uint16_t motionDurMs,
                         uint16_t noMotionThresh, uint16_t noMotionDurMs);

    // -------------------------------------------------------------------------
    // Interrupts — high-G (INT1)
    // -------------------------------------------------------------------------

    /** Configure high-G interrupt on INT1.
     *  Pass (0, 0) to disable.
     *  Use CM_BMA456_HG_THRESHOLD_MG() and CM_BMA456_HG_DURATION_MS() macros.
     *  @return true on success */
    bool setHighGConfig(uint16_t threshold, uint16_t durationMs);

    // -------------------------------------------------------------------------
    // Interrupt status
    // -------------------------------------------------------------------------

    /** Read the interrupt status register.
     *  Compare result against BMA456MM_ANY_MOT_INT, BMA456MM_NO_MOT_INT,
     *  BMA4_FIFO_WM_INT, BMA4_FIFO_FULL_INT, BMA456MM_HIGH_G_INT.
     *  @return status bitmask, or negative value on error */
    int32_t readInterruptStatus(void);

    // -------------------------------------------------------------------------
    // Debug
    // -------------------------------------------------------------------------

    /** Attach a debug stream. Call before begin().
     *  Example: imu.setDebugStream(&Serial);
     *  Default: nullptr (silent). */
    void setDebugStream(Stream *s);

private:
    struct bma4_dev          _dev;
    struct bma4_accel_config _conf;
    uint8_t                  _devAddr;
    Stream                  *_debug;

    bool _init(Range range, ODR odr, Bandwidth bw, PerfMode mode);
    void _log(const char *label, int8_t rslt);

    static BMA4_INTF_RET_TYPE _i2c_read(uint8_t reg, uint8_t *data, uint32_t len, void *intf_ptr);
    static BMA4_INTF_RET_TYPE _i2c_write(uint8_t reg, const uint8_t *data, uint32_t len, void *intf_ptr);
    static void _delay_us(uint32_t us, void *intf_ptr);
};
