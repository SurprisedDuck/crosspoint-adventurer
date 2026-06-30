#include "util/ReadingTracker.h"

#include <Arduino.h>  // millis()

#include "ReadingStatsModel.h"  // cappedDwellSeconds
#include "ReadingStatsStore.h"

ReadingTracker ReadingTracker::instance;

void ReadingTracker::accruePage() {
  if (!active) {
    return;
  }
  const uint32_t secs = cappedDwellSeconds(pageStartMs, millis());
  pendingSeconds += secs;
  sessionSecondsTotal += secs;
  pageStartMs = millis();
}

void ReadingTracker::flush() {
  if (!currentBook.empty() && (pendingSeconds > 0 || pendingPages > 0)) {
    READING_STATS.addReadingTime(currentBook, pendingSeconds, pendingPages);
  }
  pendingSeconds = 0;
  pendingPages = 0;
  turnsSinceFlush = 0;
}

void ReadingTracker::beginSession(const std::string& bookPath) {
  // If a different book was open, flush it first.
  if (active && !currentBook.empty() && currentBook != bookPath) {
    accruePage();
    flush();
  }
  currentBook = bookPath;
  pageStartMs = millis();
  active = true;
}

void ReadingTracker::countPageTurn() {
  if (!active) {
    return;
  }
  accruePage();              // bank the time spent on the page being left
  pendingPages += 1;
  sessionPagesTotal += 1;
  if (++turnsSinceFlush >= kFlushEveryNTurns) {
    flush();
  }
}

void ReadingTracker::pauseSession() {
  if (active) {
    accruePage();  // bank time so far; stop timing while suspended
    active = false;
  }
}

void ReadingTracker::resumeSession() {
  if (!currentBook.empty()) {
    pageStartMs = millis();
    active = true;
  }
}

void ReadingTracker::endSession() {
  accruePage();
  flush();
  active = false;
  currentBook.clear();
}

void ReadingTracker::markBookFinished(const std::string& bookPath) {
  READING_STATS.markFinished(bookPath);
}
