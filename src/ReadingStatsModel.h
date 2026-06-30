#pragma once
#include <cstdint>
#include <string>
#include <vector>

// Per-page dwell longer than this is clamped, so leaving the device open on one
// page does not inflate reading time.
inline constexpr uint32_t kMaxPageDwellSeconds = 300;

// Most-recently-touched books retained for per-book stats. Global totals are
// never affected by eviction.
inline constexpr std::size_t kMaxBookStats = 64;

// Capped elapsed seconds between two millis() readings. Backward/equal -> 0
// (handles millis() wraparound and same-instant calls).
uint32_t cappedDwellSeconds(unsigned long startMs, unsigned long nowMs);

struct BookStat {
  std::string path;
  uint32_t secondsRead = 0;
  uint32_t pagesRead = 0;
  bool finished = false;
};

// Pure, host-testable. No Storage / ArduinoJson / millis() dependencies.
struct ReadingStatsModel {
  uint32_t totalSeconds = 0;
  uint32_t totalPages = 0;
  uint32_t booksFinished = 0;
  std::vector<BookStat> books;  // size <= kMaxBookStats, front = oldest

  // Adds time/pages to global totals and the book's entry (creating it, evicting
  // the oldest if at cap). Moves the touched book to the back (most-recent).
  void applyReadingTime(const std::string& path, uint32_t seconds, uint32_t pages);

  // Marks a book finished; increments booksFinished only on the first transition.
  void markFinished(const std::string& path);

  // Returns the entry for path, or nullptr.
  BookStat* find(const std::string& path);
  const BookStat* find(const std::string& path) const;

 private:
  BookStat& touch(const std::string& path);  // find-or-create + move-to-back + cap
};
