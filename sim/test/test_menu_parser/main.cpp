// MenuParser (src/Menu/MenuParser.cpp): rejecting tab indentation, and
// reporting where a parse failed. Indentation is counted in characters,
// so a tab-indented line among space-indented siblings used to close its
// submenu silently and drop the items after it into the parent menu. It
// is a parse error now, and parse() names the line.
#include <string.h>
#include <unity.h>

#include "Menu/MenuParser.hpp"
#include "Menu/MultiIntegerMenuItem.hpp"

// True when the definition fails to parse; the builder is scoped to the
// call because its state is undefined after a failure.
static bool parseFails(const char* def, MenuParser::Error* error)
{
    DefaultMenuBuilder builder;
    return !MenuParser::parse(def, &builder, error);
}

// Unity requires these even when unused.
void setUp() {}
void tearDown() {}

void test_tab_in_indentation_is_rejected()
{
    const char* def =
        "Menu, 1, \"Main Menu\"\n"
        "  Submenu, 2, \"Settings\"\n"
        "    Action, 3, \"Spaced\"\n"
        "\tAction, 4, \"Tabbed\"\n";
    MenuParser::Error error = {99, "stale"};

    TEST_ASSERT_TRUE(parseFails(def, &error));
    TEST_ASSERT_EQUAL(4, error.line);
    TEST_ASSERT_NOT_NULL(error.reason);
    TEST_ASSERT_TRUE(strstr(error.reason, "tab") != nullptr);
}

void test_tab_after_spaces_in_indentation_is_rejected()
{
    const char* def =
        "Menu, 1, \"Main Menu\"\n"
        "  Submenu, 2, \"Settings\"\n"
        "  \tAction, 3, \"Tab after spaces\"\n";
    MenuParser::Error error = {99, "stale"};

    TEST_ASSERT_TRUE(parseFails(def, &error));
    TEST_ASSERT_EQUAL(3, error.line);
}

void test_successful_parse_reports_no_error()
{
    const char* def =
        "Menu, 1, \"Main Menu\"\n"
        "  Action, 2, \"One\"\n";
    DefaultMenuBuilder builder;
    MenuParser::Error error = {7, "stale"};

    TEST_ASSERT_TRUE(MenuParser::parse(def, &builder, &error));
    TEST_ASSERT_EQUAL(0, error.line);
    TEST_ASSERT_NULL(error.reason);
}

void test_syntax_error_reports_its_line()
{
    const char* def =
        "Menu, 1, \"Main Menu\"\n"
        "# comments and blank lines count\n"
        "\n"
        "  Action, 2, \"One\"\n"
        "  Action, 3, Unquoted name\n";
    MenuParser::Error error = {99, "stale"};

    TEST_ASSERT_TRUE(parseFails(def, &error));
    TEST_ASSERT_EQUAL(5, error.line);
    TEST_ASSERT_NOT_NULL(error.reason);
}

void test_overlong_line_still_counts_as_one_line()
{
    // The reader takes at most MAX_LINE_LEN - 1 characters per chunk, so a
    // longer line arrives as two; it is still one line of the file.
    String longComment = "# ";
    while (longComment.length() < 200)
    {
        longComment += 'a';
    }
    String def = String("Menu, 1, \"Main Menu\"\n") + longComment + "\n\tAction, 2, \"Tabbed\"\n";
    MenuParser::Error error = {99, "stale"};

    TEST_ASSERT_TRUE(parseFails(def.c_str(), &error));
    TEST_ASSERT_EQUAL(3, error.line);
}

// The HandController draft menu (sim/menu.txt) mirrors the mount
// firmware's LCD menu: 21 points of interest in one Select and 56 items
// overall. The builder's capacity caps must hold a menu of that size.
void test_large_menu_parses()
{
    String def = "Menu, 1, \"Big\"\n";
    def += "  Submenu, 2, \"Goto\"\n";
    def += "    Select, 3, \"Object\"\n";
    for (int i = 1; i <= 21; i++)
    {
        def += String("      Option, \"POI ") + i + "\"\n";
    }
    def += "  Submenu, 4, \"Rest\"\n";
    for (int i = 0; i < 55; i++)
    {
        def += String("    Action, ") + (10 + i) + ", \"A\"\n";
    }

    DefaultMenuBuilder builder;
    MenuParser::Error error;
    bool parsed = MenuParser::parse(def.c_str(), &builder, &error);

    TEST_ASSERT_TRUE(parsed);
    TEST_ASSERT_FALSE(builder.hadError());
    TEST_ASSERT_NOT_NULL(builder.getRootMenu());
    TEST_ASSERT_EQUAL(2, builder.getRootMenu()->getItemCount());
}

class RecordingBuilder : public IMenuBuilder
{
public:
    int multiCount = 0;
    uint16_t multiId = 0;
    char multiName[64] = {0};
    uint8_t multiParts = 0;
    MultiIntegerMenuItem::Part multi[MultiIntegerMenuItem::MAX_PARTS];

