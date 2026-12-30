#pragma once

#include <stdint.h>

// The best score, kept on the board through power-off and normal flashing.
uint32_t storeLoadBest();
void storeSaveBest(uint32_t score);
