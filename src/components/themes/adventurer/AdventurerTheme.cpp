#include "AdventurerTheme.h"

#include <GfxRenderer.h>
#include <HalGPIO.h>

#include <algorithm>
#include <cstdint>
#include <string>

#include "CrossPointSettings.h"
#include "components/UITheme.h"
#include "components/icons/book.h"
#include "components/icons/d20.h"
#include "components/icons/folder.h"
#include "components/icons/key.h"
#include "components/icons/library.h"
#include "components/icons/recent.h"
#include "components/icons/scroll.h"
#include "fontIds.h"

namespace {
// All home-menu icons are 32x32 (matches BookIcon, FolderIcon, ... and DiceIcon).
constexpr int menuIconSize = 32;
constexpr int iconTextGap = 12;

// Maps the logical icon to its 32x32 bitmap. Only the icons that can appear in
// the home menu are handled; anything else falls through to no icon.
const uint8_t* adventurerMenuIcon(UIIcon icon) {
  switch (icon) {
    case UIIcon::Folder:
      return FolderIcon;
    case UIIcon::Recent:
      return RecentIcon;
    case UIIcon::Transfer:
      // A rolled scroll reads as "send/receive a document" in-theme.
      return ScrollIcon;
    case UIIcon::Settings:
      // A key reads as "configure/unlock" in-theme.
      return KeyIcon;
    case UIIcon::Library:
      return LibraryIcon;
    case UIIcon::Book:
      return BookIcon;
    case UIIcon::Dice:
      return DiceIcon;
    default:
      return nullptr;
  }
}

// Inward "L" flourishes tucked into each corner of a menu tile, echoing the
// full-screen parchment frame (see util/AdventurerFrame.h). Turns a plain
// rectangle into an illuminated-manuscript panel.
void drawPanelCorners(const GfxRenderer& renderer, int x, int y, int w, int h) {
  constexpr int inset = 4;  // gap between the tile border and the flourish
  constexpr int len = 8;    // arm length of each L
  const int l = x + inset;
  const int r = x + w - 1 - inset;
  const int t = y + inset;
  const int b = y + h - 1 - inset;

  renderer.drawLine(l, t, l + len, t, true);  // top-left
  renderer.drawLine(l, t, l, t + len, true);
  renderer.drawLine(r, t, r - len, t, true);  // top-right
  renderer.drawLine(r, t, r, t + len, true);
  renderer.drawLine(l, b, l + len, b, true);  // bottom-left
  renderer.drawLine(l, b, l, b - len, true);
  renderer.drawLine(r, b, r - len, b, true);  // bottom-right
  renderer.drawLine(r, b, r, b - len, true);
}
}  // namespace

void AdventurerTheme::fillBatteryIcon(const GfxRenderer& renderer, Rect rect, uint16_t percentage) const {
  const bool charging = gpio.isUsbConnected();
  const int maxFillWidth = rect.width - 5;
  const int fillHeight = rect.height - 4;
  if (maxFillWidth <= 0 || fillHeight <= 0) {
    return;
  }

  if (charging) {
    // Solid fill when charging so the lightning bolt stays visible.
    renderer.fillRect(rect.x + 2, rect.y + 2, maxFillWidth, fillHeight);
    drawBatteryLightningBolt(renderer, rect.x + 4, rect.y + 2);
    return;
  }

  // Proportional fill drawn as up to 3 chunky segments with 1px gaps.
  int filledWidth = percentage * maxFillWidth / 100;
  if (filledWidth < 1 && percentage > 0) {
    filledWidth = 1;
  }
  if (filledWidth > maxFillWidth) {
    filledWidth = maxFillWidth;
  }

  constexpr int kSegments = 3;
  const int segGap = 1;
  const int segWidth = std::max(1, (maxFillWidth - segGap * (kSegments - 1)) / kSegments);
  int drawn = 0;
  int x = rect.x + 2;
  for (int s = 0; s < kSegments && drawn < filledWidth; ++s) {
    int w = std::min(segWidth, filledWidth - drawn);
    if (w <= 0) {
      break;
    }
    renderer.fillRect(x, rect.y + 2, w, fillHeight);
    drawn += w;
    x += segWidth + segGap;
  }
}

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

    // --- Decorative carved double-rule under the title. Only drawn on titled
    // screens (Chronicle, Settings, ...); the home screen passes a null title
    // and stays clean under the battery. ---
    const int ruleY = rect.y + rect.height - 6;
    const int left = rect.x + AdventurerMetrics::values.contentSidePadding;
    const int right = rect.x + rect.width - AdventurerMetrics::values.contentSidePadding - 1;
    renderer.drawLine(left, ruleY, right, ruleY, 2, true);       // thick primary rule
    renderer.drawLine(left, ruleY + 7, right, ruleY + 7, true);  // thin secondary rule (wider gap so both read distinctly)
    // Short vertical end ticks framing the rule
    renderer.drawLine(left, ruleY - 3, left, ruleY + 10, true);
    renderer.drawLine(right, ruleY - 3, right, ruleY + 10, true);
  }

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

