#pragma once
#include <GfxRenderer.h>

// Parchment-style double-rule frame with corner flourishes around the full
// screen. Used by the full-screen Boot and Sleep screens so they read as a
// bordered page rather than content floating in empty space.
inline void drawAdventurerScreenFrame(const GfxRenderer& renderer, int pageWidth, int pageHeight) {
  constexpr int outerInset = 10;
  constexpr int innerInset = 14;
  constexpr int tick = 10;

  const int outerW = pageWidth - 2 * outerInset;
  const int outerH = pageHeight - 2 * outerInset;
  renderer.drawRect(outerInset, outerInset, outerW, outerH);

  const int innerW = pageWidth - 2 * innerInset;
  const int innerH = pageHeight - 2 * innerInset;
  renderer.drawRect(innerInset, innerInset, innerW, innerH);

  // Corner flourishes: an "L" bracket poking outward from each outer corner.
  const int x0 = outerInset;
  const int y0 = outerInset;
  const int x1 = outerInset + outerW;
  const int y1 = outerInset + outerH;

  renderer.drawLine(x0 - tick, y0, x0, y0, true);
  renderer.drawLine(x0, y0 - tick, x0, y0, true);

  renderer.drawLine(x1, y0, x1 + tick, y0, true);
  renderer.drawLine(x1, y0 - tick, x1, y0, true);

  renderer.drawLine(x0 - tick, y1, x0, y1, true);
  renderer.drawLine(x0, y1, x0, y1 + tick, true);

  renderer.drawLine(x1, y1, x1 + tick, y1, true);
  renderer.drawLine(x1, y1, x1, y1 + tick, true);
}
