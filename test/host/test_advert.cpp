#include <cstdio>
#include <cstring>

#include "core/advert.h"

static int failed = 0;
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); failed++; } } while (0)

static size_t make(uint8_t* e, const uint8_t* data, uint8_t len) {
  memset(e, 0xAB, kAdvertHeader);
  e[11] = len;
  if (len) memcpy(e + kAdvertHeader, data, len);
  return kAdvertHeader + len;
}

int main() {
  uint8_t e[80], out[80];
  const uint8_t gamepad[] = {0x03, 0x19, 0xC4, 0x03};

  // Empty report: the gamepad entry is added, header kept.
  size_t n = addGamepadAppearance(e, make(e, nullptr, 0), out, sizeof(out));
  CHECK(n == 16);
  CHECK(out[11] == 4);
  CHECK(memcmp(out, e, 11) == 0);
  CHECK(memcmp(out + 12, gamepad, 4) == 0);

  // Flags only: kept, with the gamepad entry after them.
  const uint8_t flags[] = {0x02, 0x01, 0x06};
  n = addGamepadAppearance(e, make(e, flags, 3), out, sizeof(out));
  CHECK(n == 19 && out[11] == 7);
  CHECK(memcmp(out + 12, flags, 3) == 0 && memcmp(out + 15, gamepad, 4) == 0);

  // Already has an appearance: left alone.
  const uint8_t both[] = {0x02, 0x01, 0x06, 0x03, 0x19, 0xC1, 0x03};
  CHECK(addGamepadAppearance(e, make(e, both, 7), out, sizeof(out)) == 0);

  // Malformed or too big.
  make(e, flags, 3);
  CHECK(addGamepadAppearance(e, 5, out, sizeof(out)) == 0);
  CHECK(addGamepadAppearance(e, 14, out, sizeof(out)) == 0);
  CHECK(addGamepadAppearance(e, 15, out, 18) == 0);
  const uint8_t overrun[] = {0x09, 0x01, 0x06};
  CHECK(addGamepadAppearance(e, make(e, overrun, 3), out, sizeof(out)) == 0);

  // Zero padding ends the data.
  const uint8_t padded[] = {0x02, 0x01, 0x06, 0x00, 0x00};
  n = addGamepadAppearance(e, make(e, padded, 5), out, sizeof(out));
  CHECK(n == 19 && out[11] == 7 && memcmp(out + 15, gamepad, 4) == 0);

  printf(failed ? "%d FAILED\n" : "advert: all passed\n", failed);
  return failed != 0;
}