void AdventurerTheme::drawButtonMenu(GfxRenderer& renderer, Rect rect, int buttonCount, int selectedIndex,
                                     const std::function<std::string(int index)>& buttonLabel,
                                     const std::function<UIIcon(int index)>& rowIcon) const {
  // Rectangular tiles (Classic style) with a left-aligned icon + label.
  for (int i = 0; i < buttonCount; ++i) {
    const int tileX = rect.x + AdventurerMetrics::values.contentSidePadding;
    const int tileW = rect.width - AdventurerMetrics::values.contentSidePadding * 2;
    const int tileY = AdventurerMetrics::values.verticalSpacing + rect.y +
                      i * (AdventurerMetrics::values.menuRowHeight + AdventurerMetrics::values.menuSpacing);

    const bool selected = selectedIndex == i;
    const int tileH = AdventurerMetrics::values.menuRowHeight;
    // Always outline the tile; wash the selected tile with a light-gray dither.
    // (A solid-black fill would hide the black, transparent-background icon.)
    if (selected) {
      renderer.fillRectDither(tileX, tileY, tileW, tileH, Color::LightGray);
    }
    renderer.drawRect(tileX, tileY, tileW, tileH);
    // Corner flourishes on every tile; the selected tile also gets a second
    // inner rule for a heavier "carved panel" frame.
    drawPanelCorners(renderer, tileX, tileY, tileW, tileH);
    if (selected) {
      renderer.drawRect(tileX + 2, tileY + 2, tileW - 4, tileH - 4);
    }

    int textX = tileX + iconTextGap;
    if (rowIcon != nullptr) {
      const uint8_t* iconBitmap = adventurerMenuIcon(rowIcon(i));
      if (iconBitmap != nullptr) {
        const int iconY = tileY + (AdventurerMetrics::values.menuRowHeight - menuIconSize) / 2;
        renderer.drawIcon(iconBitmap, textX, iconY, menuIconSize, menuIconSize);
        textX += menuIconSize + iconTextGap;
      }
    }

    const std::string labelStr = buttonLabel(i);
    const int lineHeight = renderer.getLineHeight(UI_10_FONT_ID);
    const int textY = tileY + (AdventurerMetrics::values.menuRowHeight - lineHeight) / 2;
    const int maxLabelWidth = tileX + tileW - AdventurerMetrics::values.contentSidePadding - textX;
    const auto label = renderer.truncatedText(UI_10_FONT_ID, labelStr.c_str(), maxLabelWidth);
    // Black label reads on both white (unselected) and the light-gray wash (selected).
    renderer.drawText(UI_10_FONT_ID, textX, textY, label.c_str(), true);
  }
}

