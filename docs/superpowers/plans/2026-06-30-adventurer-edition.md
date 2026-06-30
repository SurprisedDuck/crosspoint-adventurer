# CrossPoint: Adventurer's Edition Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Fork CrossPoint Reader into a fantasy/tabletop edition with a parchment-and-dice UI theme, reading statistics (time, pages, finished books, current session) with a flavor reader rank, and themed loadscreens.

**Architecture:** Five sequential phases, each producing a firmware that builds clean (`pio run`) and is independently shippable. Phase 0 brands the fork; Phase 1 adds a built-in display font (enabler); Phase 2 adds the statistics subsystem (the testable core, with GoogleTest host tests); Phase 3 adds the visual theme; Phase 4 adds loadscreens. The stats data model is split into a pure, host-testable core (`ReadingStatsModel`, `ReaderRank`, a dwell helper) and a thin embedded persistence/timing layer (`ReadingStatsStore`, `ReadingTracker`) so the logic is unit-tested without mocking Arduino/Storage/`millis()`.

**Tech Stack:** C++20, ESP32-C3 (Arduino framework via PlatformIO), ArduinoJson 7.4.2, GoogleTest 1.17.0 (host/native via CMake), EpdFont built-in font pipeline (Python + Ruby), YAML-based i18n (`gen_i18n.py`).

**Spec:** `docs/superpowers/specs/2026-06-30-adventurer-edition-design.md`

---

## Conventions this plan follows (from `.claude/skills` and `CLAUDE.md`)

- **Heap discipline:** use `makeUniqueNoThrow<T>()` (`lib/Memory/Memory.h`) instead of raw `new`/`make_unique`; `reserve()` before `push_back`; prefer stack/static; format with `snprintf` into fixed `char[]`. The single framebuffer is ~48 KB (1-bit). Justify every allocation.
- **Abstractions:** all SD I/O through the `Storage` singleton (`HalStorage`); all rendering through the `GUI` macro (`UITheme::getInstance().getTheme()`); all user-facing text through `tr(StrId::...)`; logical buttons via `MappedInputManager::Button::*` (never raw GPIO).
- **Control flow:** `enum class` + exhaustive `switch` (theme enum, menu enum). The rank ladder is a flat threshold table, not an if-ladder.
- **Reviewable commits:** one concern per commit. Each task below ends in a commit. Do not bundle unrelated edits.
- **No silent caps:** the per-book stats list is capped at 64; the per-page dwell is capped at 300 s. Both are named constants, documented in code.
- **Commit attribution:** NO `Co-Authored-By` trailer. Credit the model in the body, e.g. `Supported by Claude Opus 4.8`. Commits are auto-attributed to SurprisedDuck via `includeIf`; never set a personal `user.email`.

## Verification commands (used throughout)

- **Build firmware (compile check, X4 target):** `pio run` (env `default`). Clean: `pio run -t clean && pio run`.
- **Host unit tests:** `pio run -t unit-tests` (configures + builds + runs CTest), or raw: `cmake -S test -B build/test && cmake --build build/test && ctest --test-dir build/test --output-on-failure -j`.
- **Format:** `bin/clang-format-fix` before each commit.
- **On-device (manual, where noted):** flash, watch heap via `python3 scripts/debugging_monitor.py`.

> NOTE: `pio run` auto-regenerates i18n headers (`pre:scripts/gen_i18n.py`, with `--strip-unused`: an unused `STR_*` key is stripped, so a new key only survives once a `tr(...)` references it). It does NOT auto-regenerate fonts or `src/fontIds.h` (manual, Phase 1).

---

## Phase 0: Fork branding and scaffolding

**Outcome:** the firmware builds and identifies as "Adventurer's Edition", with a non-affiliation note. No behavior change.

### Task 0.1: Edition version string and README note

**Files:**
- Modify: `platformio.ini` (the `[crosspoint]` `version` and/or build-flag `CROSSPOINT_VERSION`)
- Modify: `README.md` (top), `docs/` (non-affiliation note)

- [ ] **Step 1: Inspect the version definition**

Run: `grep -n "version" platformio.ini | head` and read `platformio.ini:1-15` plus the `-DCROSSPOINT_VERSION` lines (around `:83`/`:91`). Confirm `version = 1.4.1` under `[crosspoint]`.

- [ ] **Step 2: Append an edition suffix**

In `platformio.ini`, change the `[crosspoint]` version line so the edition is visible in the boot screen version text and OTA UA. Example (match the real key name found in Step 1):

```ini
[crosspoint]
version = 1.4.1-adventurer
```

- [ ] **Step 3: Add edition intro + non-affiliation note to README**

At the top of `README.md`, add a short section:

```markdown
## CrossPoint: Adventurer's Edition

A personal fork of CrossPoint Reader with a fantasy/tabletop visual theme, reading
statistics, and themed loadscreens. Not affiliated with, endorsed by, or sponsored by
Wizards of the Coast. "Dungeons & Dragons" and "D&D" are trademarks of Wizards of the
Coast; this project does not use them. Bundled fonts ship under the SIL Open Font License.

Upstream: https://github.com/crosspoint-reader/crosspoint-reader
```

- [ ] **Step 4: Build to confirm nothing broke**

Run: `pio run`
Expected: build succeeds; the printed firmware version reflects `1.4.1-adventurer` (visible later on the boot screen).

- [ ] **Step 5: Commit**

```bash
bin/clang-format-fix
git add platformio.ini README.md
git commit -m "$(printf 'chore: brand fork as Adventurer'\''s Edition\n\nSupported by Claude Opus 4.8')"
```

---

## Phase 1: MedievalSharp built-in display font

**Outcome:** `MEDIEVALSHARP_18_FONT_ID` and `MEDIEVALSHARP_28_FONT_ID` are usable at runtime, verified by a build that registers and (temporarily) draws with them.

**Prereqs:** Python deps (`pip install -r lib/EpdFont/scripts/requirements.txt`), and `ruby` on PATH (for `build-font-ids.sh`). MedievalSharp is OFL and ships a single Regular style; a single-style `EpdFontFamily` is supported.

### Task 1.1: Add the font source and un-ignore it

**Files:**
- Create: `lib/EpdFont/builtinFonts/source/MedievalSharp/MedievalSharp-Regular.ttf`
- Create: `lib/EpdFont/builtinFonts/source/MedievalSharp/OFL.txt`
- Modify: `lib/EpdFont/builtinFonts/source/.gitignore`

- [ ] **Step 1: Download the OFL font + license**

```bash
mkdir -p "lib/EpdFont/builtinFonts/source/MedievalSharp"
curl -L -o "lib/EpdFont/builtinFonts/source/MedievalSharp/MedievalSharp-Regular.ttf" \
  https://raw.githubusercontent.com/google/fonts/main/ofl/medievalsharp/MedievalSharp-Regular.ttf
curl -L -o "lib/EpdFont/builtinFonts/source/MedievalSharp/OFL.txt" \
  https://raw.githubusercontent.com/google/fonts/main/ofl/medievalsharp/OFL.txt
```

Expected: a ~50-90 KB TTF and an OFL.txt. Verify: `file lib/EpdFont/builtinFonts/source/MedievalSharp/MedievalSharp-Regular.ttf` reports TrueType.

- [ ] **Step 2: Un-ignore the new family in the source .gitignore**

Read `lib/EpdFont/builtinFonts/source/.gitignore`. After the existing `!Ubuntu/` / `!Ubuntu/**` allow-list lines, add:

```gitignore
!MedievalSharp/
!MedievalSharp/**
```

Verify: `git check-ignore -v lib/EpdFont/builtinFonts/source/MedievalSharp/MedievalSharp-Regular.ttf` prints nothing (i.e. NOT ignored).

- [ ] **Step 3: Commit the source**

```bash
git add lib/EpdFont/builtinFonts/source/.gitignore "lib/EpdFont/builtinFonts/source/MedievalSharp/"
git commit -m "$(printf 'feat(font): add MedievalSharp OFL source\n\nSupported by Claude Opus 4.8')"
```

### Task 1.2: Generate the font headers

**Files:**
- Modify: `lib/EpdFont/scripts/convert-builtin-fonts.sh`
- Create (generated): `lib/EpdFont/builtinFonts/medievalsharp_18_regular.h`, `medievalsharp_28_regular.h`
- Modify: `lib/EpdFont/builtinFonts/all.h`

- [ ] **Step 1: Add a generation block to the shell script**

In `lib/EpdFont/scripts/convert-builtin-fonts.sh`, after the Ubuntu loop (before the `verify_compression.py` call near the end), add:

