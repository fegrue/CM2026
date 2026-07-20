#pragma once

// ---------- Modus waehlen ----------
//
// Genau EINE der drei Zeilen aktiv lassen, die anderen zwei auskommentieren!
// (Der Compiler bricht unten mit einer Fehlermeldung ab, falls das nicht
// stimmt - dann versehentlich zwei Modi gleichzeitig an oder keiner an.)
//
//   MODE_BATCH  -> mehrere Messungen sammeln, dann als ein Paket per
//                  BG96/LTE-M senden (Standard)
//   MODE_SINGLE -> jede Messung sofort einzeln per BG96/LTE-M senden
//                  (einfacher, aber langsamer)
//   MODE_USB    -> kein BG96/LTE-M, nur "zeit,x,y,z" ueber USB/Serial
//                  ausgeben. Fuer den Fall dass Modem/SIM nicht gehen,
//                  wird von bridge/serial_to_mqtt.py abgeholt.

// #define MODE_BATCH
// #define MODE_SINGLE
#define MODE_USB

#if (defined(MODE_BATCH) + defined(MODE_SINGLE) + defined(MODE_USB)) != 1
#error "Genau einen der drei MODE_... oben aktivieren, nicht mehrere und nicht keinen!"
#endif

#ifdef MODE_BATCH
#define SEND_INTERVAL_MS      5000                        // wie oft gesendet wird (ms)
#define TX_BATCH_SIZE         6                            // Samples pro Paket
#define TX_SAMPLE_INTERVAL_MS (SEND_INTERVAL_MS / TX_BATCH_SIZE)

// Achtung: die Bibliothek CM_BG96_MQTT baut den AT-Sendebefehl in einem
// 256-Byte-Puffer (_cmd in CM_BG96_MQTT.h). Ist das JSON groesser, wird es
// dort einfach abgeschnitten, ohne Fehlermeldung -> kaputtes JSON am Broker.
// Deshalb TX_BATCH_SIZE nicht einfach hochsetzen ohne die Payload-Groesse
// neu zu pruefen (aktuell ca. 220-235 Byte bei 6 Samples).
static_assert(TX_BATCH_SIZE <= 6, "Payload wird sonst zu gross fuer den BG96-Sendepuffer (256 Byte)");
#endif
