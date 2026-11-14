#include "MenuItem.hpp"

MenuItem::MenuItem(uint16_t id, const char* name)
    : id(id), name(name), _menu(nullptr) {
}

void MenuItem::setValueString(const char* valueStr) {
    (void)valueStr;
    /* Default: no-op. Editable types override. */
}
