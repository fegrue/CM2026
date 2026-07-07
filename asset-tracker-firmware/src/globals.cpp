#include "globals.h"

#ifndef MODE_USB
CM_BG96      modem;
CM_BG96_MQTT mqtt(modem);
#endif
CM_BMA456    accel;

unsigned long lastSampleMs = 0;

#ifndef MODE_USB
unsigned long unixBase = 0;
unsigned long bootMs   = 0;
unsigned long packetNr = 0;
#endif

#ifdef MODE_BATCH
Sample batch[TX_BATCH_SIZE];
uint8_t batchCount = 0;
unsigned long batchT0 = 0;
unsigned long lastTxSampleMs = 0;
#endif
