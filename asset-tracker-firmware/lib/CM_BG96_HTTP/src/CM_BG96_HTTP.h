/*
 * CM_BG96_HTTP — HTTP GET/POST and UFS file operations via the Quectel BG96
 * Target: Arduino MKR Zero (ATSAMD21)
 *
 * Requires CM_BG96 (AT core library). Usage:
 *   CM_BG96      modem;
 *   CM_BG96_HTTP http(modem);
 *
 *   modem.powerOn();  modem.setAPN("...");  modem.waitForRegistration();
 *   modem.activateContext();
 *   http.begin();
 *   int status = http.get("http://example.com/data.bin", "UFS:data.bin");
 *   // status == 200 on success
 */

#pragma once
#include <Arduino.h>
#include <CM_BG96.h>

class CM_BG96_HTTP {
public:
    /** @param modem  A powered-on, network-registered CM_BG96 instance */
    explicit CM_BG96_HTTP(CM_BG96& modem);

    /** Attach a debug stream. Call before begin(). */
    void setDebugStream(Stream* s);

    // -------------------------------------------------------------------------
    // Lifecycle
    // -------------------------------------------------------------------------

    /** Configure the BG96 HTTP stack. Call once after modem.activateContext().
     *  Sets context ID 1, disables custom headers, content-type = JSON.
     *  @return true on success */
    bool begin();

    // -------------------------------------------------------------------------
    // HTTP operations
    // -------------------------------------------------------------------------

    /** HTTP GET — downloads URL and saves body directly to a UFS file.
     *  @param url        Full URL (http:// only — BG96 HTTPS requires extra config)
     *  @param destFile   UFS path, e.g. "UFS:data.bin"
     *  @param timeoutMs  Download + save timeout (default 80 s)
     *  @return HTTP status code (200 = OK) or -1 on AT error */
    int get(const char* url, const char* destFile, uint32_t timeoutMs = 80000);

    /** HTTP POST — sends a UFS file as the request body.
     *  @param url        Full URL
     *  @param srcFile    UFS path of the file to send, e.g. "UFS:data.csv"
     *  @param timeoutMs  Upload timeout (default 120 s)
     *  @return HTTP status code or -1 on AT error */
    int post(const char* url, const char* srcFile, uint32_t timeoutMs = 120000);

    // -------------------------------------------------------------------------
    // UFS (BG96 User File System) operations
    // -------------------------------------------------------------------------

    /** Delete a file from the UFS.
     *  @return true on success (or if file did not exist) */
    bool deleteFile(const char* filename);

    /** List UFS files matching a pattern.
     *  Writes the raw AT+QFLST response into outBuf.
     *  @param pattern  Glob pattern, e.g. "*" or "*.bin"
     *  @param outBuf   Caller-provided buffer for the response
     *  @param bufSize  Size of outBuf in bytes
     *  @return true if any response was received */
    bool listFiles(const char* pattern, char* outBuf, size_t bufSize);

    /** Open a UFS file. Modes: 0=read, 1=write (create/truncate), 2=append.
     *  @return file handle (>=0) on success, -1 on error */
    int openFile(const char* filename, uint8_t mode);

    /** Close an open file handle.
     *  @return true on success */
    bool closeFile(int handle);

    /** Seek within an open file.
     *  @param whence  0=from start, 1=from current, 2=from end
     *  @return true on success */
    bool seekFile(int handle, uint32_t offset, uint8_t whence);

    /** Write raw bytes to an open file handle.
     *  @param data    Buffer to write
     *  @param len     Number of bytes to write
     *  @return true on success */
    bool writeFile(int handle, const uint8_t* data, uint32_t len);

private:
    CM_BG96& _modem;
    Stream*  _debug;
    char     _buf[512];    // AT response buffer
    char     _cmd[256];    // AT command build buffer (URL can be ~200 chars)

    int  _setUrl(const char* url);  // AT+QHTTPURL flow; returns 0 on success
    int  _parseHttpStatus(const char* urcTag);
    void _log(const char* msg);
};
