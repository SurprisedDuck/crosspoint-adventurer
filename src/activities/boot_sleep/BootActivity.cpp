#include "BootActivity.h"

#include <GfxRenderer.h>
#include <I18n.h>

#include "fontIds.h"
#include "images/AdventurerEmblem.h"
#include "util/AdventurerFrame.h"
#include "util/FlavorLines.h"

void BootActivity::onEnter() {
  Activity::onEnter();

  const auto pageWidth = renderer.getScreenWidth();
  const auto pageHeight = renderer.getScreenHeight();

  renderer.clearScreen();
  drawAdventurerScreenFrame(renderer, pageWidth, pageHeight);
  renderer.drawImage(AdventurerEmblem, (pageWidth - 120) / 2, (pageHeight - 120) / 2, 120, 120);
  const int titleY = pageHeight / 2 + 70;
  renderer.drawCenteredText(MEDIEVALSHARP_18_FONT_ID, titleY, tr(STR_EDITION_TITLE), true);
  // Gap below the title is derived from its real line height so the taller
  // MedievalSharp glyphs don't collide with the line underneath (a fixed
  // offset tuned for the old, shorter UI font would clip here).
  const int subtitleY = titleY + renderer.getLineHeight(MEDIEVALSHARP_18_FONT_ID) + 6;
  renderer.drawCenteredText(SMALL_FONT_ID, subtitleY, randomFlavorLine());
  renderer.drawCenteredText(SMALL_FONT_ID, pageHeight - 30, CROSSPOINT_VERSION);
  renderer.displayBuffer();
}
