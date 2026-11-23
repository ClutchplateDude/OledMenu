// MenuParser (src/Menu/MenuParser.cpp): rejecting tab indentation, and
// reporting where a parse failed. Indentation is counted in characters,
// so a tab-indented line among space-indented siblings used to close its
// submenu silently and drop the items after it into the parent menu. It
// is a parse error now, and parse() names the line.
#include <string.h>
#include <unity.h>

#include "Menu/MenuParser.hpp"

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
    // The reader takes at most 95 characters per chunk, so a longer line
    // arrives as two; it is still one line of the file.
    String longComment = "# ";
    while (longComment.length() < 120)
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

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_tab_in_indentation_is_rejected);
    RUN_TEST(test_tab_after_spaces_in_indentation_is_rejected);
    RUN_TEST(test_successful_parse_reports_no_error);
    RUN_TEST(test_syntax_error_reports_its_line);
    RUN_TEST(test_overlong_line_still_counts_as_one_line);
    RUN_TEST(test_large_menu_parses);
    return UNITY_END();
}
