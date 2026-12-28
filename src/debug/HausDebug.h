#pragma once

#ifdef HAUS_DEBUG
#include <Arduino.h>

#define DEBUG_BEGIN() Serial.begin(115200)
#define DEBUG_PRINT(...) Serial.printf(__VA_ARGS__)
#define DEBUG_PRINTLN(...) Serial.println(__VA_ARGS__)
#else
#define DEBUG_BEGIN() ((void)0)
#define DEBUG_PRINT(...) ((void)0)
#define DEBUG_PRINTLN(...) ((void)0)
#endif
