#include "store.h"

#include <Arduino.h>
#include <Preferences.h>

static const char* const kSpace = "pajitnov";
static const char* const kBest = "best";

uint32_t storeLoadBest() {
  Preferences prefs;
  if (!prefs.begin(kSpace)) return 0;
  const uint32_t best = prefs.getUInt(kBest, 0);
  prefs.end();
  return best;
}

void storeSaveBest(uint32_t score) {
  Preferences prefs;
  if (!prefs.begin(kSpace) || prefs.putUInt(kBest, score) == 0) {
    Serial.println("Could not save the best score");
  }
  prefs.end();
}
