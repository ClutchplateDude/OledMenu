#include "SubmenuItem.hpp"
#include "../Display/InfoDisplayRender.hpp"

SubmenuItem::SubmenuItem(uint16_t id, const char* name, Menu* childMenu)
    : MenuItem(id, name),
      _childMenu(childMenu) {
}

void SubmenuItem::render(InfoDisplayRender* display, uint8_t x, uint8_t y, bool inverse, int width) {
    if (display == nullptr) {
        return;
    }
    const uint8_t rowHeight = 9;
    const int arrowX = width - 8;  // Right-align ">"

    if (inverse) {
        display->getDisplayDevice()->setColor(WHITE);
        display->getDisplayDevice()->fillRect(x, y, width, rowHeight);
        display->getDisplayDevice()->setColor(INVERSE);
        display->drawString(x + 1, y + 1, name);
        display->drawString(arrowX, y + 1, ">");
        display->getDisplayDevice()->setColor(WHITE);
    } else {
        display->drawString(x + 1, y + 1, name);
        display->drawString(arrowX, y + 1, ">");
    }
}

InputResult SubmenuItem::handleInput(InputDevice* input) {
    (void)input;
    // On SELECT, navigator will check getChildMenu() and switch to child
    return CONFIRMED;
}

void SubmenuItem::getValueString(char* buffer, uint8_t bufferSize) {
    if (buffer != nullptr && bufferSize >= 2) {
        buffer[0] = '>';
        buffer[1] = '\0';
    }
}

void SubmenuItem::setValueString(const char* valueStr) {
    (void)valueStr;
    /* No-op for submenu */
}
