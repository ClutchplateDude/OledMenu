// MultiIntegerMenuItem (src/Menu/MultiIntegerMenuItem.hpp): one row, 1-4
// integer parts with units. Values travel in payload form - parts joined
// by '|', a sign part merged into the token after it.
#include <string.h>
#include <unity.h>
#include "Menu/Menu.hpp"
#include "Menu/MenuNavigator.hpp"
#include "Menu/MultiIntegerMenuItem.hpp"
#include "SimDisplay.hpp"

void setUp() {}
void tearDown() {}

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
    ra.setValueString("7|");                // trailing '|': valid prefix applies
    ra.getValueString(buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("7|59|0", buf);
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
    TEST_ASSERT_EQUAL_STRING("-76|30|0", buf);
    dec.setValueString("-0|15|0");          // negative zero keeps its sign
    TEST_ASSERT_TRUE(dec.isNegative());
    TEST_ASSERT_EQUAL(0, dec.getPartValue(0));
    dec.getValueString(buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("-0|15|0", buf);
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

// Scriptable encoder: pulses for detents, a level and a duration for the button.
class FakeInput : public InputDevice {
public:
    int up = 0;
    int down = 0;
    bool pressed = false;
    uint32_t held = 0;

    void update() override {}
    void realTimeUpdate() override {}
    bool isUpPressed() override {
        if (up > 0) {
            up--;
            return true;
        }
        return false;
    }
    bool isDownPressed() override {
        if (down > 0) {
            down--;
            return true;
        }
        return false;
    }
    bool isSelectPressed() override { return pressed; }
    uint32_t getSelectPressDuration() override { return pressed ? held : 0; }
    void press(uint32_t durationMs = 50) { pressed = true; held = durationMs; }
    void release() { pressed = false; held = 0; }
};

static char g_payload[64];
static void capture(const char* payload) {
    strncpy(g_payload, payload, sizeof(g_payload) - 1);
    g_payload[sizeof(g_payload) - 1] = '\0';
}

// Enter on press (consumed), dial wraps with the part's step, a click moves on,
// the click after the last part confirms with the payload.
void test_edit_cycle_confirms_with_the_payload()
{
    MultiIntegerMenuItem ra(200, "RA", RA_PARTS, 3);
    MenuItem* items[] = { &ra };
    Menu menu(items, 1, nullptr, "Root");
    menu.setOnMenuActivity(capture);
    g_payload[0] = '\0';
    FakeInput in;

    in.press();
    TEST_ASSERT_EQUAL_INT(CONSUMED, ra.handleInput(&in));   // enters edit mode
    in.release();
    TEST_ASSERT_EQUAL_INT(CONSUMED, ra.handleInput(&in));   // entering press released

    in.up = 1;
    TEST_ASSERT_EQUAL_INT(CONSUMED, ra.handleInput(&in));   // 0h -> 1h
    in.press();
    TEST_ASSERT_EQUAL_INT(CONSUMED, ra.handleInput(&in));   // button down
    in.release();
    TEST_ASSERT_EQUAL_INT(CONSUMED, ra.handleInput(&in));   // short click -> minutes

    in.down = 2;
    ra.handleInput(&in);
    ra.handleInput(&in);                                    // 0m -> 59m -> 58m (wraps)
    in.press();
    TEST_ASSERT_EQUAL_INT(CONSUMED, ra.handleInput(&in));
    in.release();
    TEST_ASSERT_EQUAL_INT(CONSUMED, ra.handleInput(&in));   // short click -> seconds

    in.up = 9;
    for (int i = 0; i < 9; i++) ra.handleInput(&in);        // 0s -> 9s
    in.press();
    TEST_ASSERT_EQUAL_INT(CONSUMED, ra.handleInput(&in));   // down on last part (still cancellable)
    in.release();
    TEST_ASSERT_EQUAL_INT(CONFIRMED, ra.handleInput(&in));  // release on last part: confirm
    TEST_ASSERT_EQUAL_STRING("200|1|58|9", g_payload);
    TEST_ASSERT_EQUAL_INT(CONSUMED, ra.handleInput(&in));   // back on the row, not editing
}

void test_sign_part_toggles_and_step_applies()
{
    static const MultiIntegerMenuItem::Part LON[3] = {
        {true, 0, 0, 1, "", false, 0},
        {false, 0, 180, 5, "\xC2\xB0", false, 0},
        {false, 0, 59, 1, "'", false, 0}};
    MultiIntegerMenuItem lon(450, "Lon", LON, 3);
    FakeInput in;
    in.press(); lon.handleInput(&in); in.release(); lon.handleInput(&in);
    in.down = 1; lon.handleInput(&in);
    TEST_ASSERT_TRUE(lon.isNegative());                     // dial toggles the sign
    in.up = 1; lon.handleInput(&in);
    TEST_ASSERT_FALSE(lon.isNegative());                    // dial toggles back
    in.down = 1; lon.handleInput(&in);
    TEST_ASSERT_TRUE(lon.isNegative());

    in.press(); lon.handleInput(&in); in.release(); lon.handleInput(&in);  // -> degrees
    in.up = 3;
    for (int i = 0; i < 3; i++) lon.handleInput(&in);
    TEST_ASSERT_EQUAL(15, lon.getPartValue(0));             // three steps of 5
    in.up = 33;
    for (int i = 0; i < 33; i++) lon.handleInput(&in);
    TEST_ASSERT_EQUAL(180, lon.getPartValue(0));            // 15 + 33*5 = 180
    in.up = 1; lon.handleInput(&in);
    TEST_ASSERT_EQUAL(0, lon.getPartValue(0));              // 180 wraps to 0
    in.down = 1; lon.handleInput(&in);
    TEST_ASSERT_EQUAL(180, lon.getPartValue(0));            // 0 wraps down to 180
}

void test_long_press_cancels_and_restores()
{
    MultiIntegerMenuItem ra(200, "RA", RA_PARTS, 3);
    MenuItem* items[] = { &ra };
    Menu menu(items, 1, nullptr, "Root");
    menu.setOnMenuActivity(capture);
    g_payload[0] = '\0';
    ra.setValueString("5|6|7");
    FakeInput in;
    in.press(); ra.handleInput(&in); in.release(); ra.handleInput(&in);
    in.up = 1; ra.handleInput(&in);                         // 5 -> 6
    in.press(); ra.handleInput(&in); in.release(); ra.handleInput(&in);    // -> minutes
    in.up = 2; ra.handleInput(&in); ra.handleInput(&in);    // 6 -> 8
    in.press(800);                                          // held past LONG_PRESS_THRESHOLD_MS
    TEST_ASSERT_EQUAL_INT(CANCELLED, ra.handleInput(&in));
    in.release(); ra.handleInput(&in);
    char buf[32];
    ra.getValueString(buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("5|6|7", buf);
    TEST_ASSERT_EQUAL_STRING("", g_payload);
}

void test_entering_press_held_long_does_nothing()
{
    MultiIntegerMenuItem ra(200, "RA", RA_PARTS, 3);
    MenuItem* items[] = { &ra };
    Menu menu(items, 1, nullptr, "Root");
    menu.setOnMenuActivity(capture);
    g_payload[0] = '\0';
    FakeInput in;
    in.press(); ra.handleInput(&in);
    in.press(900);
    TEST_ASSERT_EQUAL_INT(CONSUMED, ra.handleInput(&in));   // still the entering press
    in.release(); ra.handleInput(&in);
    in.press(); TEST_ASSERT_EQUAL_INT(CONSUMED, ra.handleInput(&in));
    in.release(); TEST_ASSERT_EQUAL_INT(CONSUMED, ra.handleInput(&in));    // first real click: move on to part 1
    in.up = 1; ra.handleInput(&in);
    TEST_ASSERT_EQUAL(0, ra.getPartValue(0));
    TEST_ASSERT_EQUAL(1, ra.getPartValue(1));
    TEST_ASSERT_EQUAL_STRING("", g_payload);
}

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

    // Review Focus #5: 6-digit part next to a 1-digit part.
    static const MultiIntegerMenuItem::Part WIDE[2] = {
        {false, 0, 999999, 1, " ", false, 0},
        {false, 0, 9, 1, "x", false, 0}};
    MultiIntegerMenuItem wide(300, "Wide", WIDE, 2);
    wide.setValueString("42|7");
    wide.getDisplayString(buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("000042 7x", buf);
}

static uint8_t g_lastFrame[128 * 64 / 8];
static void captureFrame(const uint8_t* buffer, uint16_t width, uint16_t height)
{
    (void) width;
    (void) height;
    memcpy(g_lastFrame, buffer, sizeof(g_lastFrame));
}

static bool framePixel(int x, int y)
{
    if (x < 0 || x >= 128 || y < 0 || y >= 64) return false;
    return (g_lastFrame[x + (y / 8) * 128] & (1 << (y & 7))) != 0;
}

void test_render_draws_row_degree_glyph_and_active_part_highlight()
{
    SimOLED oled(captureFrame);
    SimDisplay display(&oled);
    display.init();

    // Both UTF-8 degree and raw code 128 measure to the glyph's 5 px advance.
    TEST_ASSERT_EQUAL_UINT16(5, display.getStringWidth("\xC2\xB0"));
    TEST_ASSERT_EQUAL_UINT16(5, display.getStringWidth("\x80"));

    MultiIntegerMenuItem dec(204, "DEC", DEC_PARTS, 4);
    dec.setValueString("-76|3|0");

    // Non-editing render (normal and inverse row)
    display.clear();
    dec.render(&display, 1, 10, false, 126);
    display.display();
    bool anyLit = false;
    for (int x = 1; x < 127; x++) {
        for (int y = 10; y < 19; y++) {
            if (framePixel(x, y)) anyLit = true;
        }
    }
    TEST_ASSERT_TRUE(anyLit);

    // Verify the degree glyph itself draws lit pixels on a standalone drawString.
    display.clear();
    display.drawString(0, 0, "\xC2\xB0");
    display.display();
    bool degLit = false;
    for (int x = 0; x < 5; x++) {
        for (int y = 0; y < 7; y++) {
            if (framePixel(x, y)) degLit = true;
        }
    }
    TEST_ASSERT_TRUE(degLit);

    // Navigator-level edit cycle: enter, advance through parts, confirm.
    MultiIntegerMenuItem ra(200, "RA", RA_PARTS, 3);
    MenuItem* items[] = { &ra };
    Menu menu(items, 1, nullptr, "Target");
    menu.setOnMenuActivity(capture);
    g_payload[0] = '\0';

    FakeInput in;
    MenuNavigator nav(&menu, &in, &display);
    nav.setActive(true);

    // Enter edit mode on part 0 (hours)
    in.press(); nav.update();
    in.release(); nav.update();
    TEST_ASSERT_TRUE(nav.isEditing());

    display.clear();
    nav.render();
    display.display();
    uint8_t framePart0[sizeof(g_lastFrame)];
    memcpy(framePart0, g_lastFrame, sizeof(framePart0));

    // Advance to part 1 (minutes): active highlight box must move.
    in.press(); nav.update();
    in.release(); nav.update();
    display.clear();
    nav.render();
    display.display();
    TEST_ASSERT_TRUE(memcmp(framePart0, g_lastFrame, sizeof(framePart0)) != 0);

    // Advance to part 2 and confirm.
    in.up = 3; nav.update(); nav.update(); nav.update();
    in.press(); nav.update(); in.release(); nav.update();  // -> seconds
    in.press(); nav.update(); in.release(); nav.update();  // confirm
    TEST_ASSERT_FALSE(nav.isEditing());
    TEST_ASSERT_EQUAL_STRING("200|0|3|0", g_payload);
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_payload_is_parts_joined_by_pipe);
    RUN_TEST(test_values_clamp_into_their_parts);
    RUN_TEST(test_sign_part_merges_into_the_following_token);
    RUN_TEST(test_negative_range_without_sign_part_is_just_a_number);
    RUN_TEST(test_edit_cycle_confirms_with_the_payload);
    RUN_TEST(test_sign_part_toggles_and_step_applies);
    RUN_TEST(test_long_press_cancels_and_restores);
    RUN_TEST(test_entering_press_held_long_does_nothing);
    RUN_TEST(test_display_string_pads_and_adds_units);
    RUN_TEST(test_render_draws_row_degree_glyph_and_active_part_highlight);
    return UNITY_END();
}
