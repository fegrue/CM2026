/*
 * CM_BG96_MQTT — MQTT 3.1.1 client over the Quectel BG96 cellular modem
 * Target: Arduino MKR Zero (ATSAMD21)
 *
 * Requires CM_BG96 (AT core library). Usage:
 *   CM_BG96      modem;
 *   CM_BG96_MQTT mqtt(modem);
 *
 *   modem.powerOn();
 *   modem.setAPN("iot.1nce.net");
 *   modem.waitForRegistration();
 *   modem.activateContext();
 *   mqtt.connect("broker.example.com", 1883, modem.getIMEI());
 *   mqtt.publish("sensors/temp", "22.5");
 */

#pragma once
#include <Arduino.h>
#include <CM_BG96.h>

class CM_BG96_MQTT {
public:
    /** @param modem  A powered-on, network-registered CM_BG96 instance */
    explicit CM_BG96_MQTT(CM_BG96& modem);

    /** Attach a debug stream to echo all AT traffic.
     *  Call before connect(). Example: mqtt.setDebugStream(&Serial); */
    void setDebugStream(Stream* s);

    // -------------------------------------------------------------------------
    // Session
    // -------------------------------------------------------------------------

    /** Open TCP connection to broker and authenticate.
     *  @param broker    Hostname or IP address
     *  @param port      TCP port (usually 1883)
     *  @param clientId  Unique client identifier (e.g. modem.getIMEI())
     *  @param user      Username (nullptr for anonymous)
     *  @param pass      Password (nullptr for anonymous)
     *  @return true on success */
    bool connect(const char* broker, uint16_t port, const char* clientId,
                 const char* user = nullptr, const char* pass = nullptr);

    /** Disconnect from broker and close TCP connection.
     *  @return true */
    bool disconnect();

    // -------------------------------------------------------------------------
    // Publish / Subscribe
    // -------------------------------------------------------------------------

    /** Publish a payload to a topic.
     *  @param topic    Full topic path, e.g. "sensors/temperature"
     *  @param payload  Message body (null-terminated string)
     *  @param qos      Quality of Service: 0 (fire-and-forget) or 1 (at least once)
     *  @return true if the broker acknowledged (or QoS 0 prompt received) */
    bool publish(const char* topic, const char* payload, uint8_t qos = 0);

    /** Subscribe to a topic and register a callback.
     *  Only one callback is stored — calling subscribe() again replaces it.
     *  @param topic  Full topic or wildcard (e.g. "control/#")
     *  @param cb     Called on each incoming message. topic and payload pointers
     *                are valid only for the duration of the callback.
     *  @return true on success */
    bool subscribe(const char* topic, void (*cb)(const char* topic, const char* payload));

    /** Unsubscribe from a topic.
     *  @return true on success */
    bool unsubscribe(const char* topic);

    /** Process incoming messages — call this from Arduino loop().
     *  Reads available bytes from Serial1 and fires the subscribe callback
     *  whenever a complete +QMTRECV: URC arrives. */
    void loop();

private:
    CM_BG96& _modem;
    Stream*  _debug;
    void (*_callback)(const char*, const char*);

    char     _buf[512];      // AT response buffer (no heap)
    char     _cmd[256];      // AT command build buffer
    char     _urcBuf[512];   // accumulates Serial1 bytes between loop() calls
    uint16_t _urcLen;

    bool _parseAndDispatch(char* recv);
    void _log(const char* msg);
};
