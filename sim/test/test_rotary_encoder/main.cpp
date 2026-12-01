// RotaryEncoder (src/Menu/RotaryEncoderInput.hpp): the pin-reading input
// device every board shares.
//
// Decoding: CLK and DT form a 2-bit Gray code; one detent is one full
// cycle through the four states. Mechanical contacts bounce for several
// ms and the main loop stalls for tens of ms on a display refresh, so the
// decoder must count one step per COMPLETED cycle and nothing else -
// bounce cancels, a wiggle between detents stays silent, and a bounce on
// DT at the instant CLK moves cannot flip the direction. Forward (UP) is
// the direction in which CLK falls while DT is low.
//
// Serial must stay untouched: on the HandController Serial is the
// client-facing LX200 stream, so one debug line per detent or click lands
// inside a PC client's replies.
#include <unity.h>

#include "Arduino.h"
#include "Menu/RotaryEncoderInput.hpp"

static const uint8_t CLK = 19;
static const uint8_t DT  = 20;
static const uint8_t SW  = 21;

static RotaryEncoder* encoder;

void setUp()
{
    fake_resetPins();
    encoder = new RotaryEncoder(CLK, DT, SW);
}

void tearDown()
{
    delete encoder;
}

// One quarter-cycle transition, polled twice with more than any debounce
// window in between so that a time-based decoder would also see it.
static void edge(int clk, int dt)
{
    digitalWrite(CLK, clk ? HIGH : LOW);
    digitalWrite(DT, dt ? HIGH : LOW);
    encoder->realTimeUpdate();
    delay(3);
    encoder->realTimeUpdate();
}

// The shaft at a detent: both outputs high (pull-ups, contacts open).
static void rest()
{
    digitalWrite(CLK, HIGH);
    digitalWrite(DT, HIGH);
    encoder->realTimeUpdate();
}

// One detent "up" (DT falls first, then CLK) and one "down" (CLK first).
static void detentUp()
{
    edge(1, 0);
    edge(0, 0);
    edge(0, 1);
    edge(1, 1);
}

static void detentDown()
{
    edge(0, 1);
    edge(0, 0);
    edge(1, 0);
    edge(1, 1);
}

static void armSerialMarker()
{
    Serial.println("");  // anything printed after this is the library's doing
}

void test_one_detent_is_one_step()
{
    rest();
    detentUp();
    TEST_ASSERT_TRUE(encoder->isUpPressed());
    TEST_ASSERT_FALSE(encoder->isUpPressed());
    TEST_ASSERT_FALSE(encoder->isDownPressed());

    detentDown();
    TEST_ASSERT_TRUE(encoder->isDownPressed());
    TEST_ASSERT_FALSE(encoder->isDownPressed());
    TEST_ASSERT_FALSE(encoder->isUpPressed());
}

// CLK falls, its contact bounces high for longer than any debounce, falls
// again: still exactly one step.
void test_bounce_on_clk_does_not_double_step()
{
    rest();
    edge(1, 0);
    edge(0, 0);
    edge(1, 0);  // bounce
    edge(0, 0);
    edge(0, 1);
    edge(1, 1);

    TEST_ASSERT_TRUE(encoder->isUpPressed());
    TEST_ASSERT_FALSE(encoder->isUpPressed());
    TEST_ASSERT_FALSE(encoder->isDownPressed());
}

// A "down" detent (CLK falls first, DT high) whose DT contact bounces low
// while CLK settles: a decoder that samples DT at CLK's fall reads the
// wrong direction.
void test_bounce_on_dt_at_the_clk_edge_keeps_the_direction()
{
    rest();
    digitalWrite(CLK, LOW);
    digitalWrite(DT, HIGH);
    encoder->realTimeUpdate();
    digitalWrite(DT, LOW);  // DT bounces low while CLK settles low
    delay(3);
    encoder->realTimeUpdate();
    digitalWrite(DT, HIGH);
    delay(3);
    encoder->realTimeUpdate();
    edge(0, 0);  // DT really falls
    edge(1, 0);
    edge(1, 1);

    TEST_ASSERT_TRUE(encoder->isDownPressed());
    TEST_ASSERT_FALSE(encoder->isDownPressed());
    TEST_ASSERT_FALSE(encoder->isUpPressed());
}

// Wiggling the shaft between detents never completes a cycle: no step,
// whether it turns back or returns to rest.
void test_wiggle_between_detents_does_not_count()
{
    rest();
    edge(1, 0);
    edge(0, 0);
    edge(1, 0);
    edge(1, 1);
    TEST_ASSERT_FALSE(encoder->isUpPressed());
    TEST_ASSERT_FALSE(encoder->isDownPressed());

    edge(0, 1);
    edge(0, 0);
    edge(0, 1);
    edge(1, 1);
    TEST_ASSERT_FALSE(encoder->isUpPressed());
    TEST_ASSERT_FALSE(encoder->isDownPressed());
}

// Both lines moving between two polls is an impossible jump (a skipped
// transition during a long stall), not a step.
void test_both_lines_moving_at_once_is_ignored()
{
    rest();
    edge(0, 0);  // from 11 to 00 in one go
    edge(1, 1);
    TEST_ASSERT_FALSE(encoder->isUpPressed());
    TEST_ASSERT_FALSE(encoder->isDownPressed());
}

void test_detent_puts_nothing_on_serial()
{
    rest();
    armSerialMarker();
    detentUp();
    TEST_ASSERT_TRUE(encoder->isUpPressed());
    TEST_ASSERT_EQUAL_STRING("", Serial.lastLine().c_str());
}

void test_select_press_puts_nothing_on_serial()
{
    digitalWrite(SW, LOW);
    encoder->realTimeUpdate();
    delay(25);  // past SWITCH_DEBOUNCE_MS
    encoder->realTimeUpdate();
    armSerialMarker();

    TEST_ASSERT_TRUE(encoder->isSelectPressed());
    TEST_ASSERT_EQUAL_STRING("", Serial.lastLine().c_str());
}

// The device needs no external resistors: it pulls all three pins up.
void test_pins_are_pulled_up()
{
    TEST_ASSERT_EQUAL(INPUT_PULLUP, fake_pinMode(CLK));
    TEST_ASSERT_EQUAL(INPUT_PULLUP, fake_pinMode(DT));
    TEST_ASSERT_EQUAL(INPUT_PULLUP, fake_pinMode(SW));
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_one_detent_is_one_step);
    RUN_TEST(test_bounce_on_clk_does_not_double_step);
    RUN_TEST(test_bounce_on_dt_at_the_clk_edge_keeps_the_direction);
    RUN_TEST(test_wiggle_between_detents_does_not_count);
    RUN_TEST(test_both_lines_moving_at_once_is_ignored);
    RUN_TEST(test_detent_puts_nothing_on_serial);
    RUN_TEST(test_select_press_puts_nothing_on_serial);
    RUN_TEST(test_pins_are_pulled_up);
    return UNITY_END();
}
