#include "CM_BG96.h"

// ---------------------------------------------------------------------------
// Debug helpers
// ---------------------------------------------------------------------------

void CM_BG96::setDebugStream(Stream *s) { _debug = s; }

void CM_BG96::_log(const char *msg) {
    if (_debug) { _debug->print("[CM_BG96] "); _debug->println(msg); }
}

void CM_BG96::_log(const char *prefix, const char *val) {
    if (_debug) {
        _debug->print("[CM_BG96] ");
        _debug->print(prefix);
        _debug->println(val);
    }
}

// ---------------------------------------------------------------------------
// Core serial I/O
// ---------------------------------------------------------------------------

size_t CM_BG96::_readResponse(char *buf, size_t bufSize, uint32_t waitMs) {
    delay(waitMs);
    size_t i = 0;
    while (Serial1.available() && i < bufSize - 1) {
        buf[i++] = (char)Serial1.read();
    }
    buf[i] = '\0';
    return i;
}

bool CM_BG96::sendAT(const char *cmd, char *outBuf, size_t bufSize, uint32_t timeoutMs) {
    while (Serial1.available()) Serial1.read(); // flush stale bytes
    Serial1.println(cmd);
    size_t n = _readResponse(outBuf, bufSize, timeoutMs);
    if (_debug && n > 0) {
        _debug->print("[CM_BG96] >> ");
        _debug->print(cmd);
        _debug->print(" | << ");
        _debug->println(outBuf);
    }
    return n > 0;
}

bool CM_BG96::isOK(const char *response, size_t len) {
    return (len >= 3) && (response[len - 3] == '0');
}

// ---------------------------------------------------------------------------
// Power management
// ---------------------------------------------------------------------------

bool CM_BG96::_testAT() {
    // Flush RX, send bare AT, check for "0" (ATV0 OK)
    while (Serial1.available()) Serial1.read();
    Serial1.println("AT");
    _readResponse(_respBuf, sizeof(_respBuf), 350);
    return _respBuf[0] == '0';
}

bool CM_BG96::_configure() {
    sendAT("ATE0",      _respBuf, sizeof(_respBuf)); // disable echo
    sendAT("ATV0",      _respBuf, sizeof(_respBuf)); // numeric result codes (OK="0")
    sendAT("AT+CREG=2", _respBuf, sizeof(_respBuf)); // extended GSM registration
    sendAT("AT+CEREG=2",_respBuf, sizeof(_respBuf)); // extended LTE registration
    sendAT("AT&W",      _respBuf, sizeof(_respBuf)); // persist settings
    _initialized = true;
    _log("One-time configuration done");
    return true;
}

bool CM_BG96::powerOn() {
    pinMode(CM_BG96_PIN_POWER_EN, OUTPUT);
    pinMode(CM_BG96_PIN_PWRK,     OUTPUT);
    pinMode(CM_BG96_PIN_RESET,    OUTPUT);

    // Robuster Start mit definiertem Zustand: Rail erst AUS (Modem garantiert
    // aus), dann AN und GENAU EIN Einschalt-Puls. Verhindert, dass ein bereits
    // laufendes Modem versehentlich wieder ausgeschaltet wird.
    digitalWrite(CM_BG96_PIN_RESET,    LOW);
    digitalWrite(CM_BG96_PIN_PWRK,     LOW);
    digitalWrite(CM_BG96_PIN_POWER_EN, LOW);
    delay(2000);
    digitalWrite(CM_BG96_PIN_POWER_EN, HIGH);

    Serial1.begin(115200);
    delay(1000);

    // Einschalt-Puls (PWRK), dann Boot (RDY/APP RDY) abwarten
    digitalWrite(CM_BG96_PIN_PWRK, HIGH);
    delay(700);
    digitalWrite(CM_BG96_PIN_PWRK, LOW);
    delay(8000);
    _readResponse(_respBuf, sizeof(_respBuf), 0); // Boot-Banner leeren

    if (!_testAT()) {
        _log("powerOn failed: no AT response");
        return false;
    }

    if (!_initialized) {
        _configure();
    }

    getIMEI();
    getFirmware();
    getSimId();

    _log("powerOn OK");
    return true;
}

