#include "AdventurerTheme.h"

#include <GfxRenderer.h>

#include "CrossPointSettings.h"
#include "components/UITheme.h"
#include "fontIds.h"

void AdventurerTheme::drawHeader(const GfxRenderer& renderer, Rect rect, const char* title,
                                 const char* subtitle) const {
  // --- Battery (copied verbatim from BaseTheme::drawHeader) ---
  // Hide last battery draw
  constexpr int maxBatteryWidth = 80;
  renderer.fillRect(rect.x + rect.width - maxBatteryWidth, rect.y + 5, maxBatteryWidth,
                    AdventurerMetrics::values.batteryHeight + 10, false);

  const bool showBatteryPercentage =
      SETTINGS.hideBatteryPercentage != CrossPointSettings::HIDE_BATTERY_PERCENTAGE::HIDE_ALWAYS;
  // Position icon at right edge, drawBatteryRight will place text to the left
  const int batteryX = rect.x + rect.width - 12 - AdventurerMetrics::values.batteryWidth;
  drawBatteryRight(
      renderer,
      Rect{batteryX, rect.y + 5, AdventurerMetrics::values.batteryWidth, AdventurerMetrics::values.batteryHeight},
      showBatteryPercentage);

  // --- Ornate title in the MedievalSharp display font ---
  if (title) {
    const int padding = rect.width - batteryX + AdventurerMetrics::values.batteryWidth;
    const int maxTitleWidth =
        rect.width - padding * 2 - AdventurerMetrics::values.contentSidePadding * 2;
    auto truncatedTitle = renderer.truncatedText(MEDIEVALSHARP_18_FONT_ID, title, maxTitleWidth);
    renderer.drawCenteredText(MEDIEVALSHARP_18_FONT_ID, rect.y + 4, truncatedTitle.c_str(), true);
  }

  // --- Decorative 1-bit frame rule under the header (carved double line + end ticks) ---
  const int ruleY = rect.y + rect.height - 6;
  const int left = rect.x + AdventurerMetrics::values.contentSidePadding;
  const int right = rect.x + rect.width - AdventurerMetrics::values.contentSidePadding - 1;
  renderer.drawLine(left, ruleY, right, ruleY, 2, true);     // thick primary rule
  renderer.drawLine(left, ruleY + 4, right, ruleY + 4, true);  // thin secondary rule
  // Short vertical end ticks framing the rule
  renderer.drawLine(left, ruleY - 3, left, ruleY + 7, true);
  renderer.drawLine(right, ruleY - 3, right, ruleY + 7, true);

  // --- Subtitle (matches BaseTheme footer placement) ---
  if (subtitle) {
    constexpr int subtitleY = 738;
    auto truncatedSubtitle = renderer.truncatedText(
        SMALL_FONT_ID, subtitle, rect.width - AdventurerMetrics::values.contentSidePadding * 2,
        EpdFontFamily::REGULAR);
    const int truncatedSubtitleWidth = renderer.getTextWidth(SMALL_FONT_ID, truncatedSubtitle.c_str());
    renderer.drawText(SMALL_FONT_ID,
                      rect.x + rect.width - AdventurerMetrics::values.contentSidePadding - truncatedSubtitleWidth,
                      subtitleY, truncatedSubtitle.c_str(), true);
  }
}
