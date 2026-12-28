#pragma once

#include <stddef.h>
#include <stdint.h>

void rs485Begin();
bool rs485PollLine(char* output, size_t outputSize);
bool rs485PollByte(uint8_t& output);
void rs485Send(const char* message);
void rs485SendBytes(const uint8_t* data, size_t length);
