#include "CM_BG96_GNSS.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

// AGPS data URL — Qualcomm XTRA server (BG96 compatible)
static const char AGPS_URL[] = "http://xtrapath1.izatcloud.net/xtra2.bin";

CM_BG96_GNSS::CM_BG96_GNSS(CM_BG96& modem)
    : _modem(modem), _debug(nullptr)
{}

void CM_BG96_GNSS::setDebugStream(Stream* s) { _debug = s; }

void CM_BG96_GNSS::_log(const char* msg) {
    if (_debug) _debug->println(msg);
}

bool CM_BG96_GNSS::begin() {
    _modem.sendAT("AT+QGPS=1", _buf, sizeof(_buf), 350);
    if (_buf[0] != '0') {
        _log("GNSS: begin failed (already on?)");
        return false;
    }
    return true;
}

bool CM_BG96_GNSS::end() {
    _modem.sendAT("AT+QGPSEND", _buf, sizeof(_buf), 350);
    return _buf[0] == '0';
}

bool CM_BG96_GNSS::getFix(CM_BG96_Fix& out, uint32_t timeoutMs) {
    uint32_t start = millis();

    while (millis() - start < timeoutMs) {
        _modem.sendAT("AT+QGPSLOC=2", _buf, sizeof(_buf), 1000);

        if (strstr(_buf, "+QGPSLOC:")) {
            // Parse: +QGPSLOC: UTC,lat,lon,hdop,alt,fix,cog,spkm,spkn,date,nsat
            // Tokenise on space, comma, CR, LF — same delimiters as original code
            char* tokens[14] = {};
            uint8_t cnt = 0;
            char* tok = strtok(_buf, " ,\r\n");
            while (tok && cnt < 14) {
                tokens[cnt++] = tok;
                tok = strtok(nullptr, " ,\r\n");
            }

            if (cnt >= 12) {
                // tokens[0] = "+QGPSLOC:", [1]=UTC, [2]=lat, [3]=lon,
                // [4]=hdop, [5]=alt, [6]=fix, [7]=cog, [8]=spkm, [9]=spkn,
                // [10]=date, [11]=nsat
                strncpy(out.utc, tokens[1], sizeof(out.utc) - 1);
                out.utc[sizeof(out.utc) - 1] = '\0';
                out.lat   = atof(tokens[2]);
                out.lon   = atof(tokens[3]);
                out.hdop  = atof(tokens[4]);
                out.alt   = atof(tokens[5]);
                out.speed = atof(tokens[8]);
                out.nsat  = (uint8_t)atoi(tokens[11]);
                return true;
            }
            _log("GNSS: parse error");
            return false;
        }

        if (!strstr(_buf, "+CME ERROR: 516")) {
            // Error 516 = "Not fixed yet" — keep polling. Anything else is fatal.
            _log("GNSS: unexpected error");
            return false;
        }

        delay(1000);
    }

    _log("GNSS: fix timeout");
    return false;
}

bool CM_BG96_GNSS::enableAGPS(bool on) {
    snprintf(_cmd, sizeof(_cmd), "AT+QGPSXTRA=%u", on ? 1 : 0);
    _modem.sendAT(_cmd, _buf, sizeof(_buf), 350);
    return _buf[0] == '0';
}

bool CM_BG96_GNSS::updateAssistanceData(const CM_BG96_Time& t) {
    // Step 1: set XTRA time reference so the modem can validate the data file
    snprintf(_cmd, sizeof(_cmd),
             "AT+QGPSXTRATIME=0,\"%02u/%02u/%02u,%02u:%02u:%02u\",1,1,5",
             t.year, t.month, t.day, t.hour, t.minute, t.second);
    _modem.sendAT(_cmd, _buf, sizeof(_buf), 350);
    if (_buf[0] != '0') {
        _log("GNSS: XTRATIME failed");
        return false;
    }

    // Step 2: open HTTP URL on BG96
    snprintf(_cmd, sizeof(_cmd), "AT+QHTTPURL=%u,80", (unsigned)strlen(AGPS_URL));
    _modem.sendAT(_cmd, _buf, sizeof(_buf), 80000);
    if (_buf[0] != '1') {   // '1' = CONNECT in ATV0 mode
        _log("GNSS: HTTPURL connect timeout");
        return false;
    }

    // Step 3: send URL string — modem stores it and responds OK
    _modem.sendAT(AGPS_URL, _buf, sizeof(_buf), 350);
    if (_buf[0] != '0') {
        _log("GNSS: URL not accepted");
        return false;
    }

    // Step 4: trigger HTTP GET (80 s download timeout)
    _modem.sendAT("AT+QHTTPGET=80", _buf, sizeof(_buf), 80000);
    if (!strstr(_buf, "+QHTTPGET: 0,200,")) {
        _log("GNSS: HTTPGET failed or non-200");
        return false;
    }

    // Step 5: save response body to UFS file (60 s save timeout)
    _modem.sendAT("AT+QHTTPREADFILE=\"UFS:xtra2.bin\",60", _buf, sizeof(_buf), 60000);
    size_t len = strlen(_buf);
    if (len < 3 || _buf[len - 3] != '0') {
        _log("GNSS: HTTPREADFILE failed");
        return false;
    }

    // Step 6: inject AGPS data from UFS into GPS engine
    _modem.sendAT("AT+QGPSXTRADATA=\"UFS:xtra2.bin\"", _buf, sizeof(_buf), 350);
    if (_buf[0] != '0') {
        _log("GNSS: XTRADATA inject failed");
        return false;
    }

    return true;
}
