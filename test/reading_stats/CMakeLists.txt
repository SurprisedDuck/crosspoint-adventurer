add_executable(ReadingStatsTest
  ReaderRankTest.cpp
  ${REPO_ROOT}/src/ReaderRank.cpp
)

target_include_directories(ReadingStatsTest PRIVATE
  ${REPO_ROOT}/src
)

target_link_libraries(ReadingStatsTest PRIVATE
  crosspoint_test_common
  GTest::gtest_main
)

gtest_discover_tests(ReadingStatsTest)
