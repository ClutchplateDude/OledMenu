# OledMenu

An Arduino menu system for 128x64 SSD1306 OLED displays, built on the
[esp8266-oled-ssd1306](https://github.com/ClutchplateDude/esp8266-oled-ssd1306)
driver. Extracted from the ESP32-ExperimentalBoard firmware (menu system
originally specified in `specs/002-menu-system/` — see `docs/`) so the
ExperimentalBoard and the OpenAstroTech Hand Controller share one
implementation.

## What's inside

- **`src/Menu/`** — the menu core:
  - `MenuItem` (abstract) with seven item types: `ActionMenuItem`,
    `BooleanMenuItem`, `NumericMenuItem` (int16/float, digit-by-digit edit),
    `StringMenuItem`, `ListMenuItem`, `SubmenuItem`, `LabelMenuItem`.
  - `Menu` — one level of the hierarchy; a single root callback receives
    `"id|value"` payloads for all activity.
  - `MenuNavigator` — scrolling, wraparound navigation, edit-mode routing,
    long-press (750 ms) confirm, virtual "Back" row, `setActive()` gating.
  - `MenuParser` + `DefaultMenuBuilder` — build the whole tree from a
    declarative text definition (grammar in `docs/menu-format.md`).
  - `InputDevice` (abstract) with `RotaryEncoderInput` and `MockInputDevice`
    (drive the menu from the serial monitor — used by the example and tests).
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