bool CM_BG96::powerOff() {
    sendAT("AT+QPOWD=1", _respBuf, sizeof(_respBuf));
    delay(500);
    digitalWrite(CM_BG96_PIN_POWER_EN, LOW);
    return true;
}

bool CM_BG96::reset() {
    digitalWrite(CM_BG96_PIN_RESET, HIGH);
    delay(180);
    digitalWrite(CM_BG96_PIN_RESET, LOW);
    delay(3000);
    _initialized = false;
    _readResponse(_respBuf, sizeof(_respBuf), 0);
    return _testAT();
}

// ---------------------------------------------------------------------------
// Module identity
// ---------------------------------------------------------------------------

const char *CM_BG96::getIMEI() {
    sendAT("AT+GSN", _respBuf, sizeof(_respBuf));
    // ATV0 response: "<15-digit IMEI>\r\n0\r\n"
    size_t len = strlen(_respBuf);
    if (len >= 4) {
        size_t n = len - 4; // strip trailing "\r\n0\r\n" (4 chars before NUL)
        if (n >= sizeof(_imei)) n = sizeof(_imei) - 1;
        memcpy(_imei, _respBuf, n);
        _imei[n] = '\0';
    }
    _log("IMEI", _imei);
    return _imei;
}

const char *CM_BG96::getFirmware() {
    sendAT("AT+QGMR?", _respBuf, sizeof(_respBuf));
    size_t len = strlen(_respBuf);
    if (len >= 4) {
        size_t n = len - 4;
        if (n >= sizeof(_firmware)) n = sizeof(_firmware) - 1;
        memcpy(_firmware, _respBuf, n);
        _firmware[n] = '\0';
    }
    _log("Firmware", _firmware);
    return _firmware;
}

const char *CM_BG96::getSimId() {
    sendAT("AT+QCCID", _respBuf, sizeof(_respBuf));
    // Response: "+QCCID: <ICCID>\r\n0\r\n" — skip "+QCCID: " (8 chars)
    size_t len = strlen(_respBuf);
    if (len >= 12) {
        size_t n = len - 12;
        if (n >= sizeof(_simid)) n = sizeof(_simid) - 1;
        memcpy(_simid, _respBuf + 8, n);
        _simid[n] = '\0';
    }
    _log("SIM ID", _simid);
    return _simid;
}

bool CM_BG96::getTime(CM_BG96_Time &t) {
    sendAT("AT+CCLK?", _respBuf, sizeof(_respBuf), 1000);
    // Response: "+CCLK: \"YY/MM/DD,HH:MM:SS+TZ\"\r\n0\r\n"
    const char *p = strchr(_respBuf, '"');
    if (!p) return false;
    p++;
    int matched = sscanf(p, "%hhu/%hhu/%hhu,%hhu:%hhu:%hhu",
                         &t.year, &t.month, &t.day,
                         &t.hour, &t.minute, &t.second);
    return (matched == 6) && (t.year != 80);
}

// ---------------------------------------------------------------------------
// Network configuration
// ---------------------------------------------------------------------------

bool CM_BG96::setNetworkMode(CM_BG96_NetMode mode) {
    const char *seq, *scanmode, *iotop;
    switch (mode) {
        case CM_BG96_NetMode::LTE_M:  seq = "02"; scanmode = "3"; iotop = "0"; break;
        case CM_BG96_NetMode::GSM:    seq = "01"; scanmode = "1"; iotop = "0"; break;
        case CM_BG96_NetMode::NB_IOT: seq = "03"; scanmode = "3"; iotop = "1"; break;
        default: /* AUTO */           seq = "00"; scanmode = "0"; iotop = "0"; break;
    }

    char cmd[64];
    snprintf(cmd, sizeof(cmd), "AT+QCFG=\"nwscanseq\",%s,0",  seq);
    sendAT(cmd, _respBuf, sizeof(_respBuf));
    snprintf(cmd, sizeof(cmd), "AT+QCFG=\"nwscanmode\",%s,0", scanmode);
    sendAT(cmd, _respBuf, sizeof(_respBuf));
    snprintf(cmd, sizeof(cmd), "AT+QCFG=\"iotopmode\",%s,0",  iotop);
    sendAT(cmd, _respBuf, sizeof(_respBuf));

    // Restart modem to apply new RAT configuration
    powerOff();
    delay(2000);
    return powerOn();
}

