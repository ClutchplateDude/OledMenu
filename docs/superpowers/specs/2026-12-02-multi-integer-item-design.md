# Multi-integer menu item — design

**Status:** approved in conversation 2026-12-02 (user: "(A) for editing … all the rest is good"),
with one correction flagged in §4 (long-press = cancel).

## 1. Intent

The HandController's menus edit many grouped numbers — RA/DEC coordinates, a date, a
time, latitude/longitude — and today every component is its own menu row (`RA hours`,
`RA minutes`, `RA seconds`, `DEC negative`, …). The Target form is 8 rows, Setup's
date/time/location 14. One row per group, edited part by part with the dial, is what
the mount's own LCD menu does and what the user wants on the OLED.

A new OledMenu item type, **`MultiInteger`**, shows the whole group on one menu row
(`12h34m56s`, `-76°30'00"`, `11/30/26`) and edits it in place: short press enters edit
mode on the first part, the dial changes that part, a short press moves to the next
part, the press after the last part confirms.

## 2. Goals / non-goals

Goals:
- 1–4 integer parts on one row; each part has its own range, optional step (default 1)
  and a unit suffix string (may be empty), so one type covers time, date, coordinates.
- An optional **sign part** (first) for DEC/latitude/longitude, toggled by the dial.
- In-row editing with the active part in inverse video (option A); the user adds a
  degree glyph to the 5×7 font themselves — the item treats units as opaque text.
- Zero padding to the width of a part's maximum (`08h`, `05'`).
- Dial wraps within a part's range and never carries into the next part.
- A machine payload of the parts joined by `|`, with a sign part merged into the value
  it signs (`-76|30|00`), both for the activity callback and `setValueString`, so
  applications map parts onto their own state and can seed the row from the mount.
- Works in the terminal simulator and under host unit tests like the other items.

Non-goals (for now): dial acceleration; a "big font" exclusive editor (option B);
replacing the single-number editors (UTC offset, HA hours stay `IntegerRanged`);
changing the HandController's menu — that is a follow-on plan in the HandController
repo once the library is released.

## 3. Behaviour

### 3.1 Row (not editing)
Name on the left, the group's value right-aligned, drawn like every other row:
sign part as `+`/`-`, each numeric part zero-padded followed by its unit.
`DEC   +76°30'00"` fits a 128-px row in the 5×7 font (16 chars ≈ 96 px with the name).

### 3.2 Entering edit mode
The navigator's select on the row (short press) starts editing: the `>` marker is
prefixed to the name like the ranged editors, the **first** part becomes active and
is drawn in inverse video, and the entering press is ignored until released
(`_waitForSelectRelease`, as `RangedIntegerMenuItem` does).

### 3.3 While editing
- Dial up/down: add/subtract the active part's step; wrap at the part's limits
  (`max → min`, `min → max`); no carry. On the sign part: toggle `+`/`-`.
- Short click: activate the next part; on the last part, **confirm**: editing ends,
  the navigator redraws the row without the marker, and the activity fires once with
  the payload (§3.5).
- **Long press (≥ 750 ms): cancel** — restore every part to its value before editing
  and leave edit mode without firing. *(Correction: the brainstorm message said
  long-press accepts everything; the legacy `NumericMenuItem` does that, but the
  `RangedIntegerMenuItem` editors used throughout the HandController cancel, and
  without a cancel a mis-edit cannot be undone.)* A short click on the last part is
  the way to finish early if the later parts need no change.
- Row highlight (the cursor) stays on the row while editing; the name is shortened
  at its end if it would run into the value, as for other rows.

### 3.4 Seeding and reading
- `setValueString("-76|30|00")` sets every part; malformed strings are ignored;
  values are clamped into their part's range; a leading `+`/`-` on the first numeric
  token sets a sign part if the item has one.
- `getValueString()` returns the payload form (not the display form): that is what
  `invokeMenuActivity` sends and what the menu's value cache round-trips.

### 3.5 Payload
`id` + `|` + parts joined by `|`: one token per numeric part, plain decimal (no
padding, no units: `12|34|56`); the sign part contributes the sign of the token that
follows it (`-76|30|00`). Payload ≤ 31 chars (4 parts × ≤ 6 digits + separators).

## 4. Definition syntax

```
MultiInteger, <id>, "<name>", <part>, <part>[, <part>[, <part>]]
<part> ::= ±                                   (sign part; first only)
         | <min>, <max>, "<unit>"
         | <min>, <max>, <step>, "<unit>"
```
- 1–4 parts, at least one numeric part; a sign part must be the first part and must
  be followed by a numeric part; `min ≤ max`; `step ≥ 1`; unit ≤ 3 characters, UTF-8
  allowed (the degree glyph). After `<max>`, a quoted token is the unit (step 1); a
  number is the step and the following quoted token the unit.
- Examples:
  - `MultiInteger, 200, "RA", 0, 23, "h", 0, 59, "m", 0, 59, "s"`
  - `MultiInteger, 204, "DEC", ±, 0, 90, "°", 0, 59, "'", 0, 59, "\""`
  - `MultiInteger, 410, "Date", 1, 12, "/", 1, 31, "/", 0, 99, ""`
  - `MultiInteger, 450, "Lon", ±, 0, 180, 5, "°", 0, 59, "'"`

## 5. Library interfaces

- `Menu/MultiIntegerMenuItem.hpp/.cpp`: `class MultiIntegerMenuItem : public MenuItem`
  with `struct Part { bool isSign; long min, max, step; char unit[4]; bool negative; long value; }`,
  constructor `(id, name, const Part* parts, uint8_t count)`, `setValueString`,
  `getValueString`, `handleInput`, `render`.
- `IMenuBuilder::addMultiInteger(id, name, const MultiIntegerMenuItem::Part* parts, uint8_t count)`,
  implemented by `DefaultMenuBuilder` (fixed capacity of 4 parts per item).
- `MenuParser`: the `MultiInteger` line, errors through the existing `parseFailed`.
- Caps unchanged (`MAX_ITEMS` 96). `sim/menu.txt` gains one example row per shape;
  `docs/menu-format.md` and `docs/quickstart.md` document the type.

## 6. Tests (host, `pio test -d sim -e test`)

- Item: enter/advance/confirm payload; dial wraps both ways with step; sign toggle;
  long-press restores; entering press ignored; `setValueString` clamps and signs;
  `getValueString` payload form.
- Parser: the three examples above; rejections (sign not first, sign alone, five
  parts, missing unit, `min > max`, `step < 1`); builder receives the parts.
- A navigator-level test: the row renders and editing survives `update()` cycles
  with a fake `InputDevice`.

## 7. What is left to the builder

Render metrics (pixel width per part via `getStringWidth`, right-aligned layout via
`RowLayout.hpp`), buffer sizes, and the exact scanner code for the grammar.
