#include "CM_BG96_HTTP.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

CM_BG96_HTTP::CM_BG96_HTTP(CM_BG96& modem)
    : _modem(modem), _debug(nullptr)
{}

void CM_BG96_HTTP::setDebugStream(Stream* s) { _debug = s; }

void CM_BG96_HTTP::_log(const char* msg) {
    if (_debug) _debug->println(msg);
}

bool CM_BG96_HTTP::begin() {
    _modem.sendAT("AT+QHTTPCFG=\"contextid\",1",    _buf, sizeof(_buf), 350);
    _modem.sendAT("AT+QHTTPCFG=\"requestheader\",0", _buf, sizeof(_buf), 350);
    _modem.sendAT("AT+QHTTPCFG=\"responseheader\",0",_buf, sizeof(_buf), 350);
    _modem.sendAT("AT+QHTTPCFG=\"contenttype\",2",   _buf, sizeof(_buf), 350);
    return _buf[0] == '0';
}

int CM_BG96_HTTP::_setUrl(const char* url) {
    snprintf(_cmd, sizeof(_cmd), "AT+QHTTPURL=%u,80", (unsigned)strlen(url));
    _modem.sendAT(_cmd, _buf, sizeof(_buf), 80000);
    if (_buf[0] != '1') {  // '1' = CONNECT in ATV0 — modem ready to receive URL
        _log("HTTP: QHTTPURL timeout");
        return -1;
    }
    _modem.sendAT(url, _buf, sizeof(_buf), 350);
    if (_buf[0] != '0') {
        _log("HTTP: URL not accepted");
        return -1;
    }
    return 0;
}

int CM_BG96_HTTP::_parseHttpStatus(const char* urcTag) {
    // Response: "0\r\n+QHTTPGET: 0,200,12345\r\n" (or +QHTTPPOSTFILE: ...)
    char* urc = strstr(_buf, urcTag);
    if (!urc) return -1;

    // Tokenise on space, colon, comma, CR, LF
    char* tokens[5] = {};
    uint8_t cnt = 0;
    char* tok = strtok(urc, " :,\r\n");
    while (tok && cnt < 5) {
        tokens[cnt++] = tok;
        tok = strtok(nullptr, " :,\r\n");
    }
    // tokens[0] = "+QHTTPxxx", [1] = err, [2] = http_code, [3] = content_len
    if (cnt < 3) return -1;
    if (atoi(tokens[1]) != 0) return -1;  // AT-level error
    return atoi(tokens[2]);               // HTTP status code
}

int CM_BG96_HTTP::get(const char* url, const char* destFile, uint32_t timeoutMs) {
    if (_setUrl(url) != 0) return -1;

    uint32_t timeoutS = timeoutMs / 1000;
    snprintf(_cmd, sizeof(_cmd), "AT+QHTTPGET=%lu", timeoutS);
    _modem.sendAT(_cmd, _buf, sizeof(_buf), timeoutMs);
    int code = _parseHttpStatus("+QHTTPGET:");
    if (code != 200) {
        if (code < 0) _log("HTTP: GET failed");
        return code;
    }

    snprintf(_cmd, sizeof(_cmd), "AT+QHTTPREADFILE=\"%s\",%lu", destFile, timeoutS);
    _modem.sendAT(_cmd, _buf, sizeof(_buf), timeoutMs);
    size_t len = strlen(_buf);
    if (len < 3 || _buf[len - 3] != '0') {
        _log("HTTP: READFILE failed");
        return -1;
    }
    return code;
}

int CM_BG96_HTTP::post(const char* url, const char* srcFile, uint32_t timeoutMs) {
    if (_setUrl(url) != 0) return -1;

    uint32_t timeoutS = timeoutMs / 1000;
    snprintf(_cmd, sizeof(_cmd), "AT+QHTTPPOSTFILE=\"%s\",%lu", srcFile, timeoutS);
    _modem.sendAT(_cmd, _buf, sizeof(_buf), timeoutMs);
    return _parseHttpStatus("+QHTTPPOSTFILE:");
}

bool CM_BG96_HTTP::deleteFile(const char* filename) {
    snprintf(_cmd, sizeof(_cmd), "AT+QFDEL=\"%s\"", filename);
    _modem.sendAT(_cmd, _buf, sizeof(_buf), 500);
    size_t len = strlen(_buf);
    return len >= 3 && _buf[len - 3] == '0';
}

bool CM_BG96_HTTP::listFiles(const char* pattern, char* outBuf, size_t bufSize) {
    snprintf(_cmd, sizeof(_cmd), "AT+QFLST=\"%s\"", pattern);
    return _modem.sendAT(_cmd, outBuf, bufSize, 500);
}

int CM_BG96_HTTP::openFile(const char* filename, uint8_t mode) {
    snprintf(_cmd, sizeof(_cmd), "AT+QFOPEN=\"%s\",%u", filename, mode);
    _modem.sendAT(_cmd, _buf, sizeof(_buf), 350);

    // Success response: "+QFOPEN: <handle>\r\n0\r\n"
    char* urc = strstr(_buf, "+QFOPEN:");
    if (!urc) {
        _log("HTTP: QFOPEN failed");
        return -1;
    }
    return atoi(urc + 9);  // skip "+QFOPEN: "
}

bool CM_BG96_HTTP::closeFile(int handle) {
    snprintf(_cmd, sizeof(_cmd), "AT+QFCLOSE=%d", handle);
    _modem.sendAT(_cmd, _buf, sizeof(_buf), 350);
    return _buf[0] == '0';
}

bool CM_BG96_HTTP::seekFile(int handle, uint32_t offset, uint8_t whence) {
    snprintf(_cmd, sizeof(_cmd), "AT+QFSEEK=%d,%lu,%u", handle, offset, whence);
    _modem.sendAT(_cmd, _buf, sizeof(_buf), 350);
    return _buf[0] == '0';
}

bool CM_BG96_HTTP::writeFile(int handle, const uint8_t* data, uint32_t len) {
    snprintf(_cmd, sizeof(_cmd), "AT+QFWRITE=%d,%lu", handle, len);
    _modem.sendAT(_cmd, _buf, sizeof(_buf), 350);
    if (_buf[0] != '1') {  // '1' = CONNECT — modem ready for binary data
        _log("HTTP: QFWRITE CONNECT timeout");
        return false;
    }

    Serial1.write(data, len);
    delay(350);

    // Drain the final response manually (sendAT would flush first)
    char last = '?';
    while (Serial1.available()) {
        char c = (char)Serial1.read();
        if (c != '\r' && c != '\n' && c != '\0') last = c;
    }
    return last == '0';
}
