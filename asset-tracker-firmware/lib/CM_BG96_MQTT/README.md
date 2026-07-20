# CM_BG96_MQTT

MQTT 3.1.1 publish/subscribe over the **Quectel BG96** cellular modem (LTE-M / NB-IoT / GSM).  
Requires **CM_BG96** (AT core library). Target board: **Arduino MKR Zero** (ATSAMD21).

---

## Quick Start

```cpp
#include <CM_BG96.h>
#include <CM_BG96_MQTT.h>

CM_BG96      modem;
CM_BG96_MQTT mqtt(modem);

void setup() {
    modem.powerOn();
    modem.setAPN("iot.1nce.net");
    modem.waitForRegistration();
    modem.activateContext();

    mqtt.connect("broker.example.com", 1883, modem.getIMEI(), "user", "pass");
    mqtt.publish("test/hello", "Hello from BG96!");
    mqtt.disconnect();

    modem.deactivateContext();
    modem.powerOff();
}
void loop() {}
```

---

## API Reference

### Session

| Method | Description |
|--------|-------------|
| `bool connect(broker, port, clientId, user=nullptr, pass=nullptr)` | Open TCP + authenticate. user/pass optional (anonymous). |
| `bool disconnect()` | Disconnect from broker and close TCP socket. |

### Publish

| Method | Description |
|--------|-------------|
| `bool publish(topic, payload, qos=0)` | Publish payload. QoS 0 = fire-and-forget, QoS 1 = at-least-once. |

### Subscribe

| Method | Description |
|--------|-------------|
| `bool subscribe(topic, callback)` | Subscribe and register callback. One callback stored. |
| `bool unsubscribe(topic)` | Unsubscribe from topic. |
| `void loop()` | Call from `loop()` — fires callback on each incoming message. |

#### Callback signature

```cpp
void onMessage(const char* topic, const char* payload) {
    // topic and payload are valid only during this call
}
mqtt.subscribe("sensors/#", onMessage);
```

### Debug

```cpp
mqtt.setDebugStream(&Serial); // call before connect()
```

---

## How It Works

`connect()` calls `AT+QMTOPEN` (TCP to broker) then `AT+QMTCONN` (MQTT auth).  
`publish()` calls `AT+QMTPUB` to get the `>` prompt, then sends `payload + CTRL-Z`.  
`loop()` reads `Serial1` bytes directly (without flushing) and parses `+QMTRECV:` URCs.

---

## Examples

| Sketch | Description |
|--------|-------------|
| `01_Connect_Publish` | Power on → register → publish one message → power off |
| `02_Subscribe_Receive` | Connect → subscribe → call `loop()` to receive messages |

---

## Common Pitfalls

- **`connect()` returns false**: Ensure `modem.activateContext()` succeeded first. The IP context must be up before opening an MQTT TCP connection.
- **`loop()` never fires callback**: Call it frequently from `loop()`. If you block for >30 s the broker may time out the KEEP-ALIVE and drop the session.
- **`publish()` returns false on `>` timeout**: The broker TCP connection may have dropped. Call `disconnect()` and `connect()` again to re-establish.
- **Incoming messages lost during `publish()`**: `sendAT()` flushes Serial1 before each AT command. Keep `publish()` calls short and call `loop()` often between publishes.
- **Topic/payload corrupted in callback**: Do not store the raw `const char*` pointers — copy the strings if you need them after the callback returns.

---

## AT Command Reference

Quectel BG96 MQTT Application Note:  
`https://www.quectel.com/wp-content/uploads/2020/09/Quectel_BG96_MQTT_Application_Note_V1.2.pdf`
