#pragma once
#include <cstdint>

// Flavor reader rank derived purely from cumulative reading seconds.
// Index 0 = lowest. The matching display names live in the i18n table and are
// mapped index -> StrId in StatsActivity (keeps this unit free of generated headers).
inline constexpr uint8_t kReaderRankCount = 8;

// Lower-bound thresholds in seconds, ascending, one per rank.
extern const uint32_t kReaderRankThresholdsSeconds[kReaderRankCount];

// Returns 0..kReaderRankCount-1: the highest rank whose threshold <= totalSeconds.
uint8_t readerRankIndex(uint32_t totalSeconds);
