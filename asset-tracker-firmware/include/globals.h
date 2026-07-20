#pragma once

#include <CM_BG96.h>
#include <CM_BG96_MQTT.h>
#include <CM_BMA456.h>
#include "mode_select.h"

// ---------- globale Objekte ----------

#ifndef MODE_USB
extern CM_BG96      modem;
extern CM_BG96_MQTT mqtt;
#endif
extern CM_BMA456    accel;

// ---------- globaler Zustand ----------

extern unsigned long lastSampleMs;

#ifndef MODE_USB
extern unsigned long unixBase;   // Unix-Zeit zum Zeitpunkt der Synchronisation
extern unsigned long bootMs;     // millis() zu diesem Zeitpunkt
extern unsigned long packetNr;
#endif

#ifdef MODE_BATCH
struct Sample { int16_t x, y, z; };
extern Sample batch[TX_BATCH_SIZE];
extern uint8_t batchCount;
extern unsigned long batchT0;         // Unix-Zeit vom ersten Sample im Paket
extern unsigned long lastTxSampleMs;
#endif
