#include "CM_BMA456.h"

// ---------------------------------------------------------------------------
// Static I2C callbacks (required by Bosch SensorAPI C interface)
// ---------------------------------------------------------------------------

BMA4_INTF_RET_TYPE CM_BMA456::_i2c_write(uint8_t reg, const uint8_t *data,
                                           uint32_t len, void *intf_ptr) {
    uint8_t addr = *(uint8_t *)intf_ptr;
    Wire.beginTransmission(addr);
    Wire.write(reg);
    for (uint32_t i = 0; i < len; i++) Wire.write(data[i]);
    Wire.endTransmission();
    return 0;
}

BMA4_INTF_RET_TYPE CM_BMA456::_i2c_read(uint8_t reg, uint8_t *data,
                                          uint32_t len, void *intf_ptr) {
    uint8_t addr = *(uint8_t *)intf_ptr;
    Wire.beginTransmission(addr);
    Wire.write(reg);
    Wire.endTransmission();
    Wire.requestFrom((int)addr, (int)len);
    uint32_t i = 0;
    while (Wire.available()) data[i++] = Wire.read();
    return 0;
}

void CM_BMA456::_delay_us(uint32_t us, void *intf_ptr) {
    (void)intf_ptr;
    if (us <= 16383) {
        delayMicroseconds(us);
    } else {
        delay(us / 1000);
        delayMicroseconds(us % 1000);
    }
}

// ---------------------------------------------------------------------------
// Debug helper
// ---------------------------------------------------------------------------

void CM_BMA456::setDebugStream(Stream *s) { _debug = s; }

void CM_BMA456::_log(const char *label, int8_t rslt) {
    if (!_debug) return;
    _debug->print("[CM_BMA456] ");
    _debug->print(label);
    _debug->print(": ");
    _debug->println(rslt == BMA4_OK ? "OK" : "ERROR");
}

// ---------------------------------------------------------------------------
// Lifecycle
// ---------------------------------------------------------------------------

bool CM_BMA456::begin(void) {
    return _init(G4, ODR_100HZ, AVG4, CIC_AVERAGING);
}

bool CM_BMA456::begin(Range range, ODR odr, Bandwidth bw, PerfMode mode) {
    return _init(range, odr, bw, mode);
}

bool CM_BMA456::_init(Range range, ODR odr, Bandwidth bw, PerfMode mode) {
    Wire.begin();

    _devAddr              = BMA4_I2C_ADDR_PRIMARY;
    _dev.intf             = BMA4_I2C_INTF;
    _dev.variant          = BMA45X_VARIANT;
    _dev.bus_read         = _i2c_read;
    _dev.bus_write        = _i2c_write;
    _dev.intf_ptr         = &_devAddr;
    _dev.delay_us         = _delay_us;
    _dev.read_write_len   = 46;
    _dev.feature_len      = BMA456MM_FEATURE_SIZE;
    _dev.perf_mode_status = BMA4_DISABLE;

    int8_t rslt = bma456mm_init(&_dev);
    _log("bma456mm_init", rslt);
    if (rslt != BMA4_OK) return false;

    uint8_t cmd = 0xB6; // soft reset
    bma4_set_command_register(cmd, &_dev);

    rslt = bma456mm_write_config_file(&_dev);
    _log("write_config_file", rslt);
    if (rslt != BMA4_OK) return false;

    _conf.odr       = (uint8_t)odr;
    _conf.range     = (uint8_t)range;
    _conf.bandwidth = (uint8_t)bw;
    _conf.perf_mode = (uint8_t)mode;

    rslt = bma4_set_accel_config(&_conf, &_dev);
    _log("set_accel_config", rslt);
    if (rslt != BMA4_OK) return false;

    rslt = bma4_set_accel_enable(BMA4_ENABLE, &_dev);
    _log("set_accel_enable", rslt);
    if (rslt != BMA4_OK) return false;

    rslt = bma4_set_advance_power_save(BMA4_ENABLE, &_dev);
    _log("advance_power_save", rslt);
    return rslt == BMA4_OK;
}

// ---------------------------------------------------------------------------
// Acceleration read
// ---------------------------------------------------------------------------

bool CM_BMA456::read(int16_t &x, int16_t &y, int16_t &z) {
    struct bma4_accel data;
    int8_t rslt = bma4_read_accel_xyz(&data, &_dev);
    if (rslt != BMA4_OK) return false;
    x = data.x;
    y = data.y;
    z = data.z;
    return true;
}

// ---------------------------------------------------------------------------
// Power control
// ---------------------------------------------------------------------------

