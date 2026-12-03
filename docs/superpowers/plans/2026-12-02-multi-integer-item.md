# MultiInteger menu item Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A new OledMenu item type, `MultiInteger`, that shows a group of 1–4 integers with units on one row and edits it part by part with the dial, confirmed by a short press after the last part and cancelled by a long press.

**Architecture:** `MultiIntegerMenuItem` follows `RangedIntegerMenuItem` (edit state, `_waitForSelectRelease`, long-press cancel) but holds an array of `Part` structs instead of one value; the row render right-aligns a display string built from the parts and overdraws the active part with `drawStringInverse`. `MenuParser` gains one more type block that scans `±`/`min, max[, step], "unit"` parts and calls a new `IMenuBuilder::addMultiInteger`. Tests run in the simulator's host environment (`pio test -d sim -e test`).

**Tech Stack:** C++11, Arduino core API only (`Arduino.h`, libc), Unity on the host, PlatformIO `native` env in `sim/`.

**Spec:** `docs/superpowers/specs/2026-12-02-multi-integer-item-design.md`

## Global Constraints

- Library core depends only on `Arduino.h` + libc; `char*`-based, no `String` (why it extracts into every board).
- Headers include path-qualified (`"Menu/..."`, `"Display/..."`); new sources are added to `sim/src/OledMenuSources.cpp`.
- Long-press threshold is `LONG_PRESS_THRESHOLD_MS` (750) from `Menu/InputDevice.hpp`; never a local copy.
- Sources are UTF-8; the sign token is the literal `±` (bytes `C2 B1`); units may be UTF-8 (degree glyph).
- Parts: 1–4, at least one numeric; a sign part only first and followed by a numeric part; `min ≤ max`; `step ≥ 1`; unit ≤ 3 bytes.
- Payload form everywhere the library speaks values: parts joined by `|`, plain decimal, a sign part merged into the token after it (`-76|30|00`, positive has no `+`).
- Dial wraps within a part, never carries; sign part toggles.

## Review Focus

1. A unit string containing `|` or `"`: the scanner must reject or the payload must stay unambiguous.
2. `setValueString` with fewer tokens than parts, more tokens than parts, or a trailing `|`: nothing may be written past the parts array; the valid prefix applies.
3. Long-press held from the *entering* press (`_waitForSelectRelease` still true): must neither confirm nor cancel.
4. A numeric part with a negative range and no sign part (e.g. `-12, 12, "h"`): payload `-5|h`; `setValueString` must not mistake it for a sign part.
5. A part whose max has 6 digits next to one with 1: display width, padding and the inverse highlight's x must still land on the right part.

---

### Task 1: Value model, seeding and payload

**Files:**
- Create: `src/Menu/MultiIntegerMenuItem.hpp`, `src/Menu/MultiIntegerMenuItem.cpp`
- Modify: `sim/src/OledMenuSources.cpp` (add `#include "Menu/MultiIntegerMenuItem.cpp"`)
- Test: `sim/test/test_multi_integer_item/main.cpp`

**Interfaces:**
- Produces:
  ```cpp
  class MultiIntegerMenuItem : public MenuItem {
  public:
      struct Part { bool isSign; long min; long max; long step; char unit[4]; bool negative; long value; };
      MultiIntegerMenuItem(uint16_t id, const char* name, const Part* parts, uint8_t count);
      void setValueString(const char* valueStr) override;          // payload form
      void getValueString(char* buffer, uint8_t bufferSize) override; // payload form
      uint8_t getPartCount() const;
      long getPartValue(uint8_t index) const;   // numeric parts only
      bool isNegative() const;                  // sign part state (false if none)
  };
  ```
  `handleInput` and `render` come in Tasks 2–3 (Task 1 stubs them: `handleInput` returns `CONSUMED`, `render` draws nothing).

