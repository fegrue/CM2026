#pragma once

#include "mode_select.h"

#ifndef MODE_USB
bool connectMqtt();
void publishWithRetry(const char* payload);
#endif
