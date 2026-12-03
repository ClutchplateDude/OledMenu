# OledMenu

An Arduino menu system for 128x64 SSD1306 OLED displays, built on the
[esp8266-oled-ssd1306](https://github.com/ClutchplateDude/esp8266-oled-ssd1306)
driver. Extracted from the ESP32-ExperimentalBoard firmware (menu system
originally specified in `specs/002-menu-system/` — see `docs/`) so the
ExperimentalBoard and the OpenAstroTech Hand Controller share one
implementation.

## What's inside

- **`src/Menu/`** — the menu core:
  - `MenuItem` (abstract) with nine item types: `ActionMenuItem`,
    `BooleanMenuItem`, `NumericMenuItem` (int16/float, digit-by-digit edit),
    `RangedIntegerMenuItem` (whole number, UP/DOWN step by one with
    wrap-around at a min/max given in the menu file as `IntegerRanged`),
    `MultiIntegerMenuItem` (1–4 grouped integers with unit suffixes and
    optional leading `±` sign, edited part by part in place; `MultiInteger`),
    `StringMenuItem`, `ListMenuItem`, `SubmenuItem`, `LabelMenuItem`.
  - `Menu` — one level of the hierarchy; a single root callback receives
    `"id|value"` payloads for all activity.
  - `MenuNavigator` — scrolling, wraparound navigation, edit-mode routing,
    long-press (750 ms) confirm, virtual "Back" row, `setActive()` gating.
  - `MenuParser` + `DefaultMenuBuilder` — build the whole tree from a
    declarative text definition (grammar in `docs/menu-format.md`).
  - `InputDevice` (abstract) with `RotaryEncoderInput` and `MockInputDevice`
    (drive the menu from the serial monitor — used by the example and tests).
  - Select items (`ListMenuItem`) take over the content area while choosing:
    one option per line with a `>` marker, scroll-while-centred (the marker
    walks to the middle row, the list scrolls, then the marker walks on once
    the first/last option is pinned). UP/DOWN wrap around at the ends
    (wrapping jumps to the top or bottom of the list). Short click
    confirms, long press cancels.
- **`src/Display/`** — `InfoDisplayRender`, the drawing surface the menu
  renders through (fonts and icons included).
- **`src/libs/MappedDict/`** — small flash-dictionary helper used by the icon
  table.

The menu core is `char*`-based, depends only on the Arduino core + libc, and
carries no application coupling — displays and inputs are injected.

## Quick start

See `examples/menu_test/` for a runnable sketch: a text-defined menu driven
over the serial monitor (`u` / `d` / `s`) and rendered to the OLED. In your
own project:

```cpp
#include "Display/InfoDisplayRender.hpp"
#include "Menu/MenuNavigator.hpp"
#include "Menu/MenuParser.hpp"

// 1. Subclass InfoDisplayRender to attach your display
class MyDisplay : public InfoDisplayRender { /* set _display = new SSD1306Wire(...) */ };

// 2. Parse a menu definition (docs/menu-format.md)
DefaultMenuBuilder builder;
MenuParser::parse(MENU_DEF, &builder);
builder.getRootMenu()->setOnMenuActivity([](const char* payload) { /* "id|value" */ });

// 3. Drive it
MenuNavigator nav(builder.getRootMenu(), &input, &display);
nav.setActive(true);
// in loop():
input.update();
if (nav.update()) { display.clear(); nav.render(); display.display(); }
```

## Consuming it

PlatformIO, as a local checkout during development:

```ini
lib_deps = symlink://../OledMenu
```

(or point `lib_deps` at the git URL once hosted)

Dependency: the OLED driver above is pulled in automatically via
`library.json`.

## Simulator (`sim/`)

Iterate on menu content and behaviour on the PC — no hardware, no flashing.
The simulator runs the real menu stack and the real OLEDDisplay drawing
core (fonts, layout, framebuffer), rendering the 128x64 screen as in-place
terminal text-art. Edit `sim/menu.txt` (same grammar as a firmware
`MENU_DEF`), then press `r` in the simulator to reload it.

```
pio run -d sim && sim/.pio/build/native/program.exe
```

Keys: `u`/`d` (or arrows) navigate, `j` hold SELECT, `k` release, `s`/Enter
short click, `r` reload the menu file, `q` quit. Long-press works for real:
press `j`, wait >750 ms, press `k`. Needs a terminal of at least 130x33
cells (in-place updates never scroll past the frame).

Headless (snapshots/CI): `program.exe --script="ds.x" --dump=frame.txt
menu.txt` — script keys: `u`/`d` pulses, `s` press-select, `x` release,
`.` ~100 ms, `q` quit. Add `--ascii` for a readable `#`/`.` dump (one char
per pixel) instead of half blocks — the best way to debug glyph-level issues.

`program.exe --tree menu.txt` prints the parsed menu tree as text: the
fastest way to see where the parser put each item. Indentation in a menu
file is spaces only: an item line indented with a tab is a parse error,
reported with its line number (`menu parse failed at line 23: tab in
indentation; use spaces`), because a tab counts as one character but is
displayed wider and would silently end the submenu it belongs to.
`python sim/tools/frame_ocr.py <ascii-dump> src/Display/fonts128x64.h`
reads an `--ascii` dump back as text. Script key `R` requests a reload.

Note: the sim compiles the library sources directly (`-I../src` via
`OledMenuSources.cpp`) because a PlatformIO project cannot lib_deps-symlink
the repository that contains it.

The library's host-side unit tests live under `sim/test/` and use the same
stubs and sources:

```
pio test -d sim -e test
```
