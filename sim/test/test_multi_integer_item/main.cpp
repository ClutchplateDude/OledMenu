// MultiIntegerMenuItem (src/Menu/MultiIntegerMenuItem.hpp): one row, 1-4
// integer parts with units. Values travel in payload form - parts joined
// by '|', a sign part merged into the token after it.
#include <string.h>
#include <unity.h>
#include "Menu/MultiIntegerMenuItem.hpp"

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

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_payload_is_parts_joined_by_pipe);
    RUN_TEST(test_values_clamp_into_their_parts);
    RUN_TEST(test_sign_part_merges_into_the_following_token);
    RUN_TEST(test_negative_range_without_sign_part_is_just_a_number);
    return UNITY_END();
}