bool CM_BMA456::enableAccel(bool enable) {
    int8_t rslt = bma4_set_accel_enable(enable ? BMA4_ENABLE : BMA4_DISABLE, &_dev);
    _log("enableAccel", rslt);
    return rslt == BMA4_OK;
}

bool CM_BMA456::enableAdvancedPowerSave(bool enable) {
    int8_t rslt = bma4_set_advance_power_save(enable ? BMA4_ENABLE : BMA4_DISABLE, &_dev);
    if (rslt == BMA4_OK) bma4_set_fifo_self_wakeup(BMA4_ENABLE, &_dev);
    _log("advPowerSave", rslt);
    return rslt == BMA4_OK;
}

bool CM_BMA456::setupAutoLowPower(bool enable, bool noMotion, bool timeoutEn,
                                   uint16_t timeoutDur, uint8_t lp_odr, bool pwr_mgt) {
    struct bma456mm_auto_low_power alp = {0};
    alp.no_motion    = noMotion;
    alp.time_out     = timeoutEn;
    alp.time_out_dur = timeoutDur;
    alp.lp_odr       = lp_odr;
    alp.pwr_mgt      = pwr_mgt;

    int8_t rslt = bma456mm_set_auto_low_power_config(&alp, &_dev);
    if (rslt == BMA4_OK) {
        rslt = bma456mm_feature_enable(BMA456MM_AUTO_LOW_POWER,
                                       enable ? BMA4_ENABLE : BMA4_DISABLE, &_dev);
    }
    _log("autoLowPower", rslt);
    return rslt == BMA4_OK;
}

// ---------------------------------------------------------------------------
// FIFO
// ---------------------------------------------------------------------------

bool CM_BMA456::setupFIFO(uint16_t watermark, bool fifoFull) {
    int8_t rslt = bma4_set_fifo_config(BMA4_FIFO_ALL, BMA4_DISABLE, &_dev);
    if (rslt != BMA4_OK) return false;

    rslt = bma4_set_fifo_config(BMA4_FIFO_ACCEL | BMA4_FIFO_HEADER | BMA4_FIFO_TIME,
                                BMA4_ENABLE, &_dev);
    if (rslt != BMA4_OK) return false;

    uint16_t int_map = 0;
    if (watermark > 0) int_map |= BMA4_FIFO_WM_INT;
    if (fifoFull)      int_map |= BMA4_FIFO_FULL_INT;

    rslt = bma456mm_map_interrupt(BMA4_INTR2_MAP, int_map, BMA4_ENABLE, &_dev);
    if (rslt != BMA4_OK) return false;

    rslt = bma4_set_fifo_wm(watermark, &_dev);
    if (rslt != BMA4_OK) return false;

    struct bma4_int_pin_config pin = {0};
    pin.lvl       = BMA4_ACTIVE_LOW;
    pin.od        = BMA4_PUSH_PULL;
    pin.output_en = BMA4_OUTPUT_ENABLE;
    rslt = bma4_set_int_pin_config(&pin, BMA4_INTR2_MAP, &_dev);

    _log("setupFIFO", rslt);
    return rslt == BMA4_OK;
}

uint32_t CM_BMA456::readFIFO(uint8_t *buf, uint32_t bufSize) {
    const uint32_t maxSamples = bufSize / sizeof(struct bma4_accel);
    uint16_t       count      = (uint16_t)maxSamples;

    uint8_t fifoData[1024];
    struct bma4_fifo_frame frame = {0};
    frame.data   = fifoData;
    frame.length = (maxSamples * sizeof(struct bma4_accel) < sizeof(fifoData))
                   ? (uint32_t)(maxSamples * sizeof(struct bma4_accel))
                   : (uint32_t)sizeof(fifoData);

    bma4_read_fifo_data(&frame, &_dev);
    bma4_extract_accel((struct bma4_accel *)buf, &count, &frame, &_dev);

    if (_debug) {
        _debug->print("[CM_BMA456] FIFO samples read: ");
        _debug->println(count);
    }

    return (uint32_t)count * sizeof(struct bma4_accel);
}

void CM_BMA456::flushFIFO(void) {
    bma4_set_command_register(BMA4_FIFO_FLUSH, &_dev);
}

uint16_t CM_BMA456::fifoLength(void) {
    uint16_t len = 0;
    bma4_get_fifo_length(&len, &_dev);
    return len;
}

// ---------------------------------------------------------------------------
// Interrupts — motion/no-motion (INT1)
// ---------------------------------------------------------------------------

