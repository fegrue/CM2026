/*
 * CM_BG96 — Arduino library for the Quectel BG96 cellular modem (AT core)
 * Target: Arduino MKR Zero (ATSAMD21), UART on Serial1
 *
 * Drop lib/CM_BG96/ into your project's lib/ folder, then:
 *   #include <CM_BG96.h>
 *   CM_BG96 modem;
 *
 * Sub-libraries (CM_BG96_MQTT, CM_BG96_GNSS, CM_BG96_HTTP) build on top of
 * this class — pass a CM_BG96 reference to their constructors.
 */

#pragma once
#include <Arduino.h>

// ---------------------------------------------------------------------------
// MKR Zero hardware pin assignments for BG96
// ---------------------------------------------------------------------------
#define CM_BG96_PIN_POWER_EN  2   // ENABLE_PWR_BG96 — HIGH to power the modem
#define CM_BG96_PIN_PWRK      4   // Power key toggle to wake / sleep
#define CM_BG96_PIN_RESET     5   // Hardware reset (active LOW)

// ---------------------------------------------------------------------------
// Tuning constants
// ---------------------------------------------------------------------------
#define CM_BG96_RESP_BUF_SIZE  1024  // internal response buffer (bytes)
#define CM_BG96_NET_TRY        90    // max registration attempts
#define CM_BG96_NET_WAIT_MS    2000  // ms between registration polls

// ---------------------------------------------------------------------------
// Enumerations
// ---------------------------------------------------------------------------

/** Network RAT selection for setNetworkMode(). */
enum class CM_BG96_NetMode : uint8_t {
    AUTO   = 0,  // LTE-M with automatic GSM fallback
    LTE_M  = 1,  // LTE-M (Cat-M1) only
    GSM    = 2,  // GSM / 2G only
    NB_IOT = 3   // NB-IoT only
};

// ---------------------------------------------------------------------------
// Data structures
// ---------------------------------------------------------------------------

/** Parsed time from the BG96 real-time clock (AT+CCLK?). */
struct CM_BG96_Time {
    uint8_t year;    // 2-digit (e.g. 24 for 2024)
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
};

/** Serving cell information from AT+QENG="servingcell". */
struct CM_BG96_CellInfo {
    char type[12];    // always "Servingcell"
    char access[12];  // "GSM", "eMTC", "NBIoT"
    char mcc[6];      // Mobile Country Code
    char mnc[6];      // Mobile Network Code
    char cellid[12];  // Cell ID (hex)
    char lac[8];      // Location Area Code (GSM) or TAC (LTE)
    char rssi[8];     // RSSI string (LTE only; empty for GSM)
};

// ---------------------------------------------------------------------------
// CM_BG96 class
// ---------------------------------------------------------------------------

class CM_BG96 {
public:

    CM_BG96() : _debug(nullptr), _initialized(false) {}

    // -------------------------------------------------------------------------
    // Debug
    // -------------------------------------------------------------------------

    /** Attach a debug stream. Call before powerOn().
     *  Example: modem.setDebugStream(&Serial); */
    void setDebugStream(Stream *s);

    // -------------------------------------------------------------------------
    // Power management
    // -------------------------------------------------------------------------

    /** Power on the BG96 and wait for it to become responsive.
     *  Toggles PWRK if the module does not respond to AT.
     *  Fetches IMEI, firmware, and SIM ID on success.
     *  @return true if modem is alive and ready */
    bool powerOn();

    /** Gracefully shut down the BG96 (AT+QPOWD=1) and cut power rail.
     *  @return true */
    bool powerOff();

    /** Hardware reset via RESET pin (180 ms pulse).
     *  Clears the _initialized flag so one-time config runs again.
     *  @return true if AT responds after reset */
    bool reset();

    // -------------------------------------------------------------------------
    // Module identity
    // -------------------------------------------------------------------------

    /** @return IMEI string (pointer into internal buffer, valid until next call) */
    const char *getIMEI();

    /** @return firmware version string (pointer into internal buffer) */
    const char *getFirmware();

    /** @return SIM ICCID string (pointer into internal buffer) */
    const char *getSimId();

    /** Parse current BG96 clock into a CM_BG96_Time struct.
     *  @return false if time is not set (year == 80) or parse fails */
    bool getTime(CM_BG96_Time &t);

    // -------------------------------------------------------------------------
    // Network configuration
    // -------------------------------------------------------------------------

    /** Configure RAT scan mode and restart the modem to apply.
     *  @return true if modem is responsive after restart */
    bool setNetworkMode(CM_BG96_NetMode mode);

    /** Set the APN for the PDP context (context ID 1).
     *  @param apn APN string e.g. "iot.1nce.net"
     *  @return true on OK */
    bool setAPN(const char *apn);

    /** Activate PDP context 1 (bring up IP connection).
     *  Call after setAPN() and waitForRegistration().
     *  @return true on OK */
    bool activateContext();

    /** Deactivate PDP context 1.
     *  @return true on OK */
    bool deactivateContext();

    /** Poll network registration until registered or maxTries exhausted.
     *  Checks CEREG (LTE) first, then CREG (GSM) on each attempt.
     *  @param maxTries number of 2-second polls (default 90 = ~3 min)
     *  @return true when registered (home or roaming) */
    bool waitForRegistration(uint16_t maxTries = CM_BG96_NET_TRY);

    /** Read signal quality from AT+CSQ.
     *  @return RSSI value (0–31, 99 = unknown) or -1 on error */
    int getSignalQuality();

    /** Read serving cell information from AT+QENG="servingcell".
     *  @param cell output struct to fill
     *  @return false if in SEARCH state or parse fails */
    bool getServingCell(CM_BG96_CellInfo &cell);

    // -------------------------------------------------------------------------
    // Raw AT command access
    // -------------------------------------------------------------------------

    /** Send an AT command and read the response into a caller-provided buffer.
     *  Flushes the RX buffer before sending to avoid stale data.
     *  @param cmd        AT command string (without trailing \\r\\n)
     *  @param outBuf     caller-provided response buffer
     *  @param bufSize    size of outBuf in bytes
     *  @param timeoutMs  wait time for response (default 350 ms)
     *  @return true if any bytes were received */
    bool sendAT(const char *cmd, char *outBuf, size_t bufSize, uint32_t timeoutMs = 350);

    /** Check whether a BG96 response (ATV0 mode) indicates success.
     *  In ATV0 mode the modem ends responses with "0\\r\\n" for OK.
     *  @param response  null-terminated response string
     *  @param len       strlen(response)
     *  @return true if response[len-3] == '0' */
    static bool isOK(const char *response, size_t len);

private:
    Stream  *_debug;
    bool     _initialized;

    // Identity cache — filled by powerOn()
    char _imei[20];
    char _firmware[48];
    char _simid[36];

    // Shared response buffer — reused by all internal AT calls
    char _respBuf[CM_BG96_RESP_BUF_SIZE];

    bool   _testAT();
    bool   _configure();
    size_t _readResponse(char *buf, size_t bufSize, uint32_t waitMs);
    void   _log(const char *msg);
    void   _log(const char *prefix, const char *val);
};
