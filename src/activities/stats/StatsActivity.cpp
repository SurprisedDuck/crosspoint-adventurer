#include "activities/stats/StatsActivity.h"

#include <GfxRenderer.h>
#include <I18n.h>

#include <array>
#include <cstdio>
#include <string>

#include "ReadingStatsStore.h"
#include "ReaderRank.h"
#include "components/UITheme.h"
#include "fontIds.h"
#include "util/ReadingTracker.h"

namespace {
// Rows: 0 Rank, 1 Total time, 2 Total pages, 3 Books finished, 4 This session.
constexpr int kRowCount = 5;

std::string formatDuration(uint32_t seconds) {
  const uint32_t h = seconds / 3600;
  const uint32_t m = (seconds % 3600) / 60;
  char buf[24];
  snprintf(buf, sizeof(buf), "%luh %lum", static_cast<unsigned long>(h), static_cast<unsigned long>(m));
  return std::string(buf);
}

StrId rankNameId(uint8_t index) {
  static const std::array<StrId, kReaderRankCount> kNames = {
      StrId::STR_RANK_0, StrId::STR_RANK_1, StrId::STR_RANK_2, StrId::STR_RANK_3,
      StrId::STR_RANK_4, StrId::STR_RANK_5, StrId::STR_RANK_6, StrId::STR_RANK_7};
  if (index >= kReaderRankCount) {
    index = kReaderRankCount - 1;
  }
  return kNames[index];
}
}  // namespace

void StatsActivity::onEnter() {
  Activity::onEnter();
  selectedIndex = 0;
  requestUpdate();
}

void StatsActivity::onExit() { Activity::onExit(); }

void StatsActivity::loop() {
  if (mappedInput.wasPressed(MappedInputManager::Button::Back)) {
    finish();
    return;
  }
  buttonNavigator.onNextRelease([this] {
    selectedIndex = ButtonNavigator::nextIndex(selectedIndex, kRowCount);
    requestUpdate();
  });
  buttonNavigator.onPreviousRelease([this] {
    selectedIndex = ButtonNavigator::previousIndex(selectedIndex, kRowCount);
    requestUpdate();
  });
}

void StatsActivity::render(RenderLock&&) {
  renderer.clearScreen();
  const auto metrics = UITheme::getInstance().getMetrics();
  const auto pageWidth = renderer.getScreenWidth();
  const auto pageHeight = renderer.getScreenHeight();

  GUI.drawHeader(renderer, Rect{0, metrics.topPadding, pageWidth, metrics.headerHeight}, tr(STR_STATS));

  const ReadingStatsModel& m = READING_STATS.getModel();
  const uint8_t rank = readerRankIndex(m.totalSeconds);

  // Big rank banner in the display font (Phase 1 font).
  // rankNameId() returns a runtime StrId, so resolve it via I18N.get() rather than the
  // tr() macro (which only accepts a literal key name it textually prefixes with StrId::).
  const int bannerY = metrics.topPadding + metrics.headerHeight + metrics.verticalSpacing;
  renderer.drawCenteredText(MEDIEVALSHARP_28_FONT_ID, bannerY, I18N.get(rankNameId(rank)), true);

  const int contentTop = bannerY + 44 + metrics.verticalSpacing;
  const int contentHeight = pageHeight - contentTop - metrics.buttonHintsHeight - metrics.verticalSpacing * 2;

  GUI.drawList(
      renderer, Rect{0, contentTop, pageWidth, contentHeight}, kRowCount, selectedIndex,
      [](int index) -> std::string {
        switch (index) {
          case 0: return tr(STR_STAT_RANK);
          case 1: return tr(STR_STAT_TOTAL_TIME);
          case 2: return tr(STR_STAT_TOTAL_PAGES);
          case 3: return tr(STR_STAT_BOOKS_FINISHED);
          case 4: return tr(STR_STAT_SESSION);
          default: return "";
        }
      },
      nullptr, nullptr,
      [&m, rank](int index) -> std::string {
        char buf[24];
        switch (index) {
          case 0: return I18N.get(rankNameId(rank));
          case 1: return formatDuration(m.totalSeconds);
          case 2: snprintf(buf, sizeof(buf), "%lu", static_cast<unsigned long>(m.totalPages)); return buf;
          case 3: snprintf(buf, sizeof(buf), "%lu", static_cast<unsigned long>(m.booksFinished)); return buf;
          case 4: return formatDuration(READING_TRACKER.getSessionSeconds());
          default: return "";
        }
      },
      true);

  const auto labels = mappedInput.mapLabels(tr(STR_BACK), "", tr(STR_DIR_UP), tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
  renderer.displayBuffer();
}
