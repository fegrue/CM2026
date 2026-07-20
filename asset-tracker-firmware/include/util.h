#pragma once

#include <Arduino.h>

void halt(const char* reason);
void formatFloat(char* buf, size_t len, float val);