bool CM_BMA456::setMotionConfig(uint16_t moThresh, uint16_t moDurMs,
                                 uint16_t noMoThresh, uint16_t noMoDurMs) {
    uint16_t pin_map  = BMA456MM_ANY_MOT_INT | BMA456MM_NO_MOT_INT;
    uint8_t  mo_axis  = (moThresh == 0 && moDurMs == 0)
                        ? BMA456MM_DIS_ALL_AXIS : BMA456MM_EN_ALL_AXIS;
    uint8_t  nmo_axis = (noMoThresh == 0 && noMoDurMs == 0)
                        ? BMA456MM_DIS_ALL_AXIS : BMA456MM_EN_ALL_AXIS;

    if (mo_axis  == BMA456MM_DIS_ALL_AXIS) pin_map &= ~BMA456MM_ANY_MOT_INT;
    if (nmo_axis == BMA456MM_DIS_ALL_AXIS) pin_map &= ~BMA456MM_NO_MOT_INT;

    bma456mm_map_interrupt(BMA4_INTR1_MAP,
                           BMA456MM_ANY_MOT_INT | BMA456MM_NO_MOT_INT,
                           BMA4_DISABLE, &_dev);

    struct bma456mm_any_no_mot_config conf;

    int8_t rslt = bma456mm_get_any_mot_config(&conf, &_dev);
    if (rslt != BMA4_OK) return false;
    conf.axes_en  = mo_axis;
    conf.duration = CM_BMA456_DURATION_MS(moDurMs);
    conf.threshold= moThresh;
    rslt = bma456mm_set_any_mot_config(&conf, &_dev);
    if (rslt != BMA4_OK) return false;

    rslt = bma456mm_get_no_mot_config(&conf, &_dev);
    if (rslt != BMA4_OK) return false;
    conf.axes_en  = nmo_axis;
    conf.duration = CM_BMA456_DURATION_MS(noMoDurMs);
    conf.threshold= noMoThresh;
    rslt = bma456mm_set_no_mot_config(&conf, &_dev);
    if (rslt != BMA4_OK) return false;

    rslt = bma456mm_map_interrupt(BMA4_INTR1_MAP, pin_map, BMA4_ENABLE, &_dev);
    if (rslt != BMA4_OK) return false;

    struct bma4_int_pin_config pin = {0};
    pin.lvl = BMA4_ACTIVE_LOW; pin.od = BMA4_PUSH_PULL; pin.output_en = BMA4_OUTPUT_ENABLE;
    rslt = bma4_set_int_pin_config(&pin, BMA4_INTR1_MAP, &_dev);

    _log("setMotionConfig", rslt);
    return rslt == BMA4_OK;
}

// ---------------------------------------------------------------------------
// Interrupts — high-G (INT1)
// ---------------------------------------------------------------------------

bool CM_BMA456::setHighGConfig(uint16_t threshold, uint16_t durationMs) {
    bma456mm_map_interrupt(BMA4_INTR1_MAP, BMA456MM_HIGH_G_INT, BMA4_DISABLE, &_dev);
    bma456mm_feature_enable(BMA456MM_HIGH_G, BMA4_DISABLE, &_dev);

    if (threshold == 0 && durationMs == 0) return true;

    int8_t rslt = bma456mm_feature_enable(BMA456MM_HIGH_G, BMA4_ENABLE, &_dev);
    if (rslt != BMA4_OK) return false;

    struct bma456mm_high_g_config hg = {0};
    hg.axes_en   = BMA456MM_HIGH_G_EN_ALL_AXIS;
    hg.threshold = threshold;
    hg.duration  = CM_BMA456_HG_DURATION_MS(durationMs);
    hg.hysteresis= 1;
    rslt = bma456mm_set_high_g_config(&hg, &_dev);
    if (rslt != BMA4_OK) return false;

    rslt = bma456mm_map_interrupt(BMA4_INTR1_MAP, BMA456MM_HIGH_G_INT, BMA4_ENABLE, &_dev);
    if (rslt != BMA4_OK) return false;

    struct bma4_int_pin_config pin = {0};
    pin.lvl = BMA4_ACTIVE_LOW; pin.od = BMA4_PUSH_PULL; pin.output_en = BMA4_OUTPUT_ENABLE;
    rslt = bma4_set_int_pin_config(&pin, BMA4_INTR1_MAP, &_dev);

    _log("setHighGConfig", rslt);
    return rslt == BMA4_OK;
}

// ---------------------------------------------------------------------------
// Interrupt status
// ---------------------------------------------------------------------------

int32_t CM_BMA456::readInterruptStatus(void) {
    uint16_t status = 0;
    int32_t  rslt   = bma456mm_read_int_status(&status, &_dev);
    return (rslt == BMA4_OK) ? (int32_t)status : rslt;
}