bool CM_BG96::setAPN(const char *apn) {
    char cmd[96];
    snprintf(cmd, sizeof(cmd), "AT+QICSGP=1,1,\"%s\",\"\",\"\",1", apn);
    sendAT(cmd, _respBuf, sizeof(_respBuf));
    return isOK(_respBuf, strlen(_respBuf));
}

bool CM_BG96::activateContext() {
    sendAT("AT+QIACT=1", _respBuf, sizeof(_respBuf), 3000);
    return isOK(_respBuf, strlen(_respBuf));
}

bool CM_BG96::deactivateContext() {
    sendAT("AT+QIDEACT=1", _respBuf, sizeof(_respBuf), 3000);
    return isOK(_respBuf, strlen(_respBuf));
}

bool CM_BG96::waitForRegistration(uint16_t maxTries) {
    for (uint16_t i = 0; i < maxTries; i++) {
        // Check LTE registration first (CEREG), then GSM (CREG)
        sendAT("AT+CEREG?", _respBuf, sizeof(_respBuf));
        const char *p = strchr(_respBuf, ',');
        if (p) {
            char state = *(p + 1);
            if (state == '1' || state == '5') { // home or roaming
                _log("Registered (LTE)");
                return true;
            }
        }
        sendAT("AT+CREG?", _respBuf, sizeof(_respBuf));
        p = strchr(_respBuf, ',');
        if (p) {
            char state = *(p + 1);
            if (state == '1' || state == '5') {
                _log("Registered (GSM)");
                return true;
            }
        }
        if (_debug) {
            _debug->print("[CM_BG96] Waiting for network... attempt ");
            _debug->print(i + 1);
            _debug->print("/");
            _debug->println(maxTries);
        }
        delay(CM_BG96_NET_WAIT_MS);
    }
    _log("Network registration timeout");
    return false;
}

int CM_BG96::getSignalQuality() {
    sendAT("AT+CSQ", _respBuf, sizeof(_respBuf));
    // Response: "+CSQ: <rssi>,<ber>\r\n0\r\n"
    const char *p = strstr(_respBuf, ": ");
    if (!p) return -1;
    return atoi(p + 2);
}

bool CM_BG96::getServingCell(CM_BG96_CellInfo &cell) {
    sendAT("AT+QENG=\"servingcell\"", _respBuf, sizeof(_respBuf), 500);

    if (strstr(_respBuf, "SEARCH")) return false;

    // Tokenise on commas — strtok modifies _respBuf in place
    char *tokens[30];
    uint8_t idx = 0;
    char *p = strtok(_respBuf, ",");
    while (p && idx < 30) { tokens[idx++] = p; p = strtok(NULL, ","); }

    if (idx < 6) return false;

    // tokens[2] = access type (quoted e.g. "\"GSM\"" or "\"eMTC\"")
    char *acc = tokens[2];
    if (acc[0] == '"') acc++;
    size_t alen = strlen(acc);
    if (alen && acc[alen - 1] == '"') acc[alen - 1] = '\0';

    snprintf(cell.type,   sizeof(cell.type),   "Servingcell");
    snprintf(cell.access, sizeof(cell.access),  "%s", acc);
    snprintf(cell.mcc,    sizeof(cell.mcc),     "%s", tokens[3]);
    snprintf(cell.mnc,    sizeof(cell.mnc),     "%s", tokens[4]);
    cell.rssi[0] = '\0';

    if (strcmp(acc, "GSM") == 0 && idx >= 7) {
        // GSM field order: ...,mcc,mnc,lac,cellid,...
        snprintf(cell.lac,    sizeof(cell.lac),    "%s", tokens[5]);
        snprintf(cell.cellid, sizeof(cell.cellid), "%s", tokens[6]);
    } else if (idx > 12) {
        // LTE-M / NB-IoT: ...,mcc,mnc,pcid,earfcn,...,cellid,...,tac,...,rssi
        snprintf(cell.cellid, sizeof(cell.cellid), "%s", tokens[6]);
        snprintf(cell.lac,    sizeof(cell.lac),    "%s", tokens[12]);
        if (idx > 15) snprintf(cell.rssi, sizeof(cell.rssi), "%s", tokens[15]);
    }

    return true;
}
