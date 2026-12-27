#pragma once

#include <stddef.h>

void rs485Begin();
bool rs485PollLine(char* output, size_t outputSize);
void rs485Send(const char* message);
