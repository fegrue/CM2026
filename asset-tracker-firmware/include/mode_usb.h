#pragma once

#include <stdint.h>
#include "mode_select.h"

#ifdef MODE_USB
void modeUsbEmit(int16_t rawX, int16_t rawY, int16_t rawZ);
#endif