- [ ] **Step 1: Write the failing test**

  ```cpp
  // MultiIntegerMenuItem (src/Menu/MultiIntegerMenuItem.hpp): one row, 1-4
  // integer parts with units. Values travel in payload form - parts joined
  // by '|', a sign part merged into the token after it.
  #include <string.h>
  #include <unity.h>
  #include "Menu/MultiIntegerMenuItem.hpp"

  static const MultiIntegerMenuItem::Part RA_PARTS[3] = {
      {false, 0, 23, 1, "h", false, 0},
      {false, 0, 59, 1, "m", false, 0},
      {false, 0, 59, 1, "s", false, 0}};
  static const MultiIntegerMenuItem::Part DEC_PARTS[4] = {
      {true, 0, 0, 1, "", false, 0},
      {false, 0, 90, 1, "\xC2\xB0", false, 0},
      {false, 0, 59, 1, "'", false, 0},
      {false, 0, 59, 1, "\"", false, 0}};

  void test_payload_is_parts_joined_by_pipe()
  {
      MultiIntegerMenuItem ra(200, "RA", RA_PARTS, 3);
      char buf[32];
      ra.getValueString(buf, sizeof(buf));
      TEST_ASSERT_EQUAL_STRING("0|0|0", buf);
      ra.setValueString("12|34|56");
      ra.getValueString(buf, sizeof(buf));
      TEST_ASSERT_EQUAL_STRING("12|34|56", buf);
      TEST_ASSERT_EQUAL(12, ra.getPartValue(0));
      TEST_ASSERT_EQUAL(56, ra.getPartValue(2));
  }

  void test_values_clamp_into_their_parts()
  {
      MultiIntegerMenuItem ra(200, "RA", RA_PARTS, 3);
      ra.setValueString("25|70|00");
      char buf[32];
      ra.getValueString(buf, sizeof(buf));
      TEST_ASSERT_EQUAL_STRING("23|59|0", buf);
      ra.setValueString("5");                 // fewer tokens: the prefix applies
      ra.getValueString(buf, sizeof(buf));
      TEST_ASSERT_EQUAL_STRING("5|59|0", buf);
      ra.setValueString("1|2|3|4");           // extra tokens ignored
      ra.getValueString(buf, sizeof(buf));
      TEST_ASSERT_EQUAL_STRING("1|2|3", buf);
      ra.setValueString("abc||7");            // junk: ignored, state kept
      ra.getValueString(buf, sizeof(buf));
      TEST_ASSERT_EQUAL_STRING("1|2|3", buf);
  }

  void test_sign_part_merges_into_the_following_token()
  {
      MultiIntegerMenuItem dec(204, "DEC", DEC_PARTS, 4);
      char buf[32];
      dec.setValueString("-76|30|00");
      TEST_ASSERT_TRUE(dec.isNegative());
      TEST_ASSERT_EQUAL(76, dec.getPartValue(0));
      dec.getValueString(buf, sizeof(buf));
      TEST_ASSERT_EQUAL_STRING("-76|30|00", buf);
      dec.setValueString("+5|0|0");
      TEST_ASSERT_FALSE(dec.isNegative());
      dec.getValueString(buf, sizeof(buf));
      TEST_ASSERT_EQUAL_STRING("5|0|0", buf);
  }

  void test_negative_range_without_sign_part_is_just_a_number()
  {
      const MultiIntegerMenuItem::Part parts[1] = {{false, -12, 12, 1, "h", false, 0}};
      MultiIntegerMenuItem utc(430, "UTC", parts, 1);
      char buf[32];
      TEST_ASSERT_FALSE(utc.isNegative());
      utc.setValueString("-5");
      utc.getValueString(buf, sizeof(buf));
      TEST_ASSERT_EQUAL_STRING("-5", buf);
      utc.setValueString("-13");
      utc.getValueString(buf, sizeof(buf));
      TEST_ASSERT_EQUAL_STRING("-12", buf);
  }

  int main()
  {
      UNITY_BEGIN();
      RUN_TEST(test_payload_is_parts_joined_by_pipe);
      RUN_TEST(test_values_clamp_into_their_parts);
      RUN_TEST(test_sign_part_merges_into_the_following_token);
      RUN_TEST(test_negative_range_without_sign_part_is_just_a_number);
      return UNITY_END();
  }
  ```

- [ ] **Step 2: Run it to verify it fails**

  Run: `pio test -d sim -e test -f test_multi_integer_item`
  Expected: FAIL to compile — `Menu/MultiIntegerMenuItem.hpp: No such file`.