void AdventurerTheme::drawTabBar(const GfxRenderer& renderer, Rect rect, const std::vector<TabInfo>& tabs,
                                 bool selected) const {
  constexpr int underlineGap = 4;  // Gap between text and underline

  const int lineHeight = renderer.getLineHeight(UI_12_FONT_ID);
  int currentX = rect.x + AdventurerMetrics::values.contentSidePadding;

  for (const auto& tab : tabs) {
    const int textWidth =
        renderer.getTextWidth(UI_12_FONT_ID, tab.label, tab.selected ? EpdFontFamily::BOLD : EpdFontFamily::REGULAR);

    if (tab.selected) {
      if (selected) {
        // Focused selection: filled block behind the label.
        renderer.fillRect(currentX - 3, rect.y, textWidth + 6, lineHeight + underlineGap);
      } else {
        // Unfocused selection: a carved double underline (Adventurer flourish).
        const int ruleY = rect.y + lineHeight + underlineGap;
        renderer.drawLine(currentX, ruleY, currentX + textWidth, ruleY, 2, true);
        renderer.drawLine(currentX, ruleY + 3, currentX + textWidth, ruleY + 3, true);
      }
    }

    renderer.drawText(UI_12_FONT_ID, currentX, rect.y, tab.label, !(tab.selected && selected),
                      tab.selected ? EpdFontFamily::BOLD : EpdFontFamily::REGULAR);

    currentX += textWidth + AdventurerMetrics::values.tabSpacing;
  }
}

Rect AdventurerTheme::drawPopup(const GfxRenderer& renderer, const char* message) const {
  // Same layout math as BaseTheme::drawPopup (metrics-driven), with small
  // corner-tick flourishes added to the outer frame before the flush.
  const auto& metrics = UITheme::getInstance().getMetrics();
  const int marginX = metrics.popupMarginX;
  const int marginY = metrics.popupMarginY;
  const int frameThickness = metrics.popupFrameThickness;
  const EpdFontFamily::Style popupFontFamily = metrics.popupTextBold ? EpdFontFamily::BOLD : EpdFontFamily::REGULAR;
  const int y = static_cast<int>(renderer.getScreenHeight() * metrics.popupTopOffsetRatio);
  const int textWidth = renderer.getTextWidth(UI_12_FONT_ID, message, popupFontFamily);
  const int textHeight = renderer.getLineHeight(UI_12_FONT_ID);
  const int w = textWidth + marginX * 2;
  const int h = textHeight + marginY * 2;
  const int x = (renderer.getScreenWidth() - w) / 2;

  const bool useRoundedPopup = metrics.popupCornerRadius > 0;
  if (useRoundedPopup) {
    renderer.fillRoundedRect(x - frameThickness, y - frameThickness, w + frameThickness * 2, h + frameThickness * 2,
                             metrics.popupCornerRadius + frameThickness, Color::White);
    renderer.fillRoundedRect(x, y, w, h, metrics.popupCornerRadius, Color::Black);
  } else {
    renderer.fillRect(x - frameThickness, y - frameThickness, w + frameThickness * 2, h + frameThickness * 2, true);
    renderer.fillRect(x, y, w, h, false);
  }

  // Corner flourishes: a short tick poking outward from each corner of the
  // outer frame, echoing the header/screen-frame ticks (Adventurer motif).
  constexpr int tick = 5;
  const int fx0 = x - frameThickness;
  const int fy0 = y - frameThickness;
  const int fx1 = x + w + frameThickness;
  const int fy1 = y + h + frameThickness;
  renderer.drawLine(fx0 - tick, fy0, fx0, fy0, true);
  renderer.drawLine(fx0, fy0 - tick, fx0, fy0, true);
  renderer.drawLine(fx1, fy0, fx1 + tick, fy0, true);
  renderer.drawLine(fx1, fy0 - tick, fx1, fy0, true);
  renderer.drawLine(fx0 - tick, fy1, fx0, fy1, true);
  renderer.drawLine(fx0, fy1, fx0, fy1 + tick, true);
  renderer.drawLine(fx1, fy1, fx1 + tick, fy1, true);
  renderer.drawLine(fx1, fy1, fx1, fy1 + tick, true);

  const int textX = x + (w - textWidth) / 2;
  const int textY = y + marginY + metrics.popupTextBaselineOffsetY;
  renderer.drawText(UI_12_FONT_ID, textX, textY, message, metrics.popupTextInverted, popupFontFamily);
  renderer.displayBuffer();
  return Rect{x, y, w, h};
}
