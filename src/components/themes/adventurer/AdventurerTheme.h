#pragma once

#include "components/themes/BaseTheme.h"

class GfxRenderer;

// Adventurer theme metrics (zero runtime cost).
// Started as a verbatim copy of BaseMetrics::values (Classic) so the theme
// renders like Classic until individual fields/overrides are tuned.
namespace AdventurerMetrics {
constexpr ThemeMetrics values = {.batteryWidth = 15,
                                 .batteryHeight = 12,
                                 .topPadding = 5,
                                 .batteryBarHeight = 20,
                                 .headerHeight = 45,
                                 .verticalSpacing = 10,
                                 .previewPadding = 12,
                                 .previewHeightPercent = 30,
                                 .contentSidePadding = 20,
                                 .listRowHeight = 30,
                                 .listWithSubtitleRowHeight = 50,
                                 .menuRowHeight = 45,
                                 .menuSpacing = 8,
                                 .tabSpacing = 10,
                                 .tabBarHeight = 50,
                                 .scrollBarWidth = 4,
                                 .scrollBarRightOffset = 5,
                                 .homeTopPadding = 40,
                                 .homeCoverHeight = 400,
                                 .homeCoverTileHeight = 400,
                                 .homeRecentBooksCount = 1,
                                 .homeContinueReadingInMenu = false,
                                 .homeMenuTopOffset = 10,
                                 .buttonHintsHeight = 40,
                                 .sideButtonHintsWidth = 30,
                                 .progressBarHeight = 16,
                                 .progressBarMarginTop = 1,
                                 .statusBarHorizontalMargin = 5,
                                 .statusBarVerticalMargin = 19,
                                 .keyboardKeyWidth = 22,
                                 .keyboardKeyHeight = 40,
                                 .keyboardKeySpacing = 0,
                                 .keyboardBottomKeyHeight = 35,
                                 .keyboardBottomKeySpacing = 5,
                                 .keyboardBottomAligned = true,
                                 .keyboardCenteredText = false,
                                 .keyboardVerticalOffset = -13,
                                 .keyboardTextFieldWidthPercent = 85,
                                 .keyboardWidthPercent = 90,
                                 .keyboardKeyCornerRadius = 0,
                                 .keyboardFillUnselected = false,
                                 // Outline every key for a framed "carved keycaps" look (Adventurer).
                                 .keyboardOutlineAllUnselected = true,
                                 .keyboardDrawSpecialOutlineWhenUnselected = true,
                                 .keyboardSecondaryLabelRightPadding = 1,
                                 .keyboardSecondaryLabelTopPadding = 0,
                                 .keyboardMinArrowHeadSize = 0,
                                 .popupTopOffsetRatio = 0.075f,
                                 .popupMarginX = 16,
                                 .popupMarginY = 15,
                                 .popupFrameThickness = 3,
                                 .popupCornerRadius = 0,
                                 .popupTextBold = true,
                                 .popupTextInverted = true,
                                 .popupTextBaselineOffsetY = -2,
                                 .popupProgressBarHeight = 4,
                                 .popupProgressDrawOutline = false,
                                 .popupProgressClampPercent = false,
                                 .popupProgressFillInverted = true,
                                 .popupProgressOutlineInverted = true,
                                 .textFieldHorizontalPadding = 6,
                                 .textFieldNormalThickness = 1,
                                 .textFieldCursorThickness = 3,
                                 .textFieldLineEndOffset = 0};
}

// Adventurer theme: parchment-and-dice fantasy styling built on top of Classic
// (BaseTheme). Phase 3.1 registers it as an empty subclass; later tasks add
// the ornate header, the dice icon, and restyled lists/tabs/keyboard.
class AdventurerTheme : public BaseTheme {
 public:
  // Segmented battery fill (distinct from Classic's solid bar).
  void fillBatteryIcon(const GfxRenderer& renderer, Rect rect, uint16_t percentage) const override;

  // Ornate header: title in the MedievalSharp display font, framed by crisp
  // 1-bit rules and corner ticks. Battery drawing matches BaseTheme.
  void drawHeader(const GfxRenderer& renderer, Rect rect, const char* title,
                  const char* subtitle = nullptr) const override;

  // Home menu with icons (including the d20 "Dice" for the Chronicle entry).
  // BaseTheme draws no menu icons, so we opt in like LyraTheme does.
  void drawButtonMenu(GfxRenderer& renderer, Rect rect, int buttonCount, int selectedIndex,
                      const std::function<std::string(int index)>& buttonLabel,
                      const std::function<UIIcon(int index)>& rowIcon) const override;

  // Tab bar with a carved double underline under the selected tab.
  void drawTabBar(const GfxRenderer& renderer, Rect rect, const std::vector<TabInfo>& tabs,
                  bool selected) const override;

  // Popup frame with small corner flourishes (matches the header/screen-frame
  // ticks), otherwise identical to BaseTheme's square popup layout.
  Rect drawPopup(const GfxRenderer& renderer, const char* message) const override;
};
