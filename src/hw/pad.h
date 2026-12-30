#pragma once

#include "../core/input.h"

void padBegin();
PadState padRead();
void padForget();  // drop the current controller and allow a new one to pair
