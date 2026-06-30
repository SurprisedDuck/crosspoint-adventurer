#include "ReaderRank.h"

const uint32_t kReaderRankThresholdsSeconds[kReaderRankCount] = {
    0,        // Squire
    3600,     // Scout        (1h)
    18000,    // Adventurer   (5h)
    54000,    // Veteran      (15h)
    144000,   // Hero         (40h)
    360000,   // Champion     (100h)
    900000,   // Grandmaster  (250h)
    1800000,  // Legend       (500h)
};

uint8_t readerRankIndex(uint32_t totalSeconds) {
  uint8_t rank = 0;
  for (uint8_t i = 0; i < kReaderRankCount; ++i) {
    if (totalSeconds >= kReaderRankThresholdsSeconds[i]) {
      rank = i;
    }
  }
  return rank;
}
