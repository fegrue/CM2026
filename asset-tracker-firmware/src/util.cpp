#include "util.h"

void halt(const char* reason) {
    Serial.println();
    Serial.print("FEHLER: ");
    Serial.println(reason);
    Serial.println("Board neu starten, um es erneut zu versuchen.");
    while (true) delay(1000);
}

// snprintf kann auf dem SAMD21 kein %f -> Float von Hand formatieren
void formatFloat(char* buf, size_t len, float val) {
    long whole = (long)val;
    long frac  = (long)(fabsf(val - (float)whole) * 10000.0f + 0.5f);
    if (val < 0.0f && whole == 0)
        snprintf(buf, len, "-0.%04ld", frac);
    else
        snprintf(buf, len, "%ld.%04ld", whole, frac);
}
