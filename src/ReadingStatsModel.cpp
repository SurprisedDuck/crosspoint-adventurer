#include "ReadingStatsModel.h"

uint32_t cappedDwellSeconds(unsigned long startMs, unsigned long nowMs) {
  if (nowMs <= startMs) {
    return 0;
  }
  const unsigned long elapsedMs = nowMs - startMs;
  uint32_t seconds = static_cast<uint32_t>(elapsedMs / 1000UL);
  if (seconds > kMaxPageDwellSeconds) {
    seconds = kMaxPageDwellSeconds;
  }
  return seconds;
}

BookStat* ReadingStatsModel::find(const std::string& path) {
  for (auto& b : books) {
    if (b.path == path) {
      return &b;
    }
  }
  return nullptr;
}

const BookStat* ReadingStatsModel::find(const std::string& path) const {
  for (const auto& b : books) {
    if (b.path == path) {
      return &b;
    }
  }
  return nullptr;
}

BookStat& ReadingStatsModel::touch(const std::string& path) {
  for (std::size_t i = 0; i < books.size(); ++i) {
    if (books[i].path == path) {
      BookStat moved = books[i];
      books.erase(books.begin() + i);
      books.push_back(moved);
      return books.back();
    }
  }
  if (books.size() >= kMaxBookStats) {
    books.erase(books.begin());  // evict oldest
  }
  BookStat fresh;
  fresh.path = path;
  books.push_back(fresh);
  return books.back();
}

void ReadingStatsModel::applyReadingTime(const std::string& path, uint32_t seconds, uint32_t pages) {
  totalSeconds += seconds;
  totalPages += pages;
  BookStat& b = touch(path);
  b.secondsRead += seconds;
  b.pagesRead += pages;
}

void ReadingStatsModel::markFinished(const std::string& path) {
  BookStat& b = touch(path);
  if (!b.finished) {
    b.finished = true;
    ++booksFinished;
  }
}
