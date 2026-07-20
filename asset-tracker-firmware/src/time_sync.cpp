#include "time_sync.h"

#ifndef MODE_USB

#include <Arduino.h>
#include "globals.h"

unsigned long nowUnix() {
    if (unixBase == 0) return millis() / 1000;
    return unixBase + (millis() - bootMs) / 1000;
}

void syncTime() {
    Serial.print("[4/5] Uhrzeit synchronisieren");
    for (int i = 0; i < 8; i++) {
        delay(1500);
        Serial.print(".");

        char buf[64];
        modem.sendAT("AT+CCLK?", buf, sizeof(buf), 2000);
        const char* p = strchr(buf, '"');
        if (!p) continue;

        int yr, mo, dy, hr, mi, sc;
        if (sscanf(p + 1, "%d/%d/%d,%d:%d:%d", &yr, &mo, &dy, &hr, &mi, &sc) != 6) continue;
        if (yr == 80) continue;   // Modem hat noch keine Netzzeit

        // Datum -> Unix-Zeitstempel (Tage seit 1970 berechnen)
        int y = 2000 + yr - (mo <= 2 ? 1 : 0);
        long era = (y >= 0 ? y : y - 399) / 400;
        long yoe = y - era * 400;
        long doy = (153 * (mo + (mo > 2 ? -3 : 9)) + 2) / 5 + dy - 1;
        long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
        unixBase = (unsigned long)(era * 146097L + doe - 719468L) * 86400UL
                 + (unsigned long)(hr * 3600 + mi * 60 + sc);
        bootMs = millis();

        Serial.print(" OK  (20");
        Serial.print(yr); Serial.print("-");
        if (mo < 10) Serial.print("0"); Serial.print(mo); Serial.print("-");
        if (dy < 10) Serial.print("0"); Serial.print(dy);
        Serial.print("  Unix: "); Serial.print(unixBase);
        Serial.println(")");
        return;
    }
    Serial.println(" WARNUNG: keine Netzzeit erhalten!");
}

#endif