    void beginRootMenu(uint16_t, const char*) override {}
    void endRootMenu() override {}
    void beginSubmenu(uint16_t, const char*) override {}
    void endSubmenu() override {}
    void addAction(uint16_t, const char*) override {}
    void addToggle(uint16_t, const char*) override {}
    void addInteger(uint16_t, const char*) override {}
    void addIntegerRanged(uint16_t, const char*, long, long) override {}
    void addMultiInteger(uint16_t id, const char* name, const MultiIntegerMenuItem::Part* parts, uint8_t count) override
    {
        multiCount++;
        multiId = id;
        strncpy(multiName, name ? name : "", sizeof(multiName) - 1);
        multiName[sizeof(multiName) - 1] = '\0';
        multiParts = count;
        for (uint8_t i = 0; i < count && i < MultiIntegerMenuItem::MAX_PARTS; i++)
        {
            multi[i] = parts[i];
        }
    }
    void addFloat(uint16_t, const char*, uint8_t) override {}
    void beginSelect(uint16_t, const char*) override {}
    void addOption(const char*) override {}
    void endSelect() override {}
    void addText(uint16_t, const char*) override {}
    void addTextUpper(uint16_t, const char*) override {}
    void addLabel(uint16_t, const char*) override {}
};

void test_multi_integer_three_parts()
{
    const char* def =
        "Menu, 1, \"Main\"\n"
        "  MultiInteger, 200, \"RA\", 0, 23, \"h\", 0, 59, \"m\", 0, 59, \"s\"\n";
    RecordingBuilder b;
    MenuParser::Error e;
    TEST_ASSERT_TRUE(MenuParser::parse(def, &b, &e));
    TEST_ASSERT_EQUAL_INT(1, b.multiCount);
    TEST_ASSERT_EQUAL_UINT16(200, b.multiId);
    TEST_ASSERT_EQUAL_STRING("RA", b.multiName);
    TEST_ASSERT_EQUAL_UINT8(3, b.multiParts);
    TEST_ASSERT_FALSE(b.multi[0].isSign);
    TEST_ASSERT_EQUAL_INT(0, b.multi[0].min);
    TEST_ASSERT_EQUAL_INT(23, b.multi[0].max);
    TEST_ASSERT_EQUAL_INT(1, b.multi[0].step);
    TEST_ASSERT_EQUAL_STRING("h", b.multi[0].unit);
    TEST_ASSERT_EQUAL_STRING("m", b.multi[1].unit);
    TEST_ASSERT_EQUAL_STRING("s", b.multi[2].unit);
}

void test_multi_integer_sign_and_step()
{
    const char* def =
        "Menu, 1, \"Main\"\n"
        "  MultiInteger, 450, \"Lon\", \xC2\xB1, 0, 180, 5, \"\xC2\xB0\", 0, 59, \"'\"\n";
    RecordingBuilder b;
    MenuParser::Error e;
    TEST_ASSERT_TRUE(MenuParser::parse(def, &b, &e));
    TEST_ASSERT_EQUAL_INT(1, b.multiCount);
    TEST_ASSERT_EQUAL_UINT16(450, b.multiId);
    TEST_ASSERT_EQUAL_UINT8(3, b.multiParts);
    TEST_ASSERT_TRUE(b.multi[0].isSign);
    TEST_ASSERT_FALSE(b.multi[1].isSign);
    TEST_ASSERT_EQUAL_INT(0, b.multi[1].min);
    TEST_ASSERT_EQUAL_INT(180, b.multi[1].max);
    TEST_ASSERT_EQUAL_INT(5, b.multi[1].step);
    TEST_ASSERT_EQUAL_STRING("\xC2\xB0", b.multi[1].unit);
    TEST_ASSERT_EQUAL_STRING("'", b.multi[2].unit);
}

