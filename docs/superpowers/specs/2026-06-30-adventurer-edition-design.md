# CrossPoint: Adventurer's Edition - Design Spec

Date: 2026-06-30
Status: Approved for planning
Base: fork of `crosspoint-reader/crosspoint-reader` at `master` (release 1.4.1, commit `2754a5f`)

## 1. Overview

A personal fork of CrossPoint Reader (Xteink X4 / ESP32-C3 e-reader firmware) that adds:

1. A fantasy / tabletop-RPG visual **theme** (parchment / spellbook aesthetic, dice iconography, ornate borders).
2. **Reading statistics** (total reading time, pages read, finished books, current session) presented in a "character sheet" style screen, plus a flavor **reader rank** that grows with total reading time.
3. Thematic **loadscreens** (boot emblem plus randomized flavor text, and a themed sleep image).

The edition is a standalone, divergent product, not intended for upstream pull requests. It tracks upstream for occasional rebases.

### Design principles (inherited from the project)

- **380 KB RAM is a hard ceiling. Stability is non-negotiable.** Every new heap allocation must be justified; prefer stack/static.
- Drawing-based theming costs effectively no RAM. Fonts and bitmaps cost flash plus a small per-glyph decompress buffer.
- Follow existing patterns: the `*Store` singleton pattern for persistence, the `BaseTheme` subclass pattern for themes, the `Activity` pattern for screens.

## 2. Goals and non-goals

### Goals
- Cohesive fantasy look across the whole UI, not just one screen.
- Honest, robust statistics that survive reboots and do not inflate when the device idles on a page.
- Everything degrades gracefully on hardware without an RTC and without the bundled font present.

### Non-goals (YAGNI)
- **No reading streak** (days in a row). The RTC (`HalClock`) exposes only hour:minute, no calendar date, and is optional. A reliable day boundary is not available.
- **No words-per-minute / reading speed.** Depends on per-book word counts and reliable timing we do not want to over-engineer in v1.
- **No full XP / quest / leveling system.** The rank is pure flavor derived from total hours, not a game economy.
- **No network sync of stats.** Stats are local to the device's SD card.

## 3. Fork and repository strategy

- New dedicated repository: `SurprisedDuck/crosspoint-adventurer` (created later, during implementation, with explicit confirmation before any push).
- Local working copy: `/Users/jannik/Documents/Claude Code/crosspoint-adventurer/`.
- Remotes (already configured locally):
  - `origin` -> `https://github.com/SurprisedDuck/crosspoint-adventurer.git` (push target; matches the SurprisedDuck git identity via `includeIf`)
  - `upstream` -> `https://github.com/crosspoint-reader/crosspoint-reader.git` (to pull future updates)
- Primary branch: `master`, based on upstream `master` (release line) for stability.
- Commit attribution: omit `Co-Authored-By`; credit the model in the body (e.g. "Supported by Claude Opus 4.8").

## 4. Naming and trademark safety

"Dungeons & Dragons" and "D&D" are trademarks of Wizards of the Coast. To stay safe (same precaution as the earlier Book Cloth -> Orange Book Cloth rename), the edition uses generic fantasy / tabletop vocabulary only:

- Product name: **CrossPoint: Adventurer's Edition**.
- Allowed motifs: parchment, scrolls, dice (d20 / d6), runes, quills, crests, "adventurer", "tome", "grimoire", "realms".
- Forbidden: any WotC product name, logo, the "D&D" wordmark, or official dice-ampersand branding.
- Add a short non-affiliation note to the README and keep the upstream `LICENSE`. Bundled font ships with its OFL license file.

## 5. Theme (visual)

### Registration (follows the existing four-theme pattern)
- Add `UI_THEME::ADVENTURER = 4` to the `CrossPointSettings::UI_THEME` enum (`src/CrossPointSettings.h`).
- New theme class `AdventurerTheme : public BaseTheme` in `src/components/themes/adventurer/` (`AdventurerTheme.{h,cpp}`).
- Register it in the `UITheme::setTheme()` switch (`src/components/UITheme.cpp`).
- Add `StrId::STR_THEME_ADVENTURER` and append it to the `STR_UI_THEME` enum picker in `src/SettingsList.h`.
- Make `ADVENTURER` the **default** `uiTheme` for this edition (it is the point of the fork).

### Visual treatment on 1-bit / 2-bit e-ink
Linework, not textures (textures do not reproduce on e-ink; thin strokes vanish, so use filled shapes).
- Ornate double-rule frames with corner flourishes on headers, popups, and list containers.
- Dice iconography: extend the `UIIcon` enum with dice/scroll icons and provide filled bitmap glyphs in `src/components/icons` (or the theme folder), consistent with how existing icons are stored.
- Restyle: tab bar, progress bar, keyboard keys (rune-like selection highlight), button hints, and the battery icon (e.g. a potion or heart silhouette via `fillBatteryIcon`).
- Headings use the bundled display font (section 9); body and menu text keep the readable built-in fonts so i18n stays intact.

