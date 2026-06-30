#include <gtest/gtest.h>

#include "ReaderRank.h"

TEST(ReaderRank, ZeroIsLowestRank) {
  EXPECT_EQ(readerRankIndex(0), 0);
}

TEST(ReaderRank, BoundariesMapToExpectedRank) {
  EXPECT_EQ(readerRankIndex(3599), 0);       // just under 1h
  EXPECT_EQ(readerRankIndex(3600), 1);       // 1h -> Scout
  EXPECT_EQ(readerRankIndex(18000), 2);      // 5h -> Adventurer
  EXPECT_EQ(readerRankIndex(54000), 3);      // 15h -> Veteran
  EXPECT_EQ(readerRankIndex(144000), 4);     // 40h -> Hero
  EXPECT_EQ(readerRankIndex(360000), 5);     // 100h -> Champion
  EXPECT_EQ(readerRankIndex(900000), 6);     // 250h -> Grandmaster
  EXPECT_EQ(readerRankIndex(1800000), 7);    // 500h -> Legend
}

TEST(ReaderRank, AboveTopStaysAtLegend) {
  EXPECT_EQ(readerRankIndex(99999999u), 7);
}

TEST(ReaderRank, CountMatchesThresholdTable) {
  EXPECT_EQ(kReaderRankCount, 8);
}
