// RotaryEncoder (src/Menu/RotaryEncoderInput.hpp): the pin-reading input
// device every board shares. It must leave Serial alone: on the
// HandController Serial is the client-facing LX200 stream, so one debug
// line per detent or click lands inside a PC client's replies.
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

// Sample the pins twice with more than the debounce window in between:
// the first sample only registers the new level as a candidate, the
// second commits it.
static void settle(unsigned long ms)
{
    encoder->realTimeUpdate();
    delay(ms);
    encoder->realTimeUpdate();
}

static void armSerialMarker()
{
    Serial.println("");  // anything printed after this is the library's doing
}

void test_up_detent_puts_nothing_on_serial()
{
    digitalWrite(DT, LOW);
    digitalWrite(CLK, LOW);
    settle(5);
    armSerialMarker();

    TEST_ASSERT_TRUE(encoder->isUpPressed());
    TEST_ASSERT_EQUAL_STRING("", Serial.lastLine().c_str());
}

void test_down_detent_puts_nothing_on_serial()
{
    digitalWrite(DT, HIGH);
    digitalWrite(CLK, LOW);
    settle(5);
    armSerialMarker();

    TEST_ASSERT_TRUE(encoder->isDownPressed());
    TEST_ASSERT_EQUAL_STRING("", Serial.lastLine().c_str());
}

void test_select_press_puts_nothing_on_serial()
{
    digitalWrite(SW, LOW);
    settle(25);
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
    RUN_TEST(test_up_detent_puts_nothing_on_serial);
    RUN_TEST(test_down_detent_puts_nothing_on_serial);
    RUN_TEST(test_select_press_puts_nothing_on_serial);
    RUN_TEST(test_pins_are_pulled_up);
    return UNITY_END();
}