### `BaseTheme` virtuals to override
`drawHeader`, `drawSubHeader`, `drawList`, `drawPopup`, `drawTabBar`, `drawButtonHints`, `drawSideButtonHints`, `drawKeyboardKey`, `drawTextField`, `fillBatteryIcon`, and the status/progress bar styling. Provide an `AdventurerMetrics` `ThemeMetrics` literal (copy `BaseMetrics::values`, adjust paddings/radii/flags) so layout numbers stay declarative.

## 6. Reading statistics: data model and persistence

New singleton **`ReadingStatsStore`** in `src/` mirroring `RecentBooksStore`:

- Persisted as JSON via new `JsonSettingsIO::saveReadingStats` / `loadReadingStats` to a dedicated file on SD (e.g. `reading_stats.json`), registered alongside the other stores.
- **Global, persisted:**
  - `totalReadingSeconds` (uint32; 32 bits holds ~136 years of seconds, ample)
  - `totalPagesRead` (uint32)
  - `booksFinished` (uint32)
- **Per book, persisted** (bounded list, max 64 entries, evict least-recently-updated like recents):
  - key: book path (string)
  - `secondsRead` (uint32), `pagesRead` (uint32), `finished` (bool)
- **Current session, RAM only (not persisted):**
  - `sessionSeconds`, `sessionPages`. Resets on reboot / deep sleep. This is the honest definition of "current session" given no calendar date.
- **Reader rank**: derived, not stored. A static threshold table maps total hours to a rank name (StrId). Starting table (tunable):

  | Threshold (h) | Rank (en) | Rang (de) |
  |---|---|---|
  | 0 | Squire | Knappe |
  | 1 | Scout | Spaeher |
  | 5 | Adventurer | Abenteurer |
  | 15 | Veteran | Veteran |
  | 40 | Hero | Held |
  | 100 | Champion | Meister |
  | 250 | Grandmaster | Grossmeister |
  | 500 | Legend | Legende |

Persistence is best-effort (failed save logged, not fatal), consistent with the existing stores.

## 7. Reading statistics: capture (`ReadingTracker`)

A shared helper class **`ReadingTracker`** encapsulates timing so all three readers (`EpubReaderActivity`, `TxtReaderActivity`, `XtcReaderActivity`) share one implementation. It does not own persistence; it feeds `ReadingStatsStore`.

Behavior:
- On reader `onEnter`: record session start; capture the current book path; reset the per-page dwell timer using `millis()`.
- On each **forward** page turn (`pageTurn(true)`): increment pages (global, per book, session); add the dwell time of the page just left, **capped at `MAX_PAGE_DWELL_SECONDS` (300 s)** to avoid counting idle time when the user leaves the device open; then flush counters into the store.
- **Pause the timer** while a sub-activity (menu, chapter select, bookmarks) is open, resuming when the reader regains focus. Hook the existing sub-activity enter/exit path.
- On reader `onExit` and before sleep: add the remaining capped dwell and persist the store.
- **Book finished**: hook the existing end-of-book detection (the `pendingReadFolderMove` / end-of-book code path in `EpubReaderActivity`). Increment `booksFinished` once per book, guarded by the per-book `finished` flag so paging back and forth cannot double count.

Timing uses `millis()` deltas only (no calendar date needed). Note: ESP32 deep sleep resets `millis()`, which is why time is accumulated incrementally into the store on every page turn and on exit rather than computed as one span at the end.

## 8. Statistics screen ("Heldenbogen" / character sheet)

- Add `HomeMenuItem::STATS` to the enum in `src/activities/ActivityManager.h` and wire it into `HomeActivity` (`menuItemToIndex`, `indexToMenuItem`, `getMenuItemCount`, a new `onStatsOpen`, plus the menu label and icon).
- New `StatsActivity` in `src/activities/home/` (or a new `stats/` folder), modeled on a simple list activity (e.g. `StatusBarSettingsActivity` as a structural reference).
- Layout, character-sheet styled and drawn through the Adventurer theme:
  - Reader rank, large, in the display font, with a d20 emblem.
  - Total reading time (formatted h/m), total pages, books finished, current session.
  - Optional: a short "most-read tomes" list (top books by `secondsRead`).
- New i18n strings for all labels and rank names. Provide English and German; other languages fall back to English.

## 9. Fonts

