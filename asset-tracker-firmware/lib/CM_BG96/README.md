# CM_BG96

Arduino AT-command core library for the **Quectel BG96** cellular modem (LTE-M / NB-IoT / GSM).  
Target board: **Arduino MKR Zero** (ATSAMD21), UART on `Serial1`.

This library is the **foundation** for:
- `CM_BG96_MQTT` — MQTT publish/subscribe
- `CM_BG96_GNSS` — GPS fix + AGPS
- `CM_BG96_HTTP` — HTTP GET/POST + file system

---

## Wiring (MKR Zero → BG96)

| MKR Zero    | BG96 Pin     | Purpose              |
|-------------|-------------|----------------------|
| Pin 2       | ENABLE_PWR  | Modem power switch   |
| Pin 4       | PWRK        | Power key            |
| Pin 5       | RESET_N     | Hardware reset       |
| TX1 (Pin 0) | RXD         | UART transmit        |
| RX1 (Pin 1) | TXD         | UART receive         |
| GND         | GND         | Ground               |

---

## Quick Start

```cpp
#include <CM_BG96.h>

CM_BG96 modem;

void setup() {
    Serial.begin(115200);
    while (!Serial);

    modem.setDebugStream(&Serial); // optional — prints all AT traffic

    if (!modem.powerOn()) {
        Serial.println("BG96 not responding!");
        while (1);
    }

    Serial.println(modem.getIMEI());
    modem.powerOff();
}

void loop() {}
```

---

## API Reference

### Power

| Method | Description |
|--------|-------------|
| `bool powerOn()` | Power on, wait for AT response, fetch IMEI/firmware/SIM |
| `bool powerOff()` | Send AT+QPOWD=1, cut power rail |
| `bool reset()` | Hardware reset via RESET pin, clears init state |

### Identity (pointers into internal buffer — valid until next call)

| Method | Returns |
|--------|---------|
| `const char* getIMEI()` | 15-digit IMEI |
| `const char* getFirmware()` | Firmware version string |
| `const char* getSimId()` | SIM ICCID |
| `bool getTime(CM_BG96_Time& t)` | Fills struct with YY/MM/DD HH:MM:SS |

### Network

| Method | Description |
|--------|-------------|
| `bool setNetworkMode(CM_BG96_NetMode)` | `AUTO`, `LTE_M`, `GSM`, `NB_IOT` — restarts modem |
| `bool setAPN(const char*)` | Set PDP context APN |
| `bool activateContext()` | Bring up IP (AT+QIACT=1) |
| `bool deactivateContext()` | Drop IP (AT+QIDEACT=1) |
| `bool waitForRegistration(maxTries=90)` | Poll until registered, 2s per try |
| `int getSignalQuality()` | AT+CSQ RSSI value (0–31, 99=unknown) |
| `bool getServingCell(CM_BG96_CellInfo&)` | Fill struct with access, MCC, MNC, cell ID, LAC/TAC |

### Raw AT access

```cpp
char buf[1024];
modem.sendAT("AT+COPS?", buf, sizeof(buf), 1000);
Serial.println(buf);
if (CM_BG96::isOK(buf, strlen(buf))) { /* response was OK */ }
```

`sendAT()` flushes the RX buffer before each call — no stale data issues.  
`isOK()` checks whether the response ends with `'0'` (ATV0 numeric OK code).

### Debug

```cpp
modem.setDebugStream(&Serial); // call before powerOn()
```

Every `sendAT()` call prints `>> cmd | << response` to the debug stream.

---

## Sub-library Usage Pattern

All sub-libraries take a `CM_BG96&` reference:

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
    mqtt.connect("broker.example.com", 1883, "user", "pass", modem.getIMEI());
    mqtt.publish("test/topic", "hello");
    mqtt.disconnect();
    modem.deactivateContext();
    modem.powerOff();
}
```

---

## Examples

| Sketch | Description |
|--------|-------------|
| `01_PowerOn_GetIMEI` | Minimal power-on + identity read |
| `02_Send_AT_Command` | Raw `sendAT()` for any AT command |
| `03_Network_Connect` | LTE-M registration + serving cell info |

---

## Common Pitfalls

- **`powerOn()` returns false**: Check that `ENABLE_PWR_BG96` (Pin 2) is actually switching the modem power rail. Verify UART wiring (TX↔RX crossed).
- **Always sees year 80 in `getTime()`**: The BG96 needs network registration to sync time via NITZ. Call `waitForRegistration()` first.
- **`setNetworkMode()` is slow**: It restarts the modem — takes ~8 seconds. Only call when you need to change the RAT.
- **`activateContext()` fails**: The SIM's APN must be set first with `setAPN()`, and the module must be registered on the network.

---

## AT Command Reference

Quectel BG96 AT Commands Manual (v2.3):  
`https://www.quectel.com/wp-content/uploads/2020/09/Quectel_BG96_AT_Commands_Manual_V2.3.pdf`