```bash
MEDIEVALSHARP_FONT_SIZES=(18 28)
for size in ${MEDIEVALSHARP_FONT_SIZES[@]}; do
  font_name="medievalsharp_${size}_regular"
  font_path="../builtinFonts/source/MedievalSharp/MedievalSharp-Regular.ttf"
  output_path="../builtinFonts/${font_name}.h"
  python fontconvert.py $font_name $size $font_path --2bit --compress --pnum > $output_path
  echo "Generated $output_path"
done
```

- [ ] **Step 2: Run the generator**

```bash
cd lib/EpdFont/scripts && ./convert-builtin-fonts.sh ; cd -
```

Expected: prints `Generated ../builtinFonts/medievalsharp_18_regular.h` and `..._28_regular.h` (plus regenerates the existing families, which should be unchanged). Verify the two new files exist and start with a `generated by fontconvert.py` banner and define `static const EpdFontData medievalsharp_18_regular = {...}`.

- [ ] **Step 3: Add the new headers to the umbrella `all.h`**

In `lib/EpdFont/builtinFonts/all.h`, add (keeping the file's alphabetical-ish grouping):

```cpp
#include <builtinFonts/medievalsharp_18_regular.h>
#include <builtinFonts/medievalsharp_28_regular.h>
```

- [ ] **Step 4: Commit the generated headers**

```bash
git add lib/EpdFont/scripts/convert-builtin-fonts.sh lib/EpdFont/builtinFonts/medievalsharp_18_regular.h lib/EpdFont/builtinFonts/medievalsharp_28_regular.h lib/EpdFont/builtinFonts/all.h
git commit -m "$(printf 'feat(font): generate MedievalSharp 18/28 builtin headers\n\nSupported by Claude Opus 4.8')"
```

### Task 1.3: Generate font IDs

**Files:**
- Modify: `lib/EpdFont/scripts/build-font-ids.sh`
- Modify (generated): `src/fontIds.h`

- [ ] **Step 1: Add a font-ID block to `build-font-ids.sh`**

In `lib/EpdFont/scripts/build-font-ids.sh`, after the last existing `#define ... _FONT_ID` block, add a block modeled exactly on an existing single-file family (mirror the `SMALL_FONT_ID` block's structure, listing this family's header file(s)):

```bash
echo "#define MEDIEVALSHARP_18_FONT_ID ($(
ruby -rdigest -e 'puts [
  "./medievalsharp_18_regular.h",
].map{|f| Digest::SHA256.hexdigest(File.read(f)).to_i(16) }.sum % (2 ** 32) - (2 ** 31)'
))"
echo "#define MEDIEVALSHARP_28_FONT_ID ($(
ruby -rdigest -e 'puts [
  "./medievalsharp_28_regular.h",
].map{|f| Digest::SHA256.hexdigest(File.read(f)).to_i(16) }.sum % (2 ** 32) - (2 ** 31)'
))"
```

- [ ] **Step 2: Regenerate `src/fontIds.h`**

```bash
cd lib/EpdFont/builtinFonts && bash ../scripts/build-font-ids.sh > ../../../src/fontIds.h ; cd -
```

Expected: `src/fontIds.h` now contains `#define MEDIEVALSHARP_18_FONT_ID (...)` and `MEDIEVALSHARP_28_FONT_ID (...)`. Verify both are non-zero.

- [ ] **Step 3: Preserve the sentinel asserts**

The generator may not emit the `static_assert(... != 0, ...)` lines for the new family. After regenerating, confirm the existing asserts are still present; if the generated file dropped them, add matching lines for the two new IDs (copy the `SMALL_FONT_ID` assert pattern):

```cpp
static_assert(MEDIEVALSHARP_18_FONT_ID != 0, "Font ID collision with sentinel");
static_assert(MEDIEVALSHARP_28_FONT_ID != 0, "Font ID collision with sentinel");
```

- [ ] **Step 4: Commit**

```bash
git add lib/EpdFont/scripts/build-font-ids.sh src/fontIds.h
git commit -m "$(printf 'feat(font): add MedievalSharp font IDs\n\nSupported by Claude Opus 4.8')"
```

### Task 1.4: Register the font at runtime

**Files:**
- Modify: `src/main.cpp` (font declarations ~`:99`, registration ~`:297`)

- [ ] **Step 1: Declare the font globals**

In `src/main.cpp`, near the other single-style font declarations (next to `smallFont`/`smallFontFamily`, ~line 99-100), add:

```cpp
EpdFont medievalsharp18RegularFont(&medievalsharp_18_regular);
EpdFontFamily medievalsharp18FontFamily(&medievalsharp18RegularFont);
EpdFont medievalsharp28RegularFont(&medievalsharp_28_regular);
EpdFontFamily medievalsharp28FontFamily(&medievalsharp28RegularFont);
```

- [ ] **Step 2: Register them**

In the `insertFont` block (~line 284-297), after the `SMALL_FONT_ID` registration, add (place OUTSIDE the `#ifndef OMIT_FONTS` guard so the theme can always use them):

```cpp
renderer.insertFont(MEDIEVALSHARP_18_FONT_ID, medievalsharp18FontFamily);
renderer.insertFont(MEDIEVALSHARP_28_FONT_ID, medievalsharp28FontFamily);
```

- [ ] **Step 3: Temporary smoke draw (verify it renders), then revert**

Temporarily add to `BootActivity::onEnter()` (after the existing `drawCenteredText` calls) a line that draws with the new font, to confirm registration works on device or in a render unit if available:

```cpp
renderer.drawCenteredText(MEDIEVALSHARP_28_FONT_ID, pageHeight / 2 + 130, "Adventurer", true);
```

- [ ] **Step 4: Build**

Run: `pio run`
Expected: compiles with no errors. (If you have a device, flash and confirm "Adventurer" renders in the display font on boot.)

- [ ] **Step 5: Revert the smoke draw**

Remove the temporary line from `BootActivity::onEnter()` (Phase 4 adds the real themed boot screen).

- [ ] **Step 6: Commit**

```bash
bin/clang-format-fix
git add src/main.cpp
git commit -m "$(printf 'feat(font): register MedievalSharp 18/28 fonts\n\nSupported by Claude Opus 4.8')"
```

---

## Phase 2: Reading statistics subsystem

**Outcome:** reading time, pages, and finished books accumulate per-book and globally, persisted to `/.crosspoint/reading_stats.json`; a "current session" (since wake) tracks live; a new Home menu entry opens a stats screen showing the metrics and a flavor reader rank. Pure logic is covered by host unit tests.

### Task 2.1: Pure reader-rank function (TDD)

**Files:**
- Create: `src/ReaderRank.h`, `src/ReaderRank.cpp`
- Create: `test/reading_stats/CMakeLists.txt`, `test/reading_stats/ReaderRankTest.cpp`
- Modify: `test/CMakeLists.txt`

- [ ] **Step 1: Write the failing test**

Create `test/reading_stats/ReaderRankTest.cpp`:

```cpp
#include <gtest/gtest.h>

#include "ReaderRank.h"

TEST(ReaderRank, ZeroIsLowestRank) {
  EXPECT_EQ(readerRankIndex(0), 0);
}

TEST(ReaderRank, BoundariesMapToExpectedRank) {
  EXPECT_EQ(readerRankIndex(3599), 0);       // just under 1h
  EXPECT_EQ(readerRankIndex(3600), 1);       // 1h -> Scout
  EXPECT_EQ(readerRankIndex(18000), 2);      // 5h -> Adventurer
  EXPECT_EQ(readerRankIndex(54000), 3);      // 15h -> Veteran
  EXPECT_EQ(readerRankIndex(144000), 4);     // 40h -> Hero
  EXPECT_EQ(readerRankIndex(360000), 5);     // 100h -> Champion
  EXPECT_EQ(readerRankIndex(900000), 6);     // 250h -> Grandmaster
  EXPECT_EQ(readerRankIndex(1800000), 7);    // 500h -> Legend
}

TEST(ReaderRank, AboveTopStaysAtLegend) {
  EXPECT_EQ(readerRankIndex(99999999u), 7);
}

TEST(ReaderRank, CountMatchesThresholdTable) {
  EXPECT_EQ(kReaderRankCount, 8);
}
```

Create `test/reading_stats/CMakeLists.txt`:

```cmake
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
```

In `test/CMakeLists.txt`, add after the last `add_subdirectory(...)`:

```cmake
add_subdirectory(reading_stats)
```

- [ ] **Step 2: Run to verify it fails (no `ReaderRank.h` yet)**

Run: `cmake -S test -B build/test && cmake --build build/test`
Expected: FAIL at configure/compile with "ReaderRank.h: No such file".

- [ ] **Step 3: Implement the rank function**

Create `src/ReaderRank.h`:

```cpp
#pragma once
#include <cstdint>

// Flavor reader rank derived purely from cumulative reading seconds.
// Index 0 = lowest. The matching display names live in the i18n table and are
// mapped index -> StrId in StatsActivity (keeps this unit free of generated headers).
inline constexpr uint8_t kReaderRankCount = 8;

// Lower-bound thresholds in seconds, ascending, one per rank.
extern const uint32_t kReaderRankThresholdsSeconds[kReaderRankCount];

// Returns 0..kReaderRankCount-1: the highest rank whose threshold <= totalSeconds.
uint8_t readerRankIndex(uint32_t totalSeconds);
```

Create `src/ReaderRank.cpp`:

```cpp
#include "ReaderRank.h"

const uint32_t kReaderRankThresholdsSeconds[kReaderRankCount] = {
    0,        // Squire
    3600,     // Scout        (1h)
    18000,    // Adventurer   (5h)
    54000,    // Veteran      (15h)
    144000,   // Hero         (40h)
    360000,   // Champion     (100h)
    900000,   // Grandmaster  (250h)
    1800000,  // Legend       (500h)
};

uint8_t readerRankIndex(uint32_t totalSeconds) {
  uint8_t rank = 0;
  for (uint8_t i = 0; i < kReaderRankCount; ++i) {
    if (totalSeconds >= kReaderRankThresholdsSeconds[i]) {
      rank = i;
    }
  }
  return rank;
}
```

- [ ] **Step 4: Run to verify it passes**

Run: `cmake --build build/test && ctest --test-dir build/test --output-on-failure -R ReadingStatsTest`
Expected: PASS (all ReaderRank tests green).

- [ ] **Step 5: Commit**

```bash
bin/clang-format-fix
git add src/ReaderRank.h src/ReaderRank.cpp test/reading_stats/ test/CMakeLists.txt
git commit -m "$(printf 'feat(stats): add pure reader-rank function with tests\n\nSupported by Claude Opus 4.8')"
```

### Task 2.2: Pure stats model + dwell helper (TDD)

**Files:**
- Create: `src/ReadingStatsModel.h`, `src/ReadingStatsModel.cpp`
- Modify: `test/reading_stats/CMakeLists.txt`, `test/reading_stats/ReadingStatsModelTest.cpp` (new)

- [ ] **Step 1: Write the failing tests**

Create `test/reading_stats/ReadingStatsModelTest.cpp`:

```cpp
#include <gtest/gtest.h>

#include "ReadingStatsModel.h"

TEST(DwellHelper, NormalElapsedIsSeconds) {
  EXPECT_EQ(cappedDwellSeconds(1000, 1000 + 42000), 42u);  // 42s
}

TEST(DwellHelper, CapsLongIdleAtMax) {
  EXPECT_EQ(cappedDwellSeconds(0, 100u * 60u * 1000u), kMaxPageDwellSeconds);  // 100 min -> cap
}

TEST(DwellHelper, ZeroOrBackwardClockIsZero) {
  EXPECT_EQ(cappedDwellSeconds(5000, 5000), 0u);
  EXPECT_EQ(cappedDwellSeconds(5000, 4000), 0u);  // millis() wrap / backward -> 0
}

TEST(StatsModel, AccumulatesGlobalAndPerBook) {
  ReadingStatsModel m;
  m.applyReadingTime("/a.epub", 60, 2);
  m.applyReadingTime("/a.epub", 30, 1);
  m.applyReadingTime("/b.epub", 10, 1);
  EXPECT_EQ(m.totalSeconds, 100u);
  EXPECT_EQ(m.totalPages, 4u);
  const BookStat* a = m.find("/a.epub");
  ASSERT_NE(a, nullptr);
  EXPECT_EQ(a->secondsRead, 90u);
  EXPECT_EQ(a->pagesRead, 3u);
}

TEST(StatsModel, MarkFinishedCountsOncePerBook) {
  ReadingStatsModel m;
  m.applyReadingTime("/a.epub", 10, 1);
  m.markFinished("/a.epub");
  m.markFinished("/a.epub");  // idempotent
  EXPECT_EQ(m.booksFinished, 1u);
  EXPECT_TRUE(m.find("/a.epub")->finished);
}

TEST(StatsModel, EvictsOldestBeyondCap) {
  ReadingStatsModel m;
  for (uint32_t i = 0; i < kMaxBookStats + 5; ++i) {
    m.applyReadingTime("/book" + std::to_string(i) + ".epub", 1, 1);
  }
  EXPECT_EQ(m.books.size(), kMaxBookStats);
  // The very first books were evicted; the most recent remain.
  EXPECT_EQ(m.find("/book0.epub"), nullptr);
  EXPECT_NE(m.find("/book" + std::to_string(kMaxBookStats + 4) + ".epub"), nullptr);
  // Global totals are NOT lost on eviction.
  EXPECT_EQ(m.totalSeconds, kMaxBookStats + 5);
}
```

In `test/reading_stats/CMakeLists.txt`, add the new sources to the existing executable:

```cmake
add_executable(ReadingStatsTest
  ReaderRankTest.cpp
  ReadingStatsModelTest.cpp
  ${REPO_ROOT}/src/ReaderRank.cpp
  ${REPO_ROOT}/src/ReadingStatsModel.cpp
)
```

- [ ] **Step 2: Run to verify it fails**

Run: `cmake --build build/test`
Expected: FAIL ("ReadingStatsModel.h: No such file").

- [ ] **Step 3: Implement the model**

Create `src/ReadingStatsModel.h`:

```cpp
#pragma once
#include <cstdint>
#include <string>
#include <vector>

// Per-page dwell longer than this is clamped, so leaving the device open on one
// page does not inflate reading time.
inline constexpr uint32_t kMaxPageDwellSeconds = 300;

// Most-recently-touched books retained for per-book stats. Global totals are
// never affected by eviction.
inline constexpr std::size_t kMaxBookStats = 64;

// Capped elapsed seconds between two millis() readings. Backward/equal -> 0
// (handles millis() wraparound and same-instant calls).
uint32_t cappedDwellSeconds(unsigned long startMs, unsigned long nowMs);

struct BookStat {
  std::string path;
  uint32_t secondsRead = 0;
  uint32_t pagesRead = 0;
  bool finished = false;
};

// Pure, host-testable. No Storage / ArduinoJson / millis() dependencies.
struct ReadingStatsModel {
  uint32_t totalSeconds = 0;
  uint32_t totalPages = 0;
  uint32_t booksFinished = 0;
  std::vector<BookStat> books;  // size <= kMaxBookStats, front = oldest

  // Adds time/pages to global totals and the book's entry (creating it, evicting
  // the oldest if at cap). Moves the touched book to the back (most-recent).
  void applyReadingTime(const std::string& path, uint32_t seconds, uint32_t pages);

  // Marks a book finished; increments booksFinished only on the first transition.
  void markFinished(const std::string& path);

  // Returns the entry for path, or nullptr.
  BookStat* find(const std::string& path);
  const BookStat* find(const std::string& path) const;

 private:
  BookStat& touch(const std::string& path);  // find-or-create + move-to-back + cap
};
```

Create `src/ReadingStatsModel.cpp`:

```cpp
#include "ReadingStatsModel.h"

uint32_t cappedDwellSeconds(unsigned long startMs, unsigned long nowMs) {
  if (nowMs <= startMs) {
    return 0;
  }
  const unsigned long elapsedMs = nowMs - startMs;
  uint32_t seconds = static_cast<uint32_t>(elapsedMs / 1000UL);
  if (seconds > kMaxPageDwellSeconds) {
    seconds = kMaxPageDwellSeconds;
  }
  return seconds;
}

BookStat* ReadingStatsModel::find(const std::string& path) {
  for (auto& b : books) {
    if (b.path == path) {
      return &b;
    }
  }
  return nullptr;
}

const BookStat* ReadingStatsModel::find(const std::string& path) const {
  for (const auto& b : books) {
    if (b.path == path) {
      return &b;
    }
  }
  return nullptr;
}

BookStat& ReadingStatsModel::touch(const std::string& path) {
  for (std::size_t i = 0; i < books.size(); ++i) {
    if (books[i].path == path) {
      BookStat moved = books[i];
      books.erase(books.begin() + i);
      books.push_back(moved);
      return books.back();
    }
  }
  if (books.size() >= kMaxBookStats) {
    books.erase(books.begin());  // evict oldest
  }
  BookStat fresh;
  fresh.path = path;
  books.push_back(fresh);
  return books.back();
}

void ReadingStatsModel::applyReadingTime(const std::string& path, uint32_t seconds, uint32_t pages) {
  totalSeconds += seconds;
  totalPages += pages;
  BookStat& b = touch(path);
  b.secondsRead += seconds;
  b.pagesRead += pages;
}

void ReadingStatsModel::markFinished(const std::string& path) {
  BookStat& b = touch(path);
  if (!b.finished) {
    b.finished = true;
    ++booksFinished;
  }
}
```

- [ ] **Step 4: Run to verify it passes**

Run: `cmake --build build/test && ctest --test-dir build/test --output-on-failure -R ReadingStatsTest`
Expected: PASS (all model + dwell + rank tests green).

- [ ] **Step 5: Commit**

```bash
bin/clang-format-fix
git add src/ReadingStatsModel.h src/ReadingStatsModel.cpp test/reading_stats/
git commit -m "$(printf 'feat(stats): add pure stats model and dwell helper with tests\n\nSupported by Claude Opus 4.8')"
```

### Task 2.3: Persisted `ReadingStatsStore` (embedded)

**Files:**
- Create: `src/ReadingStatsStore.h`, `src/ReadingStatsStore.cpp`
- Modify: `src/JsonSettingsIO.h`, `src/JsonSettingsIO.cpp`
- Modify: `src/main.cpp` (boot load, ~`:347-352`)

- [ ] **Step 1: Declare the store (wraps the pure model)**

Create `src/ReadingStatsStore.h` (singleton modeled on `OpdsServerStore`):

```cpp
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
```

Create `src/ReadingStatsStore.cpp`:

```cpp
#include "ReadingStatsStore.h"

#include <HalStorage.h>
#include <Logging.h>

#include "JsonSettingsIO.h"

namespace {
constexpr char READING_STATS_FILE_JSON[] = "/.crosspoint/reading_stats.json";
}  // namespace

ReadingStatsStore ReadingStatsStore::instance;

void ReadingStatsStore::addReadingTime(const std::string& path, uint32_t seconds, uint32_t pages) {
  if (seconds == 0 && pages == 0) {
    return;
  }
  model.applyReadingTime(path, seconds, pages);
  if (!saveToFile()) {
    LOG_ERR("RSS", "Failed to persist reading time for %s", path.c_str());
  }
}

void ReadingStatsStore::markFinished(const std::string& path) {
  model.markFinished(path);
  if (!saveToFile()) {
    LOG_ERR("RSS", "Failed to persist finished flag for %s", path.c_str());
  }
}

bool ReadingStatsStore::saveToFile() const {
  Storage.mkdir("/.crosspoint");
  return JsonSettingsIO::saveReadingStats(*this, READING_STATS_FILE_JSON);
}

bool ReadingStatsStore::loadFromFile() {
  if (Storage.exists(READING_STATS_FILE_JSON)) {
    String json = Storage.readFile(READING_STATS_FILE_JSON);
    if (!json.isEmpty()) {
      return JsonSettingsIO::loadReadingStats(*this, json.c_str());
    }
  }
  return false;
}
```

- [ ] **Step 2: Add the JSON serializer/deserializer**

In `src/JsonSettingsIO.h`, near the other forward declarations and function decls, add:

```cpp
class ReadingStatsStore;
```

and in the `JsonSettingsIO` namespace block:

```cpp
// ReadingStatsStore
bool saveReadingStats(const ReadingStatsStore& store, const char* path);
bool loadReadingStats(ReadingStatsStore& store, const char* json);
```

In `src/JsonSettingsIO.cpp`, add `#include "ReadingStatsStore.h"` with the other store includes, then append:

```cpp
bool JsonSettingsIO::saveReadingStats(const ReadingStatsStore& store, const char* path) {
  const ReadingStatsModel& m = store.getModel();
  JsonDocument doc;
  doc["totalSeconds"] = m.totalSeconds;
  doc["totalPages"] = m.totalPages;
  doc["booksFinished"] = m.booksFinished;
  JsonArray arr = doc["books"].to<JsonArray>();
  for (const auto& b : m.books) {
    JsonObject obj = arr.add<JsonObject>();
    obj["path"] = b.path;
    obj["seconds"] = b.secondsRead;
    obj["pages"] = b.pagesRead;
    obj["finished"] = b.finished;
  }

  String json;
  serializeJson(doc, json);
  return Storage.writeFile(path, json);
}

bool JsonSettingsIO::loadReadingStats(ReadingStatsStore& store, const char* json) {
  JsonDocument doc;
  auto error = deserializeJson(doc, json);
  if (error) {
    LOG_ERR("RSS", "JSON parse error: %s", error.c_str());
    return false;
  }

  ReadingStatsModel& m = store.model;
  m = ReadingStatsModel{};  // reset
  m.totalSeconds = doc["totalSeconds"] | 0u;
  m.totalPages = doc["totalPages"] | 0u;
  m.booksFinished = doc["booksFinished"] | 0u;
  JsonArray arr = doc["books"].as<JsonArray>();
  for (JsonObject obj : arr) {
    if (m.books.size() >= kMaxBookStats) {
      break;
    }
    BookStat b;
    b.path = obj["path"] | std::string("");
    b.secondsRead = obj["seconds"] | 0u;
    b.pagesRead = obj["pages"] | 0u;
    b.finished = obj["finished"] | false;
    if (!b.path.empty()) {
      m.books.push_back(b);
    }
  }
  return true;
}
```

(The loader writes `store.model` directly via the `friend` declaration. `#include "ReadingStatsStore.h"` already pulls in `ReadingStatsModel.h` for `kMaxBookStats`/`BookStat`.)

- [ ] **Step 3: Load at boot**

In `src/main.cpp`, in the store-load block (~line 347-352, after `RECENT_BOOKS.loadFromFile();`), add:

```cpp
  READING_STATS.loadFromFile();
```

and add `#include "ReadingStatsStore.h"` with the other store includes near the top of `main.cpp`.

- [ ] **Step 4: Build**

Run: `pio run`
Expected: compiles clean. (`READING_STATS` resolves; ArduinoJson v7 API matches existing usage.)

- [ ] **Step 5: Re-run host tests (model unchanged, must stay green)**

Run: `pio run -t unit-tests`
Expected: PASS.

- [ ] **Step 6: Commit**

```bash
bin/clang-format-fix
git add src/ReadingStatsStore.h src/ReadingStatsStore.cpp src/JsonSettingsIO.h src/JsonSettingsIO.cpp src/main.cpp
git commit -m "$(printf 'feat(stats): persist reading stats to SD\n\nSupported by Claude Opus 4.8')"
```

### Task 2.4: `ReadingTracker` singleton (timing + session)

**Files:**
- Create: `src/util/ReadingTracker.h`, `src/util/ReadingTracker.cpp`

- [ ] **Step 1: Declare the tracker**

Create `src/util/ReadingTracker.h`:

```cpp
#pragma once
#include <cstdint>
#include <string>

// Owns reading-session timing. Singleton so "current session" survives across
// opening/closing the reader within one wake; RAM-only session totals reset on
// reboot/deep-sleep (matches the X4, which has no reliable wall clock).
// Per-book/global totals are flushed to ReadingStatsStore (which persists).
class ReadingTracker {
  static ReadingTracker instance;
  ReadingTracker() = default;

  std::string currentBook;
  bool active = false;       // a page is currently being timed
  unsigned long pageStartMs = 0;
  uint32_t pendingSeconds = 0;  // accrued but not yet flushed to the store
  uint32_t pendingPages = 0;
  int turnsSinceFlush = 0;

  uint32_t sessionSecondsTotal = 0;  // RAM-only, since wake
  uint32_t sessionPagesTotal = 0;

  static constexpr int kFlushEveryNTurns = 5;

  void accruePage();  // add capped dwell of the current page to pending + session
  void flush();       // push pending into READING_STATS, reset pending

 public:
  ReadingTracker(const ReadingTracker&) = delete;
  ReadingTracker& operator=(const ReadingTracker&) = delete;
  static ReadingTracker& getInstance() { return instance; }

  void beginSession(const std::string& bookPath);  // reader onEnter
  void countPageTurn();                             // forward page turn
  void pauseSession();                              // sub-activity opened
  void resumeSession();                             // sub-activity closed
  void endSession();                                // reader onExit (flushes)
  void markBookFinished(const std::string& bookPath);

  uint32_t getSessionSeconds() const { return sessionSecondsTotal; }
  uint32_t getSessionPages() const { return sessionPagesTotal; }
};

#define READING_TRACKER ReadingTracker::getInstance()
```

- [ ] **Step 2: Implement the tracker**

Create `src/util/ReadingTracker.cpp`:

```cpp
#include "util/ReadingTracker.h"

#include <Arduino.h>  // millis()

#include "ReadingStatsModel.h"  // cappedDwellSeconds
#include "ReadingStatsStore.h"

ReadingTracker ReadingTracker::instance;

void ReadingTracker::accruePage() {
  if (!active) {
    return;
  }
  const uint32_t secs = cappedDwellSeconds(pageStartMs, millis());
  pendingSeconds += secs;
  sessionSecondsTotal += secs;
  pageStartMs = millis();
}

void ReadingTracker::flush() {
  if (!currentBook.empty() && (pendingSeconds > 0 || pendingPages > 0)) {
    READING_STATS.addReadingTime(currentBook, pendingSeconds, pendingPages);
  }
  pendingSeconds = 0;
  pendingPages = 0;
  turnsSinceFlush = 0;
}

void ReadingTracker::beginSession(const std::string& bookPath) {
  // If a different book was open, flush it first.
  if (active && !currentBook.empty() && currentBook != bookPath) {
    accruePage();
    flush();
  }
  currentBook = bookPath;
  pageStartMs = millis();
  active = true;
}

void ReadingTracker::countPageTurn() {
  if (!active) {
    return;
  }
  accruePage();              // bank the time spent on the page being left
  pendingPages += 1;
  sessionPagesTotal += 1;
  if (++turnsSinceFlush >= kFlushEveryNTurns) {
    flush();
  }
}

void ReadingTracker::pauseSession() {
  if (active) {
    accruePage();  // bank time so far; stop timing while suspended
    active = false;
  }
}

void ReadingTracker::resumeSession() {
  if (!currentBook.empty()) {
    pageStartMs = millis();
    active = true;
  }
}

void ReadingTracker::endSession() {
  accruePage();
  flush();
  active = false;
  currentBook.clear();
}

void ReadingTracker::markBookFinished(const std::string& bookPath) {
  READING_STATS.markFinished(bookPath);
}
```

- [ ] **Step 3: Build**

Run: `pio run`
Expected: compiles clean.

- [ ] **Step 4: Commit**

```bash
bin/clang-format-fix
git add src/util/ReadingTracker.h src/util/ReadingTracker.cpp
git commit -m "$(printf 'feat(stats): add ReadingTracker session timing singleton\n\nSupported by Claude Opus 4.8')"
```

### Task 2.5: Hook the tracker into the EPUB reader

**Files:**
- Modify: `src/activities/reader/EpubReaderActivity.cpp` (`onEnter` ~`:194`, `pageTurn` ~`:787`, `loop` end-of-book ~`:243`, `onExit` ~`:206`, sub-activity launches ~`:316`)

Reference (verbatim) anchors from research — see `pageTurn` at line 787 (`lastPageTurnTime = millis();`), `onEnter` recent-books add at line 197, `onExit` at line 206-232, `atEndOfBook` boolean at line 243.

- [ ] **Step 1: Begin the session on enter**

In `EpubReaderActivity::onEnter()`, right after `RECENT_BOOKS.addBook(...)` (line ~197), add:

```cpp
  READING_TRACKER.beginSession(epub->getPath());
```

Add `#include "util/ReadingTracker.h"` to the file's includes.

- [ ] **Step 2: Count forward page turns**

In `EpubReaderActivity::pageTurn(bool isForwardTurn)`, after `lastPageTurnTime = millis();` (line ~787), add:

```cpp
  if (isForwardTurn) {
    READING_TRACKER.countPageTurn();
  }
```

- [ ] **Step 3: Mark finished at end-of-book (once)**

In `loop()`, inside the `if (atEndOfBook)` handling (line ~264, where `pendingReadFolderMove` is set), use the existing transition guard so it fires once. Add a member `bool statsFinishedMarked = false;` to `EpubReaderActivity.h`, then:

```cpp
  if (atEndOfBook) {
    pendingReadFolderMove = SETTINGS.moveFinishedToReadFolder && !isInReadFolder(epub->getPath());
    if (!statsFinishedMarked) {
      READING_TRACKER.markBookFinished(epub->getPath());
      statsFinishedMarked = true;
    }
  } else {
    pendingReadFolderMove = false;
    statsFinishedMarked = false;
  }
```

- [ ] **Step 4: Pause/resume across the reader menu sub-activity**

In `loop()` where the reader menu is launched via `startActivityForResult(std::make_unique<EpubReaderMenuActivity>(...), lambda)` (line ~316), call `READING_TRACKER.pauseSession();` immediately before the launch, and add `READING_TRACKER.resumeSession();` as the first line of the result-handler lambda.

(The dwell cap already prevents inflation if a pause is ever missed; pause/resume just makes menu time not count.)

- [ ] **Step 5: End the session on exit**

In `EpubReaderActivity::onExit()` (line ~206), after `Activity::onExit();`, add:

```cpp
  READING_TRACKER.endSession();
```

- [ ] **Step 6: Build**

Run: `pio run`
Expected: compiles clean.

- [ ] **Step 7: Commit**

```bash
bin/clang-format-fix
git add src/activities/reader/EpubReaderActivity.cpp src/activities/reader/EpubReaderActivity.h
git commit -m "$(printf 'feat(stats): track reading time and pages in EPUB reader\n\nSupported by Claude Opus 4.8')"
```

### Task 2.6: Hook the TXT and XTC readers (parity)

**Files:**
- Modify: `src/activities/reader/TxtReaderActivity.cpp`, `src/activities/reader/XtcReaderActivity.cpp`

- [ ] **Step 1: Mirror the begin/end/page hooks**

In each of `TxtReaderActivity` and `XtcReaderActivity`: add `#include "util/ReadingTracker.h"`; call `READING_TRACKER.beginSession(<bookPath>);` where the book is opened / added to recents (TxtReaderActivity.cpp:43, XtcReaderActivity.cpp:42 are the `addBook` sites), `READING_TRACKER.endSession();` in `onExit()`, and `READING_TRACKER.countPageTurn();` at each forward page advance (locate the page-advance handler analogous to EPUB's `pageTurn`). If a reader lacks a clean end-of-book signal, skip `markBookFinished` for it (document the omission in the commit body).

- [ ] **Step 2: Build**

Run: `pio run`
Expected: compiles clean.

- [ ] **Step 3: Commit**

```bash
bin/clang-format-fix
git add src/activities/reader/TxtReaderActivity.cpp src/activities/reader/XtcReaderActivity.cpp
git commit -m "$(printf 'feat(stats): track reading in TXT and XTC readers\n\nSupported by Claude Opus 4.8')"
```

### Task 2.7: i18n strings for stats + ranks

**Files:**
- Modify: `lib/I18n/translations/english.yaml`, `lib/I18n/translations/german.yaml`

- [ ] **Step 1: Add keys to English**

In `lib/I18n/translations/english.yaml`, add:

```yaml
STR_STATS: "Chronicle"
STR_STAT_TOTAL_TIME: "Time read"
STR_STAT_TOTAL_PAGES: "Pages read"
STR_STAT_BOOKS_FINISHED: "Tomes finished"
STR_STAT_SESSION: "This session"
STR_STAT_RANK: "Rank"
STR_RANK_0: "Squire"
STR_RANK_1: "Scout"
STR_RANK_2: "Adventurer"
STR_RANK_3: "Veteran"
STR_RANK_4: "Hero"
STR_RANK_5: "Champion"
STR_RANK_6: "Grandmaster"
STR_RANK_7: "Legend"
```

- [ ] **Step 2: Add keys to German**

In `lib/I18n/translations/german.yaml`, add:

```yaml
STR_STATS: "Chronik"
STR_STAT_TOTAL_TIME: "Lesezeit"
STR_STAT_TOTAL_PAGES: "Gelesene Seiten"
STR_STAT_BOOKS_FINISHED: "Beendete Werke"
STR_STAT_SESSION: "Diese Sitzung"
STR_STAT_RANK: "Rang"
STR_RANK_0: "Knappe"
STR_RANK_1: "Spaeher"
STR_RANK_2: "Abenteurer"
STR_RANK_3: "Veteran"
STR_RANK_4: "Held"
STR_RANK_5: "Meister"
STR_RANK_6: "Grossmeister"
STR_RANK_7: "Legende"
```

- [ ] **Step 3: Regenerate + build (keys survive only once referenced)**

Run: `python scripts/gen_i18n.py lib/I18n/translations lib/I18n/ && pio run`
Expected: compiles. (Keys are referenced in Tasks 2.8-2.9; until then `--strip-unused` may drop them, which is fine.)

- [ ] **Step 4: Commit (YAML only; generated headers are gitignored)**

```bash
git add lib/I18n/translations/english.yaml lib/I18n/translations/german.yaml
git commit -m "$(printf 'feat(i18n): add stats and reader-rank strings (en, de)\n\nSupported by Claude Opus 4.8')"
```

### Task 2.8: `StatsActivity` screen

**Files:**
- Create: `src/activities/stats/StatsActivity.h`, `src/activities/stats/StatsActivity.cpp`

Model on `StatusBarSettingsActivity` (constructor with `"Stats"` name, `onEnter/onExit/loop/render`, `ButtonNavigator`). Render via `GUI.drawHeader` + `GUI.drawList` (label in `rowTitle`, value in the 4th `rowValue` callback) + `GUI.drawButtonHints`. Read values from `READING_STATS.getModel()` and `READING_TRACKER`.

- [ ] **Step 1: Header**

Create `src/activities/stats/StatsActivity.h`:

```cpp
#pragma once
#include "activities/Activity.h"
#include "util/ButtonNavigator.h"

// Read-only "Chronicle" screen: reader rank + reading statistics.
class StatsActivity final : public Activity {
 public:
  explicit StatsActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
      : Activity("Stats", renderer, mappedInput) {}

  void onEnter() override;
  void onExit() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  ButtonNavigator buttonNavigator;
  int selectedIndex = 0;
};
```

- [ ] **Step 2: Implementation**

Create `src/activities/stats/StatsActivity.cpp`:

```cpp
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
  const int bannerY = metrics.topPadding + metrics.headerHeight + metrics.verticalSpacing;
  renderer.drawCenteredText(MEDIEVALSHARP_28_FONT_ID, bannerY, tr(rankNameId(rank)), true);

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
          case 0: return tr(rankNameId(rank));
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
```

(If `StrId::STR_BACK`, `STR_DIR_UP`, `STR_DIR_DOWN` differ in name, grep `lib/I18n/translations/english.yaml` for the existing back/up/down keys used by `StatusBarSettingsActivity.cpp` and match them.)

- [ ] **Step 3: Build**

Run: `pio run`
Expected: compiles clean (the i18n keys from Task 2.7 are now referenced, so they survive `--strip-unused`).

- [ ] **Step 4: Commit**

```bash
bin/clang-format-fix
git add src/activities/stats/StatsActivity.h src/activities/stats/StatsActivity.cpp
git commit -m "$(printf 'feat(stats): add Chronicle stats screen\n\nSupported by Claude Opus 4.8')"
```

### Task 2.9: Wire the stats screen into the Home menu

**Files:**
- Modify: `src/activities/ActivityManager.h` (enum `:19`, navigation decls `:82-93`), `src/activities/ActivityManager.cpp` (`goToStats` + include)
- Modify: `src/activities/home/HomeActivity.h` (index helpers `:34-57`, decl `:62`), `src/activities/home/HomeActivity.cpp` (count `:24`, switch `:187`, labels/icons `:234`, handler `:279`)

> CRITICAL: `getMenuItemCount()`, both index helpers, the label vector, and the icon vector must all agree on the position of the new entry. This plan puts STATS **after SETTINGS_MENU** (last).

- [ ] **Step 1: Add the enum value**

In `src/activities/ActivityManager.h:19`:

```cpp
enum class HomeMenuItem { NONE, FILE_BROWSER, RECENTS, OPDS_BROWSER, FILE_TRANSFER, SETTINGS_MENU, STATS };
```

- [ ] **Step 2: Add the navigation wrapper**

In `ActivityManager.h` near the other `goTo...` decls (`:82-93`):

```cpp
  void goToStats();
```

In `ActivityManager.cpp`, add `#include "stats/StatsActivity.h"` with the activity includes, and near `goToSettings()` (`:176`):

```cpp
void ActivityManager::goToStats() { replaceActivity(std::make_unique<StatsActivity>(renderer, mappedInput)); }
```

- [ ] **Step 3: Bump the menu count**

In `HomeActivity.cpp:23-24`:

```cpp
  int count = 5;  // File Browser, Recents, File transfer, Settings, Stats
```

- [ ] **Step 4: Extend both index helpers (after Settings)**

In `HomeActivity.h`, `menuItemToIndex` (after the `SETTINGS_MENU` line ~`:44`):

```cpp
    if (item == HomeMenuItem::SETTINGS_MENU) return i;
    ++i;
    if (item == HomeMenuItem::STATS) return i;
    return 0;
```

In `indexToMenuItem`, change the last `SETTINGS_MENU` check to increment, then add STATS (~`:55`):

```cpp
    if (idx == i++) return HomeMenuItem::SETTINGS_MENU;
    if (idx == i) return HomeMenuItem::STATS;
    return HomeMenuItem::NONE;
```

- [ ] **Step 5: Add the switch case + handler**

In `HomeActivity.cpp` `loop()` switch (after `SETTINGS_MENU` case ~`:201`):

```cpp
        case HomeMenuItem::STATS:
          onStatsOpen();
          break;
```

Add the handler near `onSettingsOpen()` (~`:279`):

```cpp
void HomeActivity::onStatsOpen() { activityManager.goToStats(); }
```

Declare it in `HomeActivity.h` (~`:62`): `void onStatsOpen();`

- [ ] **Step 6: Add the label + icon (last position, matching the enum order)**

In `HomeActivity.cpp` `render()` (the `menuItems`/`menuIcons` initializers ~`:234-236`), append `tr(STR_STATS)` and an icon (reuse `Recent` or `Book`; a dedicated dice icon arrives in Phase 3):

```cpp
  std::vector<const char*> menuItems = {tr(STR_BROWSE_FILES), tr(STR_MENU_RECENT_BOOKS), tr(STR_FILE_TRANSFER),
                                        tr(STR_SETTINGS_TITLE), tr(STR_STATS)};
  std::vector<UIIcon> menuIcons = {Folder, Recent, Transfer, Settings, Book};
```

(The OPDS insert at index 2 is unaffected; STATS stays last.)

- [ ] **Step 7: Build + on-device check**

Run: `pio run`
Expected: compiles clean. On device: Home shows a "Chronicle" entry; selecting it opens the stats screen; Back returns to Home with the Chronicle row highlighted.

- [ ] **Step 8: Commit**

```bash
bin/clang-format-fix
git add src/activities/ActivityManager.h src/activities/ActivityManager.cpp src/activities/home/HomeActivity.h src/activities/home/HomeActivity.cpp
git commit -m "$(printf 'feat(stats): add Chronicle entry to home menu\n\nSupported by Claude Opus 4.8')"
```

### Task 2.10: End-to-end verification (on device)

- [ ] **Step 1: Read a book, watch stats grow**

Flash (`pio run -t upload` with a configured `platformio.local.ini`), open a book, turn ~10 pages over a minute, exit to Home, open Chronicle. Expected: "Time read" and "Pages read" reflect the session; "This session" matches.

- [ ] **Step 2: Verify persistence across reboot**

Power-cycle, reopen Chronicle. Expected: total time/pages persist (`/.crosspoint/reading_stats.json` present); "This session" resets to 0.

- [ ] **Step 3: Verify finished-book counter**

Page to end-of-book. Expected: "Tomes finished" increments by exactly 1 (paging back and to the end again does not double-count within the session).

- [ ] **Step 4: Heap check**

With `python3 scripts/debugging_monitor.py`, confirm free heap before/after opening Chronicle is stable (no leak across repeated open/close).

---

## Phase 3: Adventurer visual theme

**Outcome:** a fifth UI theme `ADVENTURER`, selectable in Settings and default for this edition, restyling headers/lists/popups/tabs/keyboard/battery with parchment-style framing and dice iconography, using the MedievalSharp display font for headings.

### Task 3.1: Register an empty theme (inherits BaseTheme)

**Files:**
- Create: `src/components/themes/adventurer/AdventurerTheme.h`, `AdventurerTheme.cpp`
- Modify: `src/CrossPointSettings.h` (enum `:164`), `src/components/UITheme.cpp` (include + switch), `src/SettingsList.h` (picker), `lib/I18n/translations/english.yaml`, `german.yaml`

- [ ] **Step 1: Theme skeleton with its own metrics**

Create `src/components/themes/adventurer/AdventurerTheme.h`. Copy the full `RoundedRaffMetrics` literal as the starting point for `AdventurerMetrics::values` (all `ThemeMetrics` fields in struct order; the agent confirmed RoundedRaff does this), then declare the subclass overriding the methods restyled in later tasks:

```cpp
#pragma once
#include "components/themes/BaseTheme.h"
class GfxRenderer;

namespace AdventurerMetrics {
// Copy BaseMetrics::values verbatim, then adjust border/padding/popup fields in Task 3.2+.
constexpr ThemeMetrics values = { /* all ThemeMetrics fields, in order */ };
}  // namespace AdventurerMetrics

class AdventurerTheme : public BaseTheme {
 public:
  void drawHeader(const GfxRenderer& renderer, Rect rect, const char* title,
                  const char* subtitle = nullptr) const override;
};
```

For Step 1, the `.cpp` may simply delegate to the base implementation (so the build is green before real styling):

```cpp
#include "components/themes/adventurer/AdventurerTheme.h"

#include <GfxRenderer.h>

void AdventurerTheme::drawHeader(const GfxRenderer& renderer, Rect rect, const char* title,
                                 const char* subtitle) const {
  BaseTheme::drawHeader(renderer, rect, title, subtitle);
}
```

- [ ] **Step 2: Add the enum value**

In `src/CrossPointSettings.h:164`:

```cpp
enum UI_THEME { CLASSIC = 0, LYRA = 1, LYRA_3_COVERS = 2, ROUNDEDRAFF = 3, ADVENTURER = 4 };
```

- [ ] **Step 3: Register in the theme switch**

In `src/components/UITheme.cpp`, add `#include "components/themes/adventurer/AdventurerTheme.h"`, and a case in `setTheme()`:

```cpp
    case CrossPointSettings::UI_THEME::ADVENTURER:
      LOG_DBG("UI", "Using Adventurer theme");
      currentTheme = std::make_unique<AdventurerTheme>();
      currentMetrics = &AdventurerMetrics::values;
      break;
```

- [ ] **Step 4: Add to the settings picker + i18n**

In `src/SettingsList.h:125-128`, append `StrId::STR_THEME_ADVENTURER` to the theme enum list (order must match the `UI_THEME` enum). Add `STR_THEME_ADVENTURER: "Adventurer"` to `english.yaml` and `STR_THEME_ADVENTURER: "Abenteurer"` to `german.yaml`.

- [ ] **Step 5: Build**

Run: `python scripts/gen_i18n.py lib/I18n/translations lib/I18n/ && pio run`
Expected: compiles; the new theme appears in Settings > Display > UI Theme and is selectable (renders identically to Classic for now).

- [ ] **Step 6: Commit**

```bash
bin/clang-format-fix
git add src/components/themes/adventurer/ src/CrossPointSettings.h src/components/UITheme.cpp src/SettingsList.h lib/I18n/translations/english.yaml lib/I18n/translations/german.yaml
git commit -m "$(printf 'feat(theme): register Adventurer theme (inherits base)\n\nSupported by Claude Opus 4.8')"
```

### Task 3.2: Ornate header + metrics styling

**Files:**
- Modify: `src/components/themes/adventurer/AdventurerTheme.{h,cpp}`

- [ ] **Step 1: Tune the metrics literal**

In `AdventurerMetrics::values`, set: `popupCornerRadius = 0`, `popupFrameThickness = 3`, `popupTextBold = true`, increase `headerHeight` slightly for a rule line, and any list-row paddings desired. (These restyle popups and spacing without code, per the metrics-driven `drawPopup`.)

- [ ] **Step 2: Implement an ornate header**

Replace `AdventurerTheme::drawHeader` to draw the title in the display font and a double-rule underline with corner ticks. Use only crisp 1-bit primitives (`drawLine`, `drawRect`, `fillRect`, `drawText`, `truncatedText`, `getTextWidth`) so it stays sharp on e-ink. Keep the inherited `drawBatteryRight(...)` call for the battery (copy its block from the verbatim `BaseTheme::drawHeader`). Draw the title with `MEDIEVALSHARP_18_FONT_ID`. Example structure:

```cpp
void AdventurerTheme::drawHeader(const GfxRenderer& renderer, Rect rect, const char* title,
                                 const char* subtitle) const {
  // battery (copy the BaseTheme block, including the fillRect "hide last battery" clear)
  // ...
  if (title) {
    auto t = renderer.truncatedText(MEDIEVALSHARP_18_FONT_ID, title, rect.width - 80);
    renderer.drawCenteredText(MEDIEVALSHARP_18_FONT_ID, rect.y + 4, t.c_str(), true);
    const int ruleY = rect.y + rect.height - 6;
    renderer.drawLine(rect.x + 10, ruleY, rect.x + rect.width - 10, ruleY);
    renderer.drawLine(rect.x + 10, ruleY + 3, rect.x + rect.width - 10, ruleY + 3);
    // corner ticks
    renderer.drawLine(rect.x + 10, ruleY, rect.x + 10, ruleY + 3);
    renderer.drawLine(rect.x + rect.width - 10, ruleY, rect.x + rect.width - 10, ruleY + 3);
  }
}
```

Add `#include "fontIds.h"` and `#include "CrossPointSettings.h"` as needed.

- [ ] **Step 3: Build + on-device visual check**

Run: `pio run`
Expected: compiles. On device with Adventurer theme active: headers show the display font + double-rule. Confirm the battery still renders and the title does not overlap it.

- [ ] **Step 4: Commit**

```bash
bin/clang-format-fix
git add src/components/themes/adventurer/AdventurerTheme.h src/components/themes/adventurer/AdventurerTheme.cpp
git commit -m "$(printf 'feat(theme): ornate header for Adventurer theme\n\nSupported by Claude Opus 4.8')"
```

### Task 3.3: Dice iconography

**Files:**
- Modify: `src/components/themes/BaseTheme.h` (`UIIcon` enum `:103`)
- Create: dice icon bitmap header(s) under `src/components/icons/` (e.g. `d20.h`), 1-bit packed (1=white, 0=black), drawn via `renderer.drawIcon(...)`
- Modify: the icon-drawing path used by lists/menus to map the new `UIIcon` to the bitmap

- [ ] **Step 1: Add icon enum value(s)**

In `BaseTheme.h:103`, extend: `enum UIIcon { ..., Bookmark, Dice };`

- [ ] **Step 2: Create a filled d20 bitmap**

Create `src/components/icons/d20.h` as a `static const uint8_t d20[]` (e.g. 24x24, 1-bit packed, MSB-first, `1`=white/`0`=black, dimensions in a comment) following the `Logo120.h` format. Generate the bytes from a small filled-silhouette source (a script or hand-drawn); keep it a filled shape (thin strokes vanish on e-ink).

- [ ] **Step 3: Route the icon**

Find where `UIIcon` values are turned into bitmaps for `drawButtonMenu`/`drawList` (grep `UIIcon` in `BaseTheme.cpp` and `src/components/icons/`), and add a `case Dice:` that draws `d20`. Then set the Home "Chronicle" menu icon (Task 2.9 Step 6) and the stats screen to use `Dice`.

- [ ] **Step 4: Build + visual check**

Run: `pio run`
Expected: compiles; the Chronicle menu entry shows the d20 icon under the Adventurer theme.

- [ ] **Step 5: Commit**

```bash
bin/clang-format-fix
git add src/components/themes/BaseTheme.h src/components/icons/d20.h src/components/themes/
git commit -m "$(printf 'feat(theme): add d20 icon\n\nSupported by Claude Opus 4.8')"
```

### Task 3.4: Restyle lists, tabs, keyboard, battery (iterative)

**Files:**
- Modify: `src/components/themes/adventurer/AdventurerTheme.{h,cpp}`

- [ ] **Step 1: Override `drawList`** with a framed selection (a `drawRect` border around the selected row instead of a solid fill, or a fill plus end-flourishes). Start from the verbatim `BaseTheme::drawList` body and adjust the selection drawing; keep `truncatedText`/`getTextWidth` usage intact.
- [ ] **Step 2: Override `drawTabBar`** with a parchment-tab look (model on `RoundedRaffTheme::drawTabBar`, swap rounded fills for ruled boxes).
- [ ] **Step 3: Override `drawKeyboardKey`** for rune-like keys (or rely on metrics: `keyboardKeyCornerRadius`, `keyboardFillUnselected`).
- [ ] **Step 4: Override `fillBatteryIcon`** to a potion/vial silhouette (filled fraction = charge), copying the charging-bolt handling from the verbatim base implementation.
- [ ] **Step 5: Build + on-device pass** after each override; verify no clipping and that the home cover/menu still render. Run: `pio run`.
- [ ] **Step 6: Commit** each override separately (one concern per commit), e.g. `feat(theme): framed list selection`, `feat(theme): parchment tab bar`, etc.

### Task 3.5: Make Adventurer the edition default

**Files:**
- Modify: `src/CrossPointSettings.h` (the `uiTheme` default member initializer)

- [ ] **Step 1: Change the default**

Find `uint8_t uiTheme = LYRA;` in `src/CrossPointSettings.h` and change to:

```cpp
  uint8_t uiTheme = ADVENTURER;
```

- [ ] **Step 2: Build + verify fresh-config default**

Run: `pio run`. On a device with no `settings.json` (or after clearing it), confirm the Adventurer theme is active on first boot.

- [ ] **Step 3: Commit**

```bash
git add src/CrossPointSettings.h
git commit -m "$(printf 'feat(theme): default to Adventurer theme in this edition\n\nSupported by Claude Opus 4.8')"
```

---

## Phase 4: Loadscreens

**Outcome:** a themed boot emblem with a randomized flavor line, and a themed sleep image.

### Task 4.1: Boot emblem + flavor text

**Files:**
- Create: `src/images/AdventurerEmblem.h` (1-bit packed crest/d20, e.g. 120x120, like `Logo120.h`)
- Create: `src/util/FlavorLines.h` (static flavor-line table)
- Modify: `src/activities/boot_sleep/BootActivity.cpp`
- Modify: `lib/I18n/translations/english.yaml`, `german.yaml` (flavor strings, if localized)

- [ ] **Step 1: Create the emblem bitmap**

Create `src/images/AdventurerEmblem.h` as a `static const uint8_t AdventurerEmblem[]` (120x120, 1-bit packed, format per `Logo120.h`).

- [ ] **Step 2: Flavor-line table**

Create `src/util/FlavorLines.h` with a fixed array of `StrId`s (localized) or `const char*` (if not localized). If localized, add `STR_FLAVOR_0..N` to both YAMLs, e.g. EN "Rolling for initiative...", "Unfurling the map...", "Sharpening the quill..."; DE "Wuerfle Initiative...", "Entrolle die Karte...", "Spitze die Feder...". Provide an accessor:

```cpp
#pragma once
#include <I18n.h>
inline const char* randomFlavorLine() {
  static const StrId kLines[] = {StrId::STR_FLAVOR_0, StrId::STR_FLAVOR_1, StrId::STR_FLAVOR_2};
  const size_t n = sizeof(kLines) / sizeof(kLines[0]);
  return I18N.get(kLines[esp_random() % n]);
}
```

(`esp_random()` is available on-device; include `<esp_random.h>` / `<Arduino.h>` as needed.)

- [ ] **Step 3: Use them on boot**

In `BootActivity::onEnter()`, replace the `Logo120` draw with `AdventurerEmblem`, and replace the `tr(STR_BOOTING)` line with `randomFlavorLine()`:

```cpp
  renderer.drawImage(AdventurerEmblem, (pageWidth - 120) / 2, (pageHeight - 120) / 2, 120, 120);
  renderer.drawCenteredText(MEDIEVALSHARP_18_FONT_ID, pageHeight / 2 + 70, tr(STR_CROSSPOINT), true);
  renderer.drawCenteredText(SMALL_FONT_ID, pageHeight / 2 + 95, randomFlavorLine());
```

- [ ] **Step 4: Build + on-device check**

Run: `python scripts/gen_i18n.py lib/I18n/translations lib/I18n/ && pio run`
Expected: compiles; boot shows the emblem, display-font title, and a rotating flavor line.

- [ ] **Step 5: Commit**

```bash
bin/clang-format-fix
git add src/images/AdventurerEmblem.h src/util/FlavorLines.h src/activities/boot_sleep/BootActivity.cpp lib/I18n/translations/english.yaml lib/I18n/translations/german.yaml
git commit -m "$(printf 'feat(boot): themed emblem and flavor text\n\nSupported by Claude Opus 4.8')"
```

### Task 4.2: Themed sleep image

**Files:**
- Modify: `src/activities/boot_sleep/SleepActivity.cpp` (and asset under `src/images/`)

- [ ] **Step 1: Inspect the sleep-image system**

Read `SleepActivity.cpp` and how `CrossPointState::recentSleepImages` selects an image. Determine whether sleep art is bundled (compiled-in) or loaded from SD, and follow that mechanism to add one themed image.

- [ ] **Step 2: Add one themed sleep image** following the existing pattern (compiled-in `static const uint8_t[]` or SD asset). Keep it a filled-shape 1-bit design.

- [ ] **Step 3: Build + on-device check**

Run: `pio run`
Expected: compiles; entering sleep shows the themed image at least once in rotation.

- [ ] **Step 4: Commit**

```bash
bin/clang-format-fix
git add src/activities/boot_sleep/SleepActivity.cpp src/images/
git commit -m "$(printf 'feat(sleep): themed sleep image\n\nSupported by Claude Opus 4.8')"
```

---

## Cross-cutting wrap-up

### Task 5.1: Full regression build + tests

- [ ] **Step 1:** `pio run -t clean && pio run` — expect 0 errors/warnings.
- [ ] **Step 2:** `pio run -t unit-tests` — expect all host tests green.
- [ ] **Step 3:** On device: smoke-test reading, Chronicle, theme switch (all 5 themes still render), boot, sleep. Monitor heap.

### Task 5.2: Optional spawn-task cleanup (do NOT bundle here)

- [ ] The research surfaced a dead member `EpubReaderActivity.h:34 skipNextButtonCheck` (declared, never used). If desired, remove it in a SEPARATE commit/PR, not as part of a feature commit.

### Task 5.3: Create the GitHub repo + push (confirm with user first)

- [ ] **Step 1:** Confirm with the user before any push (outward-facing, hard to reverse).
- [ ] **Step 2:** `gh repo create SurprisedDuck/crosspoint-adventurer --public --source . --remote origin --description "CrossPoint Reader, Adventurer's Edition"` (or private), then `git push -u origin master`.
- [ ] **Step 3:** Verify the SurprisedDuck identity on the pushed commits.

---

## Self-review (completed by author)

**Spec coverage:** theme (Phase 3) ✓; reading time global+per-book (Tasks 2.2-2.5) ✓; pages + finished books (2.2, 2.5) ✓; current session RAM-only (2.4) ✓; reader rank (2.1, 2.8) ✓; stats screen from Home (2.8-2.9) ✓; MedievalSharp builtin headings-only (Phase 1, used in 2.8/3.2/4.1) ✓; loadscreens boot+flavor+sleep (Phase 4) ✓; i18n en+de (2.7, 3.1, 4.1) ✓; fork/branding + non-affiliation (Phase 0) ✓; host tests (2.1-2.2) ✓; no streak/WPM (honored: HalClock has no date, X4 RTC drifts) ✓.

**Type consistency:** `readerRankIndex`/`kReaderRankCount`/`kReaderRankThresholdsSeconds` consistent across 2.1/2.8; `cappedDwellSeconds`/`kMaxPageDwellSeconds`/`kMaxBookStats`/`ReadingStatsModel`/`BookStat` consistent across 2.2/2.3/2.4; `READING_STATS`/`READING_TRACKER` macros consistent; `HomeMenuItem::STATS` and the four coordinated menu sites consistent (2.9).

**Placeholder scan:** the only deliberately-deferred concrete artifacts are binary/asset bytes (font TTF via download, d20/emblem/sleep bitmaps generated from art) and the full 80-field `ThemeMetrics` literal (explicit "copy BaseMetrics::values and adjust" with the exact fields named) — these are instructions to produce real artifacts with a named source/tool, not vague requirements. Reader-specific page-advance hook sites for TXT/XTC (2.6) are described by their `addBook` anchor lines because their exact page-turn method names were not captured verbatim; locate-and-mirror is specified.

**Scope note:** SCOPE.md frames upstream as intentionally minimal; statistics + theming are deliberate FORK divergences (not upstream PRs), which is why this lives in `SurprisedDuck/crosspoint-adventurer`, not a contribution branch.
