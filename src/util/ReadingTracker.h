#pragma once
#include <cstdint>
#include <string>

// Owns reading-session timing. Singleton so "current session" survives across
// opening/closing the reader within one wake; RAM-only session totals reset on
// reboot/deep-sleep (matches the X4, which has no reliable wall clock).
// Per-book/global totals are flushed to ReadingStatsStore (which persists).
class ReadingTracker {
  static ReadingTracker instance;
  ReadingTracker() = default;

  std::string currentBook;
  bool active = false;       // a page is currently being timed
  unsigned long pageStartMs = 0;
  uint32_t pendingSeconds = 0;  // accrued but not yet flushed to the store
  uint32_t pendingPages = 0;
  int turnsSinceFlush = 0;

  uint32_t sessionSecondsTotal = 0;  // RAM-only, since wake
  uint32_t sessionPagesTotal = 0;

  static constexpr int kFlushEveryNTurns = 5;

  void accruePage();  // add capped dwell of the current page to pending + session
  void flush();       // push pending into READING_STATS, reset pending

 public:
  ReadingTracker(const ReadingTracker&) = delete;
  ReadingTracker& operator=(const ReadingTracker&) = delete;
  static ReadingTracker& getInstance() { return instance; }

  void beginSession(const std::string& bookPath);  // reader onEnter
  void countPageTurn();                             // forward page turn
  void pauseSession();                              // sub-activity opened
  void resumeSession();                             // sub-activity closed
  void endSession();                                // reader onExit (flushes)
  void markBookFinished(const std::string& bookPath);

  uint32_t getSessionSeconds() const { return sessionSecondsTotal; }
  uint32_t getSessionPages() const { return sessionPagesTotal; }
};

#define READING_TRACKER ReadingTracker::getInstance()
