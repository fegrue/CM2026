/*
 * CM_BG96_GNSS — GNSS fix + AGPS via the Quectel BG96's built-in GPS engine
 * Target: Arduino MKR Zero (ATSAMD21)
 *
 * Requires CM_BG96 (AT core library). Usage:
 *   CM_BG96      modem;
 *   CM_BG96_GNSS gnss(modem);
 *
 *   modem.powerOn();
 *   gnss.begin();
 *   CM_BG96_Fix fix;
 *   if (gnss.getFix(fix)) { Serial.println(fix.lat); }
 *   gnss.end();
 *   modem.powerOff();
 */

#pragma once
#include <Arduino.h>
#include <CM_BG96.h>

/** Filled by CM_BG96_GNSS::getFix(). All numeric — no heap-allocated strings. */
struct CM_BG96_Fix {
    float   lat;      ///< Decimal degrees (positive = North)
    float   lon;      ///< Decimal degrees (positive = East)
    float   alt;      ///< Altitude above sea level (metres)
    float   speed;    ///< Speed over ground (km/h)
    float   hdop;     ///< Horizontal dilution of precision
    uint8_t nsat;     ///< Number of satellites used
    char    utc[12];  ///< UTC time "HHMMSS.ss" from modem (null-terminated)
};

class CM_BG96_GNSS {
public:
    /** @param modem  A powered-on CM_BG96 instance */
    explicit CM_BG96_GNSS(CM_BG96& modem);

    /** Attach a debug stream. Call before begin(). */
    void setDebugStream(Stream* s);

    // -------------------------------------------------------------------------
    // Lifecycle
    // -------------------------------------------------------------------------

    /** Start the GNSS engine (AT+QGPS=1).
     *  @return true on success */
    bool begin();

    /** Stop the GNSS engine (AT+QGPSEND).
     *  @return true on success */
    bool end();

    // -------------------------------------------------------------------------
    // Fix acquisition
    // -------------------------------------------------------------------------

    /** Poll for a GNSS fix until one is acquired or the timeout expires.
     *  Retries every 1 second. Cold fix can take up to 90 s (30 s with AGPS).
     *  @param out        Struct to fill with fix data
     *  @param timeoutMs  Maximum wait in milliseconds (default 150 000 = 2.5 min)
     *  @return true if a fix was acquired within the timeout */
    bool getFix(CM_BG96_Fix& out, uint32_t timeoutMs = 150000);

    // -------------------------------------------------------------------------
    // AGPS (Assisted GPS) — optional, speeds up cold fix
    // -------------------------------------------------------------------------

    /** Enable or disable the BG96's XTRA AGPS feature.
     *  Call before begin(). Does NOT require network context.
     *  @param on  true to enable, false to disable
     *  @return true on success */
    bool enableAGPS(bool on);

    /** Download AGPS assistance data from Qualcomm's XTRA server and inject
     *  it into the BG96. Requires an active IP context (modem.activateContext()).
     *  Call after enableAGPS(true) and before begin().
     *  @param t  Current UTC time (from modem.getTime()) used to validate data
     *  @return true if data was downloaded and injected successfully */
    bool updateAssistanceData(const CM_BG96_Time& t);

private:
    CM_BG96& _modem;
    Stream*  _debug;
    char     _buf[512];   // AT response buffer
    char     _cmd[192];   // AT command build buffer

    void _log(const char* msg);
};
