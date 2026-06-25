# CM_BG96_GNSS

GNSS fix acquisition and AGPS support using the **Quectel BG96**'s built-in GPS engine.  
Requires **CM_BG96** (AT core library). Target board: **Arduino MKR Zero** (ATSAMD21).

---

## Quick Start

```cpp
#include <CM_BG96.h>
#include <CM_BG96_GNSS.h>

CM_BG96      modem;
CM_BG96_GNSS gnss(modem);

void setup() {
    modem.powerOn();
    gnss.begin();           // start GPS engine

    CM_BG96_Fix fix;
    if (gnss.getFix(fix)) { // blocks up to 2.5 min
        Serial.println(fix.lat, 6);
        Serial.println(fix.lon, 6);
    }

    gnss.end();
    modem.powerOff();
}
void loop() {}
```

---

## Fix Data Structure

```cpp
struct CM_BG96_Fix {
    float   lat;      // Decimal degrees (positive = North)
    float   lon;      // Decimal degrees (positive = East)
    float   alt;      // Altitude above sea level (metres)
    float   speed;    // Speed over ground (km/h)
    float   hdop;     // Horizontal dilution of precision
    uint8_t nsat;     // Number of satellites used
    char    utc[12];  // UTC time "HHMMSS.ss"
};
```

---

## API Reference

### Lifecycle

| Method | Description |
|--------|-------------|
| `bool begin()` | Start the GPS engine (`AT+QGPS=1`) |
| `bool end()` | Stop the GPS engine (`AT+QGPSEND`) |

### Fix Acquisition

| Method | Description |
|--------|-------------|
| `bool getFix(CM_BG96_Fix& out, uint32_t timeoutMs = 150000)` | Poll for fix, fill struct on success. Returns false on timeout. |

### AGPS (Assisted GPS)

| Method | Description |
|--------|-------------|
| `bool enableAGPS(bool on)` | Enable / disable XTRA AGPS feature on the BG96 |
| `bool updateAssistanceData(const CM_BG96_Time& t)` | Download XTRA data over HTTP and inject into GPS engine |

AGPS reduces cold-fix time from ~90 s to ~5–15 s. Requires an active IP context and ~100 KB of data download.

#### AGPS sequence

```cpp
gnss.enableAGPS(true);
modem.activateContext();

CM_BG96_Time t;
modem.getTime(t);
gnss.updateAssistanceData(t);

modem.deactivateContext();

gnss.begin();                     // start AFTER AGPS injection
gnss.getFix(fix, 60000);          // 60 s timeout is usually enough
```

### Debug

```cpp
gnss.setDebugStream(&Serial); // call before begin()
```

---

## Examples

| Sketch | Description |
|--------|-------------|
| `01_Basic_GetFix` | Minimal fix — no network required |
| `02_AGPS_GetFix` | AGPS download for faster cold fix |

---

## Common Pitfalls

- **`begin()` returns false**: BG96 may report the engine is already running — this is harmless. Try calling `end()` first.
- **`getFix()` times out**: Ensure the GPS antenna is connected and has a clear outdoor sky view. Indoors almost never works.
- **`updateAssistanceData()` returns false on HTTPGET**: The IP context must be active (`modem.activateContext()`) before calling this. Also check that the SIM has a data plan.
- **AGPS not helping**: Make sure `modem.getTime()` returns a valid time (year != 80). The BG96 rejects XTRA data if the time reference is wrong.
- **`getFix()` returns stale fix**: The BG96 caches the last position. If you call `getFix()` immediately after `begin()`, you may get the previous position. Poll until `utc` changes if freshness matters.

---

## AT Command Reference

Quectel BG96 GNSS AT Commands Manual:  
`https://www.quectel.com/wp-content/uploads/2021/03/Quectel_BG96_GNSS_AT_Commands_Manual_V1.1.pdf`
