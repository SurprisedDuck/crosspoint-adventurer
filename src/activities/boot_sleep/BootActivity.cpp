#include "BootActivity.h"

#include <GfxRenderer.h>
#include <I18n.h>

#include "fontIds.h"
#include "images/AdventurerEmblem.h"
#include "util/FlavorLines.h"

void BootActivity::onEnter() {
  Activity::onEnter();

  const auto pageWidth = renderer.getScreenWidth();
  const auto pageHeight = renderer.getScreenHeight();

  renderer.clearScreen();
  renderer.drawImage(AdventurerEmblem, (pageWidth - 120) / 2, (pageHeight - 120) / 2, 120, 120);
  renderer.drawCenteredText(MEDIEVALSHARP_18_FONT_ID, pageHeight / 2 + 70, tr(STR_CROSSPOINT), true);
  renderer.drawCenteredText(SMALL_FONT_ID, pageHeight / 2 + 95, randomFlavorLine());
  renderer.drawCenteredText(SMALL_FONT_ID, pageHeight - 30, CROSSPOINT_VERSION);
  renderer.displayBuffer();
}
