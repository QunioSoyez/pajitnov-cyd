#pragma once

#include <stddef.h>
#include <stdint.h>

// A Bluetooth LE advertising report, as BTstack delivers it:
//   byte 11 = length of the advertising data, byte 12 onward = the data.
static const size_t kAdvertHeader = 12;

// Copies a report and adds "I am a gamepad" to it. Returns the new size, or 0
// if the report already says what it is, is malformed, or does not fit in out.
size_t addGamepadAppearance(const uint8_t* event, size_t size, uint8_t* out, size_t outSize);
