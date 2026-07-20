#include "CM_BG96_MQTT.h"
#include <string.h>
#include <stdio.h>

CM_BG96_MQTT::CM_BG96_MQTT(CM_BG96& modem)
    : _modem(modem), _debug(nullptr), _callback(nullptr), _urcLen(0)
{}

void CM_BG96_MQTT::setDebugStream(Stream* s) { _debug = s; }

void CM_BG96_MQTT::_log(const char* msg) {
    if (_debug) _debug->println(msg);
}

bool CM_BG96_MQTT::connect(const char* broker, uint16_t port,
                            const char* clientId,
                            const char* user, const char* pass) {
    snprintf(_cmd, sizeof(_cmd), "AT+QMTOPEN=0,\"%s\",%u", broker, port);
    _modem.sendAT(_cmd, _buf, sizeof(_buf), 5000);
    // err=0 fresh open, err=1 already open — both are usable
    if (!strstr(_buf, "+QMTOPEN: 0,0") && !strstr(_buf, "+QMTOPEN: 0,1")) {
        _log("MQTT: open failed");
        return false;
    }

    if (user && pass) {
        snprintf(_cmd, sizeof(_cmd), "AT+QMTCONN=0,\"%s\",\"%s\",\"%s\"",
                 clientId, user, pass);
    } else {
        snprintf(_cmd, sizeof(_cmd), "AT+QMTCONN=0,\"%s\"", clientId);
    }
    _modem.sendAT(_cmd, _buf, sizeof(_buf), 5000);
    if (!strstr(_buf, "+QMTCONN: 0,0,0")) {
        _log("MQTT: connect rejected");
        return false;
    }
    return true;
}

bool CM_BG96_MQTT::disconnect() {
    _modem.sendAT("AT+QMTDISC=0", _buf, sizeof(_buf), 2000);
    _modem.sendAT("AT+QMTCLOSE=0", _buf, sizeof(_buf), 2000);
    return true;
}

bool CM_BG96_MQTT::publish(const char* topic, const char* payload, uint8_t qos) {
    // Step 1: open publish stream — BG96 responds with '>' prompt
    snprintf(_cmd, sizeof(_cmd), "AT+QMTPUB=0,0,%u,1,\"%s\"", qos, topic);
    _modem.sendAT(_cmd, _buf, sizeof(_buf), 350);
    if (!strchr(_buf, '>')) {
        _log("MQTT: publish prompt timeout");
        return false;
    }

    // Step 2: send payload terminated by CTRL-Z (0x1A)
    // Fixed: two separate sendAT calls into _buf — no pointer overwrite (vs. original leak)
    snprintf(_cmd, sizeof(_cmd), "%s\x1A", payload);
    _modem.sendAT(_cmd, _buf, sizeof(_buf), 5000);

    // QoS 0: final ATV0 OK ('0'). QoS 1/2: +QMTPUB URC with result 0.
    bool ok = (_buf[0] == '0') || (strstr(_buf, "+QMTPUB: 0,0,0") != nullptr);
    if (!ok) _log("MQTT: publish not acknowledged");
    return ok;
}

bool CM_BG96_MQTT::subscribe(const char* topic,
                              void (*cb)(const char*, const char*)) {
    _callback = cb;
    snprintf(_cmd, sizeof(_cmd), "AT+QMTSUB=0,1,\"%s\",0", topic);
    _modem.sendAT(_cmd, _buf, sizeof(_buf), 5000);
    return strstr(_buf, "+QMTSUB: 0,1,0,") != nullptr;
}

bool CM_BG96_MQTT::unsubscribe(const char* topic) {
    snprintf(_cmd, sizeof(_cmd), "AT+QMTUNS=0,1,\"%s\"", topic);
    _modem.sendAT(_cmd, _buf, sizeof(_buf), 2000);
    return CM_BG96::isOK(_buf, strlen(_buf));
}

void CM_BG96_MQTT::loop() {
    // Drain Serial1 into the URC accumulation buffer
    while (Serial1.available() && _urcLen < (uint16_t)(sizeof(_urcBuf) - 1)) {
        _urcBuf[_urcLen++] = (char)Serial1.read();
    }
    _urcBuf[_urcLen] = '\0';

    if (!_callback || !_urcLen) return;

    char* recv = strstr(_urcBuf, "+QMTRECV:");
    if (!recv) {
        // No MQTT message — discard stale bytes if buffer is nearly full
        if (_urcLen >= (uint16_t)(sizeof(_urcBuf) - 64)) _urcLen = 0;
        return;
    }

    // Wait until we have a full line (terminated by '\n')
    char* eol = strchr(recv, '\n');
    if (!eol) return;

    _parseAndDispatch(recv);

    // Shift consumed bytes out of the buffer
    size_t consumed = (size_t)(eol - _urcBuf) + 1;
    if (consumed >= _urcLen) {
        _urcLen = 0;
    } else {
        memmove(_urcBuf, _urcBuf + consumed, _urcLen - consumed);
        _urcLen -= (uint16_t)consumed;
        _urcBuf[_urcLen] = '\0';
    }
}

bool CM_BG96_MQTT::_parseAndDispatch(char* recv) {
    // URC format: +QMTRECV: <connectId>,<msgId>,"<topic>","<payload>"
    char* p = recv + 9;          // skip "+QMTRECV:"
    while (*p == ' ') p++;

    p = strchr(p, ','); if (!p) return false;   // skip connectId
    p++;
    p = strchr(p, ','); if (!p) return false;   // skip msgId
    p++;

    char* tStart = strchr(p, '"');    if (!tStart) return false;
    tStart++;
    char* tEnd   = strchr(tStart, '"'); if (!tEnd)   return false;
    *tEnd = '\0';   // NUL-terminate topic in-place

    char* pStart = strchr(tEnd + 1, '"'); if (!pStart) return false;
    pStart++;
    char* pEnd   = strchr(pStart, '"');   if (!pEnd)   return false;
    *pEnd = '\0';   // NUL-terminate payload in-place

    _callback(tStart, pStart);
    return true;
}
