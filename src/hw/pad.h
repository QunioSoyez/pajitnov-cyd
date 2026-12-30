#pragma once

#include <stdint.h>

#include "../core/input.h"

void padBegin();
PadState padRead();
void padForget();  // drop the current controller and allow a new one to pair

// Raw values, for the proof test only
uint16_t padRawButtons();
uint16_t padRawMisc();
