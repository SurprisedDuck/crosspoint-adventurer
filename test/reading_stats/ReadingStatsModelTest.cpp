#include <gtest/gtest.h>

#include "ReadingStatsModel.h"

TEST(DwellHelper, NormalElapsedIsSeconds) {
  EXPECT_EQ(cappedDwellSeconds(1000, 1000 + 42000), 42u);  // 42s
}

TEST(DwellHelper, CapsLongIdleAtMax) {
  EXPECT_EQ(cappedDwellSeconds(0, 100u * 60u * 1000u), kMaxPageDwellSeconds);  // 100 min -> cap
}

TEST(DwellHelper, ZeroOrBackwardClockIsZero) {
  EXPECT_EQ(cappedDwellSeconds(5000, 5000), 0u);
  EXPECT_EQ(cappedDwellSeconds(5000, 4000), 0u);  // millis() wrap / backward -> 0
}

TEST(StatsModel, AccumulatesGlobalAndPerBook) {
  ReadingStatsModel m;
  m.applyReadingTime("/a.epub", 60, 2);
  m.applyReadingTime("/a.epub", 30, 1);
  m.applyReadingTime("/b.epub", 10, 1);
  EXPECT_EQ(m.totalSeconds, 100u);
  EXPECT_EQ(m.totalPages, 4u);
  const BookStat* a = m.find("/a.epub");
  ASSERT_NE(a, nullptr);
  EXPECT_EQ(a->secondsRead, 90u);
  EXPECT_EQ(a->pagesRead, 3u);
}

TEST(StatsModel, MarkFinishedCountsOncePerBook) {
  ReadingStatsModel m;
  m.applyReadingTime("/a.epub", 10, 1);
  m.markFinished("/a.epub");
  m.markFinished("/a.epub");  // idempotent
  EXPECT_EQ(m.booksFinished, 1u);
  EXPECT_TRUE(m.find("/a.epub")->finished);
}

TEST(StatsModel, EvictsOldestBeyondCap) {
  ReadingStatsModel m;
  for (uint32_t i = 0; i < kMaxBookStats + 5; ++i) {
    m.applyReadingTime("/book" + std::to_string(i) + ".epub", 1, 1);
  }
  EXPECT_EQ(m.books.size(), kMaxBookStats);
  // The very first books were evicted; the most recent remain.
  EXPECT_EQ(m.find("/book0.epub"), nullptr);
  EXPECT_NE(m.find("/book" + std::to_string(kMaxBookStats + 4) + ".epub"), nullptr);
  // Global totals are NOT lost on eviction.
  EXPECT_EQ(m.totalSeconds, kMaxBookStats + 5);
}
