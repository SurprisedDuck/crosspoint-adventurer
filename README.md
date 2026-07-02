# CrossPoint: Adventurer's Edition

A personal fork of [CrossPoint Reader](https://github.com/crosspoint-reader/crosspoint-reader) that turns the
Xteink X4 into a fantasy/tabletop reading companion: a parchment-and-dice UI theme, a **Chronicle** of your
reading, and an eight-tier **Reader Rank** you climb as you read.

Everything the upstream reader does still works. This edition adds a coat of themed paint and a reading-stats
layer on top.

- **Base:** CrossPoint release `1.4.1` (firmware version reports as `1.4.1-adventurer`)
- **Device:** Xteink [X4](https://www.xteink.com/products/xteink-x4) (ESP32-C3)
- **Repo:** [SurprisedDuck/crosspoint-adventurer](https://github.com/SurprisedDuck/crosspoint-adventurer)
- **Upstream:** https://github.com/crosspoint-reader/crosspoint-reader

> Not affiliated with, endorsed by, or sponsored by Wizards of the Coast. "Dungeons & Dragons" and "D&D" are
> trademarks of Wizards of the Coast; this project does not use them. Not affiliated with Xteink or any device
> manufacturer. Bundled fonts ship under the SIL Open Font License.

---

## What the Adventurer's Edition adds

### Chronicle (reading statistics)

A new **Chronicle** entry on the home menu (marked with a d20 icon) opens a stats screen showing:

- **Rank**: your current Reader Rank, in the large display font
- **Time read**: cumulative reading time
- **Pages read**: cumulative pages turned
- **Tomes finished**: books completed
- **This session**: time read since the device last woke

Reading is tracked across the EPUB, TXT, and XTC readers. Totals persist to `/.crosspoint/reading_stats.json`
on the SD card and survive reboots; the "this session" figure resets each time the device wakes.

### Reader Rank

Time and pages read earn you a rank, climbing through eight tiers:

**Squire → Scout → Adventurer → Veteran → Hero → Champion → Grandmaster → Legend**

Your current rank is shown on the Chronicle screen and on the boot emblem.

### Adventurer theme (default)

A parchment-styled UI theme, enabled by default (switchable under **Settings › Display › UI Theme**):

- Parchment screen frame with an ornate header rule and popup frame
- A d20 die icon on the Chronicle menu entry
- Segmented "hit-point bar" battery indicator
- Carved double-underline on tabs and framed keycaps on the on-screen keyboard
- Corner flourishes on the home-menu tiles, a proclamation-scroll icon, and an interlocked-rings sleep motif

Lists render in the Classic style under this theme (the list renderer is intentionally left un-restyled for
stability). You can switch back to Classic, Lyra, or the other upstream themes at any time.

### MedievalSharp display font + themed loadscreens

- A bundled **MedievalSharp** display font (18 / 28 pt) used for titles, ranks, and loadscreens.
- **Boot screen:** the Adventurer emblem plus a random flavor line ("Rolling for initiative...", "Unfurling
  the map...", "Sharpening the quill...", "Lighting the lantern...", "Gathering the party...").
- **Sleep screen:** the emblem with a MedievalSharp title.

### X4-specific behavior (by design)

The X4 has no dedicated real-time clock, so it has no reliable wall clock across sleep. Two consequences:

- Reading time is measured from the device's monotonic (`millis`) session timer, not a calendar clock.
- There is **no reading streak** feature (a day-over-day streak needs a real calendar date, which the X4 can't
  keep reliably). The X3's DS3231 RTC could support one; this edition targets the X4 and omits it.
- **TXT books do not increment "Tomes finished"** (their end-of-book path has no clean once-only finish signal).
  Reading time is still tracked for TXT. EPUB and XTC count toward tomes finished.

---

## Inherited from CrossPoint

All of upstream's reader functionality is unchanged:

- **Reader engine:** EPUB 2/3 rendering, image handling, hyphenation, kerning, chapter navigation, footnotes,
  bookmarks, go-to-percent, auto page turn, orientation control, focus reading, KOReader progress sync.
- **Formats:** `.epub`, `.xtc/.xtch`, `.txt`, `.bmp`.
- **Library:** folder browser, hidden-file toggle, long-press delete, recent books, SD-cache management.
- **Wireless:** file-transfer web UI, EPUB optimizer, web settings UI/API, WebSocket uploads, WebDAV, AP/STA
  Wi-Fi with QR helpers, Calibre wireless connect, OPDS browser, OTA update checks.
- **Custom fonts** from the SD card, screenshots, 24+ UI languages with RTL support.

See the [User Guide](./USER_GUIDE.md) for the full feature reference.

---

## Install firmware

This is a personal fork, so there are no official Adventurer builds hosted on `crosspointreader.com`. You flash
a `firmware.bin` that you build yourself (see [Development quick start](#development-quick-start)) or download
from this repo's releases, if any are published.

### Web installer (custom .bin)

1. Connect the X4 via USB-C and wake/unlock it.
2. Go to https://crosspointreader.com/#flash-tools, select **X4**, click **Custom .bin**, and upload your
   `firmware.bin`.

### Command line (esptool)

```bash
pip install esptool
esptool.py --chip esp32c3 --port /dev/ttyACM0 --baud 921600 write_flash 0x10000 /path/to/firmware.bin
```

Adjust the port to match your system (macOS: something like `/dev/cu.usbmodem2101`; Linux: `dmesg` after plugging in).

### Reverting to official firmware

Flash the latest official CrossPoint build from https://crosspointreader.com/#flash-tools.

### USB-locked devices (Xteink Unlocker)

Some Xteink units bought from third-party stores (e.g. AliExpress) ship with USB flashing locked from the
factory. Units bought directly from xteink.com are **not** locked. If yours is locked, use the **Xteink
Unlocker** at https://crosspointreader.com/#unlock-tool before flashing.

> ### ⚠️ WARNING: READ THIS BEFORE USING THE UNLOCKER ⚠️
>
> **The only officially supported firmwares in the unlock tool are CrossPoint and CrossInk.** This Adventurer
> fork is built from CrossPoint and keeps OTA support, but the unlocker does not know about it. Flashing an
> unsupported firmware on a USB-locked device can **permanently brick it** or leave it stuck with no recovery
> path once USB flashing re-locks. Do not flash any firmware that lacks OTA on a locked device.

Not sure if your device is locked? Try the web flasher first. If the browser's serial device picker never shows
the device, try a different USB port or browser before assuming it is locked.

---

## Custom SD-card fonts

Convert your own TTF/OTF files into `.cpfont` files that load from the SD card, no reflash required.

1. Go to https://crosspointreader.com/fonts and open the "SD-card font builder" form.
2. Upload up to four styles (regular, bold, italic, bold-italic), set the family name, point sizes, and Unicode range.
3. Download the generated `.cpfont` files.
4. Copy them to the SD card under `/fonts/YourFont/` (or `/.fonts/YourFont/` to hide the folder).
5. Select the font on the device from the font settings.

---

## Documentation

- [User Guide](./USER_GUIDE.md)
- [Adventurer's Edition handoff & compile checklist](./docs/superpowers/HANDOFF-adventurer-edition.md)
- [Design spec](./docs/superpowers/specs/2026-06-30-adventurer-edition-design.md)
- [Web server usage](./docs/webserver.md) · [endpoints](./docs/webserver-endpoints.md)
- [Project scope](./SCOPE.md) · [Contributing docs](./docs/contributing/README.md)

---

## Development quick start

### Prerequisites

- [pioarduino](https://github.com/pioarduino/pioarduino) or VS Code + pioarduino plugin
- Python 3.8+
- `clang-format` 21
- USB-C cable supporting data transfer

### Setup

```bash
git clone --recursive https://github.com/SurprisedDuck/crosspoint-adventurer
cd crosspoint-adventurer

# if cloned without --recursive:
git submodule update --init --recursive
```

### Build / flash / monitor

```bash
pio run                  # build the X4 dev firmware (env: default)
pio run -t upload        # build and flash
```

The i18n string tables (including this edition's rank/flavor/stat strings) are generated from the YAML files in
`lib/I18n/translations/` during the build. If you ever see a `STR_RANK_0 is not a member of StrId` error, force
a regeneration:

```bash
python scripts/gen_i18n.py lib/I18n/translations lib/I18n/
```

### Host unit tests

The reading-stats logic (rank thresholds, dwell cap/wrap, accumulation and eviction) has host-side gtest coverage:

```bash
pio run -t unit-tests
# suites: ReaderRank.*, DwellHelper.*, StatsModel.*
```

### Contributor pre-PR checks

```bash
./bin/clang-format-fix
pio check -e default
pio run -e default
```

### Debugging

```bash
python3 -m pip install pyserial colorama matplotlib
python3 scripts/debugging_monitor.py            # Linux
python3 scripts/debugging_monitor.py /dev/cu.usbmodem2101   # macOS
```

---

## Internals

CrossPoint is aggressive about caching to the SD card to spare the ESP32-C3's ~380KB of RAM. Most design
decisions follow from that constraint.

Book data (parsed metadata and pre-rendered layout sections) is cached under `.crosspoint/` on the SD card, one
directory per book keyed by content hash. This edition adds one file to that directory tree:

```text
.crosspoint/
├── epub_<hash>/         # one directory per book (metadata, cover, layout sections)
├── settings.json        # device settings
├── state.json           # resume/runtime state
├── recent.json          # recent books list
└── reading_stats.json   # Adventurer's Edition: cumulative time, pages, tomes finished
```

Deleting `/.crosspoint` clears all cached metadata (and your Chronicle totals) and forces a full regeneration
on next open. For the on-disk formats, see [docs/file-formats.md](./docs/file-formats.md).

---

## Contributing

This is a personal fork maintained for fun. For upstream contributions, the reading-experience roadmap, and
governance, work with the [upstream project](https://github.com/crosspoint-reader/crosspoint-reader) and its
[contributing docs](./docs/contributing/README.md). Community expectations live in [GOVERNANCE.md](./GOVERNANCE.md);
project scope is in [SCOPE.md](./SCOPE.md).

Huge shoutout to CrossPoint Reader and to [diy-esp32-epub-reader](https://github.com/atomic14/diy-esp32-epub-reader),
which inspired the upstream project.
