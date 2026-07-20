# CM_BG96_HTTP

HTTP GET/POST and **UFS** (User File System) file operations via the **Quectel BG96** cellular modem.  
Requires **CM_BG96** (AT core library). Target board: **Arduino MKR Zero** (ATSAMD21).

---

## Quick Start

```cpp
#include <CM_BG96.h>
#include <CM_BG96_HTTP.h>

CM_BG96      modem;
CM_BG96_HTTP http(modem);

void setup() {
    modem.powerOn();
    modem.setAPN("iot.1nce.net");
    modem.waitForRegistration();
    modem.activateContext();

    http.begin();  // configure HTTP stack

    int status = http.get("http://example.com/data.bin", "UFS:data.bin");
    // status == 200 means file saved to UFS
}
void loop() {}
```

---

## API Reference

### Lifecycle

| Method | Description |
|--------|-------------|
| `bool begin()` | Configure HTTP stack. Call once after `modem.activateContext()`. |

### HTTP

| Method | Description |
|--------|-------------|
| `int get(url, destFile, timeoutMs=80000)` | HTTP GET → saves body to UFS file. Returns HTTP status code or -1. |
| `int post(url, srcFile, timeoutMs=120000)` | HTTP POST from UFS file. Returns HTTP status code or -1. |

### UFS File Operations

| Method | Description |
|--------|-------------|
| `bool deleteFile(filename)` | Delete a UFS file |
| `bool listFiles(pattern, outBuf, bufSize)` | List files — writes raw AT response into caller's buffer |
| `int openFile(filename, mode)` | Open file. mode: 0=read, 1=write/create, 2=append. Returns handle or -1. |
| `bool closeFile(handle)` | Close file handle |
| `bool seekFile(handle, offset, whence)` | Seek. whence: 0=start, 1=current, 2=end |
| `bool writeFile(handle, data, len)` | Write binary data to open file handle |

---

## HTTP GET Example

```cpp
http.begin();

// Download and save to UFS
int status = http.get("http://example.com/firmware.bin", "UFS:fw.bin");
if (status == 200) {
    Serial.println("Downloaded OK");
}

// List UFS contents
char buf[512];
http.listFiles("*", buf, sizeof(buf));
Serial.println(buf);

http.deleteFile("UFS:fw.bin");
```

## HTTP POST Example

```cpp
// Write data to UFS first
int fh = http.openFile("UFS:data.csv", 1);  // 1 = write/create
const uint8_t csv[] = "t,v\r\n1000,42\r\n";
http.writeFile(fh, csv, sizeof(csv) - 1);
http.closeFile(fh);

// Upload
int status = http.post("http://example.com/api/upload", "UFS:data.csv");
http.deleteFile("UFS:data.csv");
```

---

## UFS Notes

- Maximum UFS size: ~10 MB (shared with other BG96 data)
- File paths use the `UFS:` prefix: `"UFS:myfile.bin"`
- `listFiles("*", buf, sizeof(buf))` returns raw `AT+QFLST` response
- Always `deleteFile()` old data before downloading to the same path
- `writeFile()` sends raw bytes directly over Serial1 after the CONNECT prompt

---

## Examples

| Sketch | Description |
|--------|-------------|
| `01_Download_File` | HTTP GET → save to UFS → list files → delete |
| `02_Upload_File` | Write CSV to UFS → HTTP POST → delete |

---

## Common Pitfalls

- **`begin()` must be called after `activateContext()`**: The HTTP context ID refers to the PDP context — it must be active.
- **`get()` returns -1 (not a 4xx/5xx code)**: The AT+QHTTPURL step timed out — check that the IP context is up and DNS resolves.
- **`writeFile()` returns false**: The modem sends CONNECT (`1\r\n`) to signal it's ready. If you don't see it, the file handle may be invalid or the modem is busy.
- **`post()` returns -1 on POSTFILE**: The source file must exist on UFS. Call `listFiles()` to verify before posting.
- **`listFiles()` buffer too small**: If the UFS has many files, the response can exceed your buffer. The output will be truncated. Use a larger buffer (≥512 bytes recommended).

---

## AT Command Reference

Quectel BG96 HTTP(S) AT Commands Manual:  
`https://www.quectel.com/wp-content/uploads/2021/03/Quectel_BG96_HTTP(S)_AT_Commands_Manual_V1.0.pdf`

Quectel BG96 FILE AT Commands Manual:  
`https://www.quectel.com/wp-content/uploads/2021/03/Quectel_BG96_FILE_AT_Commands_Manual_V1.0.pdf`
