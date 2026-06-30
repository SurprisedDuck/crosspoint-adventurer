#pragma once

#include <I18n.h>
#include <esp_system.h>  // esp_random() — hardware RNG, non-deterministic at boot

#include <cstddef>

// Boot-screen flavor lines (themed "loading" quips). Returns a localized line at
// random. esp_random() is used (not Arduino random()) because it is hardware-
// backed and needs no randomSeed(): random() is deterministic at boot without a
// seed, which would show the same line every power-on. The StrId table is a
// runtime value, so this uses I18N.get(id) directly rather than the tr() macro
// (tr() hardcodes the StrId:: prefix on a literal and cannot take a variable).
inline const char* randomFlavorLine() {
  static const StrId kLines[] = {
      StrId::STR_FLAVOR_0, StrId::STR_FLAVOR_1, StrId::STR_FLAVOR_2,
      StrId::STR_FLAVOR_3, StrId::STR_FLAVOR_4,
  };
  constexpr std::size_t n = sizeof(kLines) / sizeof(kLines[0]);
  return I18N.get(kLines[esp_random() % n]);
}
