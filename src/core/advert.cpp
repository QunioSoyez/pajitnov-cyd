#include "advert.h"

#include <string.h>

static const uint8_t kTypeAppearance = 0x19;
static const uint8_t kGamepad[] = {0x03, kTypeAppearance, 0xC4, 0x03};

size_t addGamepadAppearance(const uint8_t* event, size_t size, uint8_t* out, size_t outSize) {
  if (size < kAdvertHeader) return 0;
  const size_t dataEnd = kAdvertHeader + event[11];
  if (dataEnd > size) return 0;

  // Each entry is: length, type, value. A zero length means padding.
  size_t at = kAdvertHeader;
  while (at < dataEnd && event[at] != 0) {
    const size_t next = at + 1 + event[at];
    if (next > dataEnd) return 0;
    if (event[at + 1] == kTypeAppearance) return 0;
    at = next;
  }

  const size_t newSize = at + sizeof(kGamepad);
  if (newSize > outSize || newSize - kAdvertHeader > 255) return 0;
  memcpy(out, event, at);
  memcpy(out + at, kGamepad, sizeof(kGamepad));
  out[11] = newSize - kAdvertHeader;
  return newSize;
}
