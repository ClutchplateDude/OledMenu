// Compiles the OledMenu library sources into the simulator as a single
// translation unit (include-path trick from the HandController's test
// harness). A project cannot lib_deps-symlink the repository it lives in,
// so this stands in for the library build.
#include "Menu/Menu.cpp"
#include "Menu/MenuItem.cpp"
#include "Menu/MenuNavigator.cpp"
#include "Menu/MenuParser.cpp"
#include "Menu/ActionMenuItem.cpp"
#include "Menu/BooleanMenuItem.cpp"
#include "Menu/NumericMenuItem.cpp"
#include "Menu/RangedIntegerMenuItem.cpp"
#include "Menu/MultiIntegerMenuItem.cpp"
#include "Menu/StringMenuItem.cpp"
#include "Menu/ListMenuItem.cpp"
#include "Menu/SubmenuItem.cpp"
#include "Menu/LabelMenuItem.cpp"
#include "Display/Icons.cpp"