- Bundle **MedievalSharp** (SIL OFL) as a **built-in** (compiled-in) font, used only for display elements (stats screen title, rank, theme headers, optional drop-cap initials). Latin-only is acceptable because it is decorative; non-Latin UI text keeps the normal font.
- Pipeline: add the TTF under `lib/EpdFont/builtinFonts/source/MedievalSharp/` with its `OFL.txt`, extend `lib/EpdFont/scripts/convert-builtin-fonts.sh` to emit one or two sizes (e.g. 18 and 28), regenerate the per-font `.h` headers, `all.h`, and `fontIds.h` (via `build-font-ids.sh`). New ids e.g. `MEDIEVALSHARP_18_FONT_ID`, `MEDIEVALSHARP_28_FONT_ID`.
- Cost: flash for the compressed glyph data plus the existing small per-glyph decompress buffer; negligible steady-state RAM. Keep to one or two sizes to bound flash.
- Optional nicety: default this edition's reading font to a warm serif already available as an SD font (e.g. Libre Baskerville). Low priority.

## 10. Loadscreens and boot

- **Boot screen** (`src/activities/boot_sleep/BootActivity.cpp`): replace the `Logo120` emblem with a themed filled 1-bit crest / d20 image (new compiled-in asset under `src/images/`), and show one randomized flavor line.
- **Flavor text**: a small static string table (English plus German), e.g. "Roll for initiative...", "Unfurl the map...", "Sharpen the quill...". Shown on boot and on long loads (e.g. book indexing). On-device randomness via `esp_random()` / `random()` is fine.
- **Sleep screen**: ship one themed sleep image and integrate it with the existing sleep-image system (`SleepActivity`, `CrossPointState::recentSleepImages`). Render gotcha to respect: filled shapes only; anchor full screen height.
- v1 scope is deliberately small: one boot emblem, one flavor-text table, one sleep image.

## 11. Internationalization

- All new user-facing strings go through the existing `StrId` / `tr()` system.
- Provide English and German for: theme name, stats labels, rank names, flavor lines. Leave other locales to fall back to English (consistent with how partial translations already behave).

## 12. Testing strategy

- **Host unit tests** (existing `test/` harness, no hardware needed), deterministic:
  - `ReadingTracker`: dwell accumulation, the 300 s per-page cap, pause/resume across sub-activities, finish-once guard.
  - `ReadingStatsStore`: JSON round-trip, per-book list cap and eviction.
  - Rank mapping: each threshold boundary returns the expected rank.
- **Manual on-device checklist** per CLAUDE.md: monitor heap before/after opening the stats screen and switching themes; verify no regression in reader memory; confirm boot/sleep render correctly on the X4 panel.

## 13. RAM and flash budget

- Theme drawing: no meaningful RAM (primitives only).
- Built-in display font (1-2 sizes, Latin): flash for compressed glyphs, tiny per-glyph RAM buffer (existing mechanism).
- `ReadingStatsStore`: bounded per-book list (<= 64 entries) plus three counters; JSON on SD; small RAM footprint. Session counters are two integers.
- Icons / boot / sleep bitmaps: compiled-in, flash only.

## 14. File-by-file change map

New files:
- `src/components/themes/adventurer/AdventurerTheme.{h,cpp}`
- `src/ReadingStatsStore.{h,cpp}`
- `src/util/ReadingTracker.{h,cpp}` (or alongside the readers)
- `src/activities/home/StatsActivity.{h,cpp}` (or `src/activities/stats/`)
- `src/images/<BootEmblem>.h`, `src/images/<SleepArt>.h`, dice icon assets
- `lib/EpdFont/builtinFonts/source/MedievalSharp/` (TTF + `OFL.txt`)
- `test/` cases for tracker, store, ranks
- README edits: edition intro plus non-affiliation note

Modified files:
- `src/CrossPointSettings.h` (enum value, default theme)
- `src/components/UITheme.cpp` (register theme)
- `src/SettingsList.h` (theme picker entry)
- `src/components/themes/BaseTheme.h` (extend `UIIcon` with dice/scroll, if icons routed through it)
- `src/activities/ActivityManager.h` (`HomeMenuItem::STATS`)
- `src/activities/home/HomeActivity.{h,cpp}` (menu entry + open handler)
- `src/activities/reader/EpubReaderActivity.{h,cpp}` (tracker hooks; book-finished hook)
- `src/activities/reader/TxtReaderActivity.*`, `XtcReaderActivity.*` (tracker hooks)
- `src/activities/boot_sleep/BootActivity.cpp`, `SleepActivity.cpp` (themed art + flavor)
- `src/JsonSettingsIO.{h,cpp}` (save/load reading stats)
- `lib/EpdFont/scripts/convert-builtin-fonts.sh`, generated font headers, `fontIds.h`, `all.h`
- i18n string tables (en + de at minimum)
- `platformio.ini` (edition version string / name)

## 15. Open questions and future extensions

- If a future device exposes a real calendar date, streaks and a true "today" become feasible and could be added behind an `isAvailable()` check.
- WPM could follow once per-book word counts are cheap to obtain.
- Additional themed sleep images and per-rank emblems could expand over time.
