#pragma once
#include <string>

#include "ReadingStatsModel.h"

class ReadingStatsStore;
namespace JsonSettingsIO {
bool loadReadingStats(ReadingStatsStore& store, const char* json);
}  // namespace JsonSettingsIO

class ReadingStatsStore {
  static ReadingStatsStore instance;
  ReadingStatsModel model;
  ReadingStatsStore() = default;

  friend bool JsonSettingsIO::loadReadingStats(ReadingStatsStore&, const char*);

 public:
  ReadingStatsStore(const ReadingStatsStore&) = delete;
  ReadingStatsStore& operator=(const ReadingStatsStore&) = delete;
  static ReadingStatsStore& getInstance() { return instance; }

  const ReadingStatsModel& getModel() const { return model; }

  // Mutators persist eagerly (callers debounce; see ReadingTracker).
  void addReadingTime(const std::string& path, uint32_t seconds, uint32_t pages);
  void markFinished(const std::string& path);

  bool saveToFile() const;
  bool loadFromFile();
};

#define READING_STATS ReadingStatsStore::getInstance()
