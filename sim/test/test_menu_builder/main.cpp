// DefaultMenuBuilder (src/Menu/MenuParser.cpp): building the menu tree.
// Nested submenus are the hard case: closing the inner submenu must
// restore the OUTER submenu's context, not the grandparent's - restoring
// the grandparent sent later items into the root array and made the
// submenu's child menu contain the submenu itself (an infinitely
// recursive tree).
#include <string.h>
#include <unity.h>

#include "Menu/MenuParser.hpp"

void setUp() {}
void tearDown() {}

// Flat trees keep working: root holds its own items, the submenu holds
// its own, parent links are set.
void test_flat_tree_builds()
{
    const char* def =
        "Menu, 1, \"Main\"\n"
        "  Submenu, 2, \"A\"\n"
        "    Action, 3, \"One\"\n"
        "  Action, 9, \"Exit\"\n";
    DefaultMenuBuilder builder;
    MenuParser::Error error;
    TEST_ASSERT_TRUE(MenuParser::parse(def, &builder, &error));
    TEST_ASSERT_FALSE(builder.hadError());
    TEST_ASSERT_NOT_NULL(builder.getRootMenu());
    TEST_ASSERT_EQUAL(2, builder.getRootMenu()->getItemCount());
    MenuItem* submenu = builder.getRootMenu()->getItem(0);
    TEST_ASSERT_EQUAL_UINT16(2, submenu->getId());
    TEST_ASSERT_NOT_NULL(submenu->getChildMenu());
    TEST_ASSERT_EQUAL(1, submenu->getChildMenu()->getItemCount());
    TEST_ASSERT_EQUAL_STRING("One", submenu->getChildMenu()->getItem(0)->getName());
}

// A submenu inside a submenu: each menu holds exactly its own items, and
// walking the tree terminates.
void test_nested_submenu_builds_a_tree()
{
    const char* def =
        "Menu, 1, \"Main\"\n"
        "  Submenu, 2, \"Outer\"\n"
        "    Submenu, 3, \"Inner\"\n"
        "      Action, 4, \"Deep\"\n"
        "    Action, 5, \"Shallow\"\n"
        "  Action, 9, \"Exit\"\n";
    DefaultMenuBuilder builder;
    MenuParser::Error error;
    TEST_ASSERT_TRUE(MenuParser::parse(def, &builder, &error));
    TEST_ASSERT_FALSE(builder.hadError());
    TEST_ASSERT_NOT_NULL(builder.getRootMenu());

    // Root holds only Outer and Exit.
    Menu* root = builder.getRootMenu();
    TEST_ASSERT_EQUAL(2, root->getItemCount());
    TEST_ASSERT_EQUAL_STRING("Outer", root->getItem(0)->getName());
    TEST_ASSERT_EQUAL_STRING("Exit", root->getItem(1)->getName());

    // Outer holds Inner and Shallow - not itself.
    Menu* outer = root->getItem(0)->getChildMenu();
    TEST_ASSERT_NOT_NULL(outer);
    TEST_ASSERT_EQUAL(2, outer->getItemCount());
    TEST_ASSERT_EQUAL_STRING("Inner", outer->getItem(0)->getName());
    TEST_ASSERT_EQUAL_STRING("Shallow", outer->getItem(1)->getName());

    // Inner holds only Deep.
    Menu* inner = outer->getItem(0)->getChildMenu();
    TEST_ASSERT_NOT_NULL(inner);
    TEST_ASSERT_EQUAL(1, inner->getItemCount());
    TEST_ASSERT_EQUAL_STRING("Deep", inner->getItem(0)->getName());

    // Parents wired all the way up.
    TEST_ASSERT_EQUAL(root, outer->getParent());
    TEST_ASSERT_EQUAL(outer, inner->getParent());
}

// Two sibling submenus after a nested one: closing the inner submenu must
// leave the outer submenu open for the following items.
void test_items_after_a_nested_submenu_land_in_the_outer_submenu()
{
    const char* def =
        "Menu, 1, \"Main\"\n"
        "  Submenu, 2, \"Outer\"\n"
        "    Submenu, 3, \"Inner\"\n"
        "      Action, 4, \"Deep\"\n"
        "    Action, 5, \"After inner\"\n"
        "    Action, 6, \"After that\"\n"
        "  Action, 9, \"Exit\"\n";
    DefaultMenuBuilder builder;
    MenuParser::Error error;
    TEST_ASSERT_TRUE(MenuParser::parse(def, &builder, &error));
    TEST_ASSERT_FALSE(builder.hadError());

    Menu* outer = builder.getRootMenu()->getItem(0)->getChildMenu();
    TEST_ASSERT_EQUAL(3, outer->getItemCount());  // Inner, "After inner", "After that"
    TEST_ASSERT_EQUAL_STRING("After inner", outer->getItem(1)->getName());
    TEST_ASSERT_EQUAL_STRING("After that", outer->getItem(2)->getName());
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_flat_tree_builds);
    RUN_TEST(test_nested_submenu_builds_a_tree);
    RUN_TEST(test_items_after_a_nested_submenu_land_in_the_outer_submenu);
    return UNITY_END();
}