void test_multi_integer_dec_with_escaped_quote_and_default_builder()
{
    const char* def =
        "Menu, 1, \"Main\"\n"
        "  MultiInteger, 204, \"DEC\", \xC2\xB1, 0, 90, \"\xC2\xB0\", 0, 59, \"'\", 0, 59, \"\\\"\"\n";
    DefaultMenuBuilder builder;
    MenuParser::Error e;
    TEST_ASSERT_TRUE(MenuParser::parse(def, &builder, &e));
    TEST_ASSERT_FALSE(builder.hadError());
    Menu* root = builder.getRootMenu();
    TEST_ASSERT_NOT_NULL(root);
    TEST_ASSERT_EQUAL(1, root->getItemCount());
    MenuItem* item = root->getItem(0);
    TEST_ASSERT_EQUAL_UINT16(204, item->getId());
    TEST_ASSERT_EQUAL_STRING("DEC", item->getName());
    item->setValueString("-76|30|0");
    char buf[32];
    item->getValueString(buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("-76|30|0", buf);
}

void test_multi_integer_rejections()
{
    const char* const cases[] = {
        "Menu, 1, \"M\"\n  MultiInteger, 1, \"X\", 0, 5, \"h\", \xC2\xB1\n",                         // sign not first
        "Menu, 1, \"M\"\n  MultiInteger, 1, \"X\", \xC2\xB1\n",                                     // sign alone
        "Menu, 1, \"M\"\n  MultiInteger, 1, \"X\", 0,1,\"a\", 0,1,\"b\", 0,1,\"c\", 0,1,\"d\", 0,1,\"e\"\n",  // five parts
        "Menu, 1, \"M\"\n  MultiInteger, 1, \"X\", 0, 5\n",                                         // missing unit
        "Menu, 1, \"M\"\n  MultiInteger, 1, \"X\", 5, 0, \"h\"\n",                                  // min > max
        "Menu, 1, \"M\"\n  MultiInteger, 1, \"X\", 0, 5, 0, \"h\"\n",                               // step < 1
        "Menu, 1, \"M\"\n  MultiInteger, 1, \"X\", 0, 5, \"h|i\"\n",                                // '|' in a unit
        "Menu, 1, \"M\"\n  MultiInteger, 1, \"X\", 0, 5, \"abcd\"\n",                               // unit > 3 bytes
        "Menu, 1, \"M\"\n  MultiInteger, 1, \"X\"\n",                                               // zero parts
        "Menu, 1, \"M\"\n  MultiInteger, 1, \"X\",\n",                                              // trailing comma, zero parts
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
    {
        MenuParser::Error error = {99, "stale"};
        TEST_ASSERT_TRUE_MESSAGE(parseFails(cases[i], &error), cases[i]);
        TEST_ASSERT_EQUAL_UINT16_MESSAGE(2, error.line, cases[i]);
        TEST_ASSERT_NOT_NULL(error.reason);
    }
}

void test_multi_integer_allows_inline_comment_and_trailing_comma()
{
    const char* def =
        "Menu, 1, \"Main\"\n"
        "  MultiInteger, 200, \"RA\", 0, 23, \"h\", 0, 59, \"m\", 0, 59, \"s\"  # :Sr#\n"
        "  MultiInteger, 201, \"Date\", 1, 12, \"/\", 1, 31, \"/\", 0, 99, \"\",\n"
        "  MultiInteger, 202, \"HA\", 0, 23, \"h\", 0, 59, \"m\",  # :SH#\n";
    RecordingBuilder b;
    MenuParser::Error e;
    TEST_ASSERT_TRUE(MenuParser::parse(def, &b, &e));
    TEST_ASSERT_EQUAL_INT(3, b.multiCount);
    TEST_ASSERT_EQUAL_UINT16(202, b.multiId);
    TEST_ASSERT_EQUAL_UINT8(2, b.multiParts);
}

void test_multi_integer_long_line_parses()
{
    // Over 95 bytes: indented 4-part MultiInteger with steps, wide ranges, and an inline comment.
    const char* def =
        "Menu, 1, \"Main\"\n"
        "  Submenu, 10, \"Setup\"\n"
        "    MultiInteger, 450, \"Coordinates\", \xC2\xB1, 0, 999999, 10, \"\xC2\xB0\", 0, 59, 5, \"'\", 0, 59, 1, \"\\\"\"  # wide line\n";
    RecordingBuilder b;
    MenuParser::Error e;
    TEST_ASSERT_TRUE(MenuParser::parse(def, &b, &e));
    TEST_ASSERT_EQUAL_INT(1, b.multiCount);
    TEST_ASSERT_EQUAL_UINT16(450, b.multiId);
    TEST_ASSERT_EQUAL_UINT8(4, b.multiParts);
    TEST_ASSERT_EQUAL_INT(999999, b.multi[1].max);
    TEST_ASSERT_EQUAL_INT(10, b.multi[1].step);
    TEST_ASSERT_EQUAL_STRING("\"", b.multi[3].unit);
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_tab_in_indentation_is_rejected);
    RUN_TEST(test_tab_after_spaces_in_indentation_is_rejected);
    RUN_TEST(test_successful_parse_reports_no_error);
    RUN_TEST(test_syntax_error_reports_its_line);
    RUN_TEST(test_overlong_line_still_counts_as_one_line);
    RUN_TEST(test_large_menu_parses);
    RUN_TEST(test_multi_integer_three_parts);
    RUN_TEST(test_multi_integer_sign_and_step);
    RUN_TEST(test_multi_integer_dec_with_escaped_quote_and_default_builder);
    RUN_TEST(test_multi_integer_rejections);
    RUN_TEST(test_multi_integer_allows_inline_comment_and_trailing_comma);
    RUN_TEST(test_multi_integer_long_line_parses);
    return UNITY_END();
}