- [ ] **Step 3: Implement the class**

  `MultiIntegerMenuItem` holds `Part _parts[4]; uint8_t _partCount;` copied from the constructor arguments (constructor swaps a part's `min`/`max` if reversed, forces `step ≥ 1`, truncates `unit` to 3 bytes at a UTF-8 boundary, and initialises every numeric part to `clamp(0)` and the sign part to `negative = false`). `setValueString` splits on `|` with `strtol`: the first numeric token's leading sign sets the sign part when the item has one; each token is clamped into its part; parsing stops at the first malformed token. `getValueString` writes `snprintf("%ld")` per numeric part with `|` separators, prefixing `-` when the sign part is negative. `getPartValue(index)` indexes numeric parts only (sign part excluded); returns 0 for a bad index. `handleInput` returns `CONSUMED`; `render` returns at once (Tasks 2–3 fill them).

- [ ] **Step 4: Run it to verify it passes**

  Run: `pio test -d sim -e test -f test_multi_integer_item`
  Expected: 4 tests PASSED.

- [ ] **Step 5: Commit** — `git add src/Menu/MultiIntegerMenuItem.* sim/src/OledMenuSources.cpp sim/test/test_multi_integer_item && git commit -m "Add MultiIntegerMenuItem: parts, payload seeding and reading"`

---

### Task 2: Editing with the dial and the button

**Files:**
- Modify: `src/Menu/MultiIntegerMenuItem.hpp/.cpp`
- Test: `sim/test/test_multi_integer_item/main.cpp`

**Interfaces:**
- Consumes: Task 1's class.
- Produces: `InputResult handleInput(InputDevice* input) override` — not editing: a select press enters edit mode on part 0 and is consumed (the entering press is ignored until released); editing: `isUpPressed`/`isDownPressed` step the active part by `step` with wrap (sign part: toggle), return `CONSUMED`; a short click after the entering press moves to the next part, or on the last part confirms → `CONFIRMED` and `_menu->invokeMenuActivity(getId(), payload)`; `getSelectPressDuration() >= LONG_PRESS_THRESHOLD_MS` → every part restored from `_partsBeforeEdit`, `CANCELLED`.

- [ ] **Step 1: Write the failing tests**

  Add to the test file:
  ```cpp
  #include "Menu/Menu.hpp"
  #include <unity.h>

  // Scriptable encoder: pulses for detents, a level and a duration for the button.
  class FakeInput : public InputDevice {
  public:
      int up = 0, down = 0; bool pressed = false; uint32_t held = 0;
      void update() override {} void realTimeUpdate() override {}
      bool isUpPressed() override { if (up > 0) { up--; return true; } return false; }
      bool isDownPressed() override { if (down > 0) { down--; return true; } return false; }
      bool isSelectPressed() override { return pressed; }
      uint32_t getSelectPressDuration() override { return pressed ? held : 0; }
      void click() { pressed = true; held = 50; }     // call handleInput, then release()
      void release() { pressed = false; held = 0; }
  };

  static String g_payload;
  static void capture(const char* payload) { g_payload = payload; }

  // Enter on press (consumed), dial wraps with the part's step, a click moves on,
  // the click after the last part confirms with the payload.
  void test_edit_cycle_confirms_with_the_payload()
  {
      MultiIntegerMenuItem ra(200, "RA", RA_PARTS, 3);
      Menu menu(1, "Root");
      menu.addItem(&ra);
      menu.setOnMenuActivity(capture);
      FakeInput in;

      in.click();
      TEST_ASSERT_EQUAL_INT(CONSUMED, ra.handleInput(&in));   // enters edit mode
      in.release();
      ra.handleInput(&in);                                     // the entering press is done

      in.up = 1;  TEST_ASSERT_EQUAL_INT(CONSUMED, ra.handleInput(&in));   // 0h -> 1h
      in.click(); TEST_ASSERT_EQUAL_INT(CONSUMED, ra.handleInput(&in));   // -> minutes
      in.release(); ra.handleInput(&in);
      in.down = 2; ra.handleInput(&in); ra.handleInput(&in);              // 0m -> 58m (wraps)
      in.click(); TEST_ASSERT_EQUAL_INT(CONSUMED, ra.handleInput(&in));   // -> seconds
      in.release(); ra.handleInput(&in);
      in.up = 9; while (in.up > 0) ra.handleInput(&in);                    // 0s -> 9s
      in.click();
      TEST_ASSERT_EQUAL_INT(CONFIRMED, ra.handleInput(&in));  // last part: confirm
      in.release(); ra.handleInput(&in);
      TEST_ASSERT_EQUAL_STRING("200|1|58|9", g_payload.c_str());
      TEST_ASSERT_EQUAL_INT(CONSUMED, ra.handleInput(&in));   // back on the row, not editing
  }

  void test_sign_part_toggles_and_step_applies()
  {
      static const MultiIntegerMenuItem::Part LON[3] = {
          {true, 0, 0, 1, "", false, 0}, {false, 0, 180, 5, "\xC2\xB0", false, 0}, {false, 0, 59, 1, "'", false, 0}};
      MultiIntegerMenuItem lon(450, "Lon", LON, 3);
      FakeInput in;
      in.click(); lon.handleInput(&in); in.release(); lon.handleInput(&in);
      in.down = 1; lon.handleInput(&in);
      TEST_ASSERT_TRUE(lon.isNegative());                      // dial toggles the sign
      in.click(); lon.handleInput(&in); in.release(); lon.handleInput(&in);
      in.up = 3; while (in.up > 0) lon.handleInput(&in);
      TEST_ASSERT_EQUAL(15, lon.getPartValue(0));              // three steps of 5
      in.up = 40; while (in.up > 0) lon.handleInput(&in);
      TEST_ASSERT_EQUAL(0, lon.getPartValue(0));               // 180 wraps to 0
  }

  void test_long_press_cancels_and_restores()
  {
      MultiIntegerMenuItem ra(200, "RA", RA_PARTS, 3);
      Menu menu(1, "Root");
      menu.addItem(&ra);
      menu.setOnMenuActivity(capture);
      g_payload = "";
      ra.setValueString("5|6|7");
      FakeInput in;
      in.click(); ra.handleInput(&in); in.release(); ra.handleInput(&in);
      in.up = 1; ra.handleInput(&in);
      in.click(); in.held = 800;                                // held past the threshold
      TEST_ASSERT_EQUAL_INT(CANCELLED, ra.handleInput(&in));
      in.release(); ra.handleInput(&in);
      char buf[32]; ra.getValueString(buf, sizeof(buf));
      TEST_ASSERT_EQUAL_STRING("5|6|7", buf);
      TEST_ASSERT_EQUAL_STRING("", g_payload.c_str());
  }

  void test_entering_press_held_long_does_nothing()
  {
      MultiIntegerMenuItem ra(200, "RA", RA_PARTS, 3);
      Menu menu(1, "Root"); menu.addItem(&ra); menu.setOnMenuActivity(capture); g_payload = "";
      FakeInput in;
      in.click(); ra.handleInput(&in);
      in.held = 900; TEST_ASSERT_EQUAL_INT(CONSUMED, ra.handleInput(&in));  // still the entering press
      in.release(); ra.handleInput(&in);
      in.click(); TEST_ASSERT_EQUAL_INT(CONSUMED, ra.handleInput(&in));     // first real click: move on
      in.release(); ra.handleInput(&in);
      TEST_ASSERT_EQUAL_STRING("", g_payload.c_str());
  }
  ```
  Register the four tests in `main()`.

- [ ] **Step 2: Run it to verify it fails**

  Run: `pio test -d sim -e test -f test_multi_integer_item`
  Expected: the four new tests FAIL (`handleInput` returns `CONSUMED` always; `CONFIRMED` expected; payload empty).

- [ ] **Step 3: Implement `handleInput`**

  Members: `bool _isEditing; uint8_t _activePart; bool _waitForSelectRelease; bool _pendingShortPress; Part _partsBeforeEdit[4];`. Mirror `RangedIntegerMenuItem::handleInput` (`src/Menu/RangedIntegerMenuItem.cpp:82-129`) for the press/release bookkeeping; stepping: `value += step` → if `> max` then `min` (and the reverse); sign part: `negative = !negative`. Confirm: copy parts, `_isEditing = false`, `getValueString` into a 32-char buffer, `invokeMenuActivity`. Cancel: `memcpy` the snapshot back, `_isEditing = false`.

- [ ] **Step 4: Run the suite** — `pio test -d sim -e test -f test_multi_integer_item` → 8 PASSED.

- [ ] **Step 5: Commit** — `git commit -m "MultiIntegerMenuItem: edit part by part, confirm on the last, cancel on long-press"`

---

### Task 3: Row rendering with the active part highlighted

**Files:**
- Modify: `src/Menu/MultiIntegerMenuItem.hpp/.cpp`
- Test: `sim/test/test_multi_integer_item/main.cpp`

**Interfaces:**
- Produces: `void getDisplayString(char* buffer, size_t bufferSize)` (public, also used by tests): sign part as `+`/`-`, each numeric part zero-padded to the digit count of its `max` (`%0*ld` with width = digits of max, or 1 when `max == 0`) followed by its unit; `void render(InfoDisplayRender*, uint8_t x, uint8_t y, bool inverse, int width) override`.

- [ ] **Step 1: Write the failing test**

  ```cpp
  void test_display_string_pads_and_adds_units()
  {
      MultiIntegerMenuItem ra(200, "RA", RA_PARTS, 3);
      ra.setValueString("9|5|7");
      char buf[32];
      ra.getDisplayString(buf, sizeof(buf));
      TEST_ASSERT_EQUAL_STRING("09h05m07s", buf);

      MultiIntegerMenuItem dec(204, "DEC", DEC_PARTS, 4);
      dec.setValueString("-76|3|0");
      dec.getDisplayString(buf, sizeof(buf));
      TEST_ASSERT_EQUAL_STRING("-76\xC2\xB0" "03'00\"", buf);
      dec.setValueString("76|3|0");
      dec.getDisplayString(buf, sizeof(buf));
      TEST_ASSERT_EQUAL_STRING("+76\xC2\xB0" "03'00\"", buf);
  }
  ```
  and a render smoke test using the simulator's display device (`sim/src/SimDisplay.hpp`, see `sim/src/main.cpp` for how it is constructed): construct `InfoDisplayRender` over a `SimDisplay`, call `ra.render(&render, 1, 10, false, 126)` in both states and assert the call returns without touching memory beyond the buffer (Valgrind is not available; the simulator run in Step 4 is the visual check).

- [ ] **Step 2: Run it to verify it fails** — `pio test -d sim -e test -f test_multi_integer_item` → `getDisplayString` missing.

- [ ] **Step 3: Implement the display string and `render`**

  `render` follows `RangedIntegerMenuItem::render` (`src/Menu/RangedIntegerMenuItem.cpp:50-80`): the `>` marker on the name while editing, name shortened before the value, value right-aligned via `rightAlignedStart`. While editing, overdraw the active part: compute its x from the display start plus `getStringWidth()` of the preceding characters, and call `display->drawStringInverse(partX, y, partText, display->getStringWidth(partText) + 1)`; the sign part's text is its `+`/`-` character. On an inverse (highlighted) row, draw the row inverse first as the ranged item does, then the active part in normal video (a dark box on the highlighted row) — use `getDisplayDevice()->setColor(INVERSE)` + `fillRect` + `drawString` as `drawStringInverse` does, with the colours swapped.

- [ ] **Step 4: Run the simulator** — `pio run -d sim` then `.pio/build/native/program.exe --script=s` on a `sim/menu.txt` that contains the Task 5 rows; visually confirm the active part highlights and advances.

- [ ] **Step 5: Commit** — `git commit -m "MultiIntegerMenuItem: render the group on its row with the active part highlighted"`

---

### Task 4: Parser and builder

**Files:**
- Modify: `src/Menu/MenuParser.hpp` (interface), `src/Menu/MenuParser.cpp` (builder + parser block), `sim/src/OledMenuSources.cpp` (nothing new — the item is already in)
- Test: `sim/test/test_menu_parser/main.cpp`

**Interfaces:**
- Consumes: `MultiIntegerMenuItem::Part`.
- Produces: `virtual void addMultiInteger(uint16_t id, const char* name, const MultiIntegerMenuItem::Part* parts, uint8_t count) = 0;` on `IMenuBuilder`; `DefaultMenuBuilder` implements it (copies the parts into the item). Grammar per spec §4.

- [ ] **Step 1: Write the failing tests**

  In `test_menu_parser`, extend the recording builder used there (or add one) with `addMultiInteger` capturing `(id, name, parts, count)`:
  ```cpp
  void test_multi_integer_three_parts()
  {
      const char* def = "Menu, 1, \"Main\"\n  MultiInteger, 200, \"RA\", 0, 23, \"h\", 0, 59, \"m\", 0, 59, \"s\"\n";
      RecordingBuilder b; MenuParser::Error e;
      TEST_ASSERT_TRUE(MenuParser::parse(def, &b, &e));
      TEST_ASSERT_EQUAL_INT(1, b.multiCount);
      TEST_ASSERT_EQUAL_UINT16(200, b.multiId);
      TEST_ASSERT_EQUAL_UINT8(3, b.multiParts);
      TEST_ASSERT_EQUAL_INT(23, b.multi[0].max); TEST_ASSERT_EQUAL_STRING("h", b.multi[0].unit);
      TEST_ASSERT_EQUAL_STRING("s", b.multi[2].unit);
  }
  void test_multi_integer_sign_and_step()
  {
      const char* def = "Menu, 1, \"Main\"\n  MultiInteger, 450, \"Lon\", \xC2\xB1, 0, 180, 5, \"\xC2\xB0\", 0, 59, \"'\"\n";
      ... TEST_ASSERT_TRUE(b.multi[0].isSign); TEST_ASSERT_EQUAL_INT(5, b.multi[1].step);
  }
  void test_multi_integer_rejections()
  {
      // each: parse false, error line 2
      "MultiInteger, 1, \"X\", 0, 5, \"h\", \xC2\xB1"            // sign not first
      "MultiInteger, 1, \"X\", \xC2\xB1"                        // sign alone
      "MultiInteger, 1, \"X\", 0,1,\"a\", 0,1,\"b\", 0,1,\"c\", 0,1,\"d\", 0,1,\"e\""  // five parts
      "MultiInteger, 1, \"X\", 0, 5"                            // missing unit
      "MultiInteger, 1, \"X\", 5, 0, \"h\""                      // min > max
      "MultiInteger, 1, \"X\", 0, 5, 0, \"h\""                   // step < 1
      "MultiInteger, 1, \"X\", 0, 5, \"h|i\""                    // '|' in a unit
  }
  ```
- [ ] **Step 2: Run** — `pio test -d sim -e test -f test_menu_parser` → compile errors (`addMultiInteger` not in `IMenuBuilder`).
- [ ] **Step 3: Implement** — the pure virtual on `IMenuBuilder` (every recording builder in the tests gets an override), `DefaultMenuBuilder::addMultiInteger` mirroring `addIntegerRanged`, and the parser block after `IntegerRanged` (`MenuParser.cpp:189`): scan id, quoted name, then parts: `±` or `strtol` min, `strtol` max, then a quote (unit) or a number (step) then a quote; reject per the Global Constraints; `parseFailed(error, lineNo, "syntax error")`.
- [ ] **Step 4: Run the whole suite** — `pio test -d sim -e test` → all PASSED.
- [ ] **Step 5: Commit** — `git commit -m "MenuParser: MultiInteger lines build MultiIntegerMenuItem"`

---

### Task 5: Documentation, simulator example, release

**Files:**
- Modify: `docs/menu-format.md` (type table row, grammar, an example), `docs/quickstart.md` (one example row), `README.md` (item list if it enumerates types), `sim/menu.txt` (one example row of each shape), `library.json` (version `0.4.0`)

- [ ] **Step 1: Update the docs and `sim/menu.txt`**
- [ ] **Step 2: Build and run the simulator** — `pio run -d sim && .pio/build/native/program.exe --script=usss` (open the menu, select the row, click through the parts) — confirm the row renders and the highlight advances.
- [ ] **Step 3: Run the suite** — `pio test -d sim -e test` → green.
- [ ] **Step 4: Commit and tag** — `git commit -m "Document MultiInteger; release 0.4.0"`, `git tag v0.4.0`, `git push origin main v0.4.0`.

---

### Follow-on (separate plan, HandController repo)

Pin OledMenu 0.4.0; replace the grouped rows in `src/MenuDefinition.hpp` (Target: `RA` 200, `DEC` 204; Setup: `Date` 410, `Time` 420, `Lat` 440, `Lon` 450), map payloads in `MenuCommands.hpp` (`applyTargetPayload`, `applySetupPayload`), seed via `setValueString` from the mount/stream state, store the HA form's two parts as one row; mirror `sim/menu.txt`.
