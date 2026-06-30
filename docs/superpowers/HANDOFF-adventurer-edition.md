# Adventurer's Edition: Handoff & Compile Checklist

Date: 2026-06-30
Branch: `feat/adventurer-edition` (24 feature commits on top of upstream `master` / release 1.4.1)
Not merged to `master`, not pushed.

## Status

All 5 planned phases are implemented:

| Phase | What | Verified on this machine? |
|---|---|---|
| 0 Branding | version `1.4.1-adventurer`, README non-affiliation note | git-checked |
| 1 Font | MedievalSharp 18/28 built-in (generated, registered) | font generator ran (378 glyphs OK); compile NOT run |
| 2 Statistics | pure model + rank + dwell (host-tested), store, tracker, reader hooks, Chronicle screen, Home menu | **host unit tests 10/10 (real gtest)**; embedded layer read-reviewed; compile NOT run |
| 3 Theme | Adventurer theme (header, popup, d20 icon, battery, tabs, keyboard), default | structure verified (63/63 metrics fields); compile + visual NOT run |
| 4 Loadscreens | boot emblem + flavor text, themed sleep image | i18n generated clean; compile + visual NOT run |

A final "substitute-compiler" code review (reading every changed file against the real headers) returned **APPROVE, 0 blockers, 0 important issues**, only cosmetic on-device items (below).

**The one thing no host could verify: a real `pio run` and on-device behavior.** This machine had no PlatformIO. Do the steps below before relying on it.

## 1. Compile (the real gate)

```bash
cd "/Users/jannik/Documents/Claude Code/crosspoint-adventurer"
pio run -t clean && pio run            # env `default` = the X4 dev build
```

**Most likely first-compile snag (and it's benign):** the new `StrId` keys (`STR_RANK_0..7`, `STR_FLAVOR_0..4`, `STR_STAT_*`, `STR_STATS`, `STR_THEME_ADVENTURER`) live only in the gitignored `lib/I18n/I18nKeys.h`, which `pio run` regenerates from the YAML via the `pre:scripts/gen_i18n.py` step. A clean `pio run` handles this automatically. If you ever see "STR_RANK_0 is not a member of StrId", force-regenerate:

```bash
python scripts/gen_i18n.py lib/I18n/translations lib/I18n/
```

If `pio run` surfaces other errors, they will be ordinary embedded-compile issues (an include, a signature) since the logic and structure are already verified. Fix, rebuild.

## 2. Host unit tests (already green here; re-run any time)

```bash
pio run -t unit-tests
# or: cmake -S test -B build/test && cmake --build build/test && ctest --test-dir build/test --output-on-failure -j
```

The new `reading_stats` suite (ReaderRank thresholds, dwell cap/wrap, model accumulation + 64-cap eviction + finish-once) passes 10/10. Note the suite registers under gtest **suite** names (`ReaderRank.*`, `DwellHelper.*`, `StatsModel.*`), not the target name, so filter with `-R "ReaderRank|DwellHelper|StatsModel"` if filtering.

## 3. Flash + on-device verification

```bash
# create platformio.local.ini with your upload_port first, then:
pio run -t upload && python3 scripts/debugging_monitor.py
```

Check:
- [ ] **Boot** shows the Adventurer emblem, the title in the MedievalSharp display font, and a random flavor line ("Rolling for initiative...", etc.).
- [ ] **Theme** is Adventurer by default (Settings > Display > UI Theme lists "Adventurer"/"Abenteurer"). Ornate header rule, d20 icon on the Chronicle menu entry, segmented battery, tab underline, framed keycaps.
- [ ] **Chronicle** screen (new Home menu entry, last position): shows rank (big display font), time read, pages read, tomes finished, this session. Back returns to Home.
- [ ] **Reading** a book then reopening Chronicle: time + pages grew; finish a book → "Tomes finished" +1 (once). Reboot → totals persist (`/.crosspoint/reading_stats.json`), "this session" resets to 0.
- [ ] **Sleep** shows the emblem + MedievalSharp title.
- [ ] **Heap** (`ESP.getFreeHeap()`) stable opening/closing Chronicle and switching themes; > 50 KB free.
- [ ] All 4 orientations render the header without the title overrunning the battery.

## 4. Cosmetic items flagged by review (on-device judgment calls)

1. `AdventurerTheme::drawHeader` centers the title without reserving the battery's right-edge width: a very long title could visually run under the battery on a narrow screen. Tweak offset if needed.
2. Menu selection uses a light-gray dither (so the black d20 stays visible). Confirm it reads as "selected" vs white tiles on the panel.
3. The d20 is a clean filled hexagon-with-facet; add pips/number later if you want more die detail (edit `src/components/icons/d20.h`).
4. Tab focused-selection draws inverted (white-on-black). Verify legibility.

## 5. Deliberate scope/behavior notes (not bugs)

- **`drawList` was intentionally NOT overridden** by the theme. It is the most intricate method and feeds every list screen; re-implementing it without a compiler was judged too risky for the visual gain. Lists render in the Classic style under Adventurer. Add a restyle later on-device if desired.
- **TXT books don't increment "tomes finished"** (their last-page path goes straight Home with no clean once-fire signal). EPUB and XTC do. Reading time is still tracked for TXT.
- **`std::make_unique<StatsActivity>`** in `goToStats()` uses the same pattern as every other `goTo*` in `ActivityManager.cpp` (not `makeUniqueNoThrow`); kept consistent with the file rather than introducing a lone exception.
- **`STR_BOOTING`** is now unused (replaced by flavor text) and is stripped at build via `--strip-unused`; harmless. Remove it from the YAMLs if you want a clean translation set.

## 6. Plan corrections the implementers made (the plan doc is slightly behind the code here)

- Plan's `StatsActivity` used `tr(rankNameId(rank))`, which does not compile (`tr` is a macro that prepends `StrId::` to a literal). Code correctly uses `I18N.get(rankNameId(rank))`.
- Plan's MedievalSharp download URL 404'd; the real Google Fonts path (`ofl/medievalsharp/MedievalSharp.ttf`, saved as `MedievalSharp-Regular.ttf`) was used.
- Plan's host-test filter `-R ReadingStatsTest` matches nothing (gtest registers by suite name); use the suite-name filter above.

## 7. Repo creation + push (deferred, needs your go-ahead)

`origin` is preset to `https://github.com/SurprisedDuck/crosspoint-adventurer.git` (repo not yet created). When you're ready, after a successful compile:

```bash
# optional: merge the branch into the fork's master (master = the edition for this fork)
git checkout master && git merge --no-ff feat/adventurer-edition
# create the GitHub repo and push:
gh repo create SurprisedDuck/crosspoint-adventurer --public --source . --remote origin --description "CrossPoint Reader, Adventurer's Edition"
git push -u origin master
```

Recommendation: compile-verify on `feat/adventurer-edition` first, fix any compile issues there, THEN merge to `master` and push, so `master` only ever holds building code.

## Environment used here (for reproducibility)

- Font generation needs: `python` (a shim to `python3` was created on PATH), `fonttools`, `freetype-py`, `pyyaml`, and `ruby` (for `build-font-ids.sh`).
- Host tests need: `cmake` + network (gtest is fetched).
- `clang-format` was absent, so `bin/clang-format-fix` was skipped on every commit. Run it once on your machine before pushing if you want CI's format check to pass:
  `find src -name "*.cpp" -o -name "*.h" | xargs clang-format -i` then commit the (cosmetic) reformat.
