#include "BooleanMenuItem.hpp"
#include "../Display/InfoDisplayRender.hpp"
#include "../Display/Icons.hpp"
#include "Menu.hpp"
#include <string.h>

BooleanMenuItem::BooleanMenuItem(uint16_t id, const char* name)
    : MenuItem(id, name),
      _value(false) {
}

void BooleanMenuItem::setValueString(const char* valueStr) {
    if (valueStr == nullptr) return;
    if (strcmp(valueStr, "ON") == 0 || strcmp(valueStr, "on") == 0) _value = true;
    else if (strcmp(valueStr, "OFF") == 0 || strcmp(valueStr, "off") == 0) _value = false;
}

void BooleanMenuItem::render(InfoDisplayRender* display, uint8_t x, uint8_t y, bool inverse, int width) {
    if (display == nullptr) {
        return;
    }
    const char* valueStr = _value ? "ON" : "OFF";
    const uint8_t rowHeight = 9;
    const int valueX = width - 8;  // Right-align checkmark icon

    if (inverse) {
        display->getDisplayDevice()->setColor(WHITE);
        display->getDisplayDevice()->fillRect(x, y, width, rowHeight);
        display->getDisplayDevice()->setColor(INVERSE);
        display->drawString(x + 1, y + 1, name);
        display->drawMultiIcon(valueX, y + 1, ICON_TYPE_CHECKMARK_SMALL, _value ? 1 : 0);
        display->getDisplayDevice()->setColor(WHITE);
    } else {
        display->drawString(x + 1, y + 1, name);
        display->drawMultiIcon(valueX, y + 1, ICON_TYPE_CHECKMARK_SMALL, _value ? 1 : 0);
    }
}

InputResult BooleanMenuItem::handleInput(InputDevice* input) {
    (void)input;
    _value = !_value;
    if (_menu != nullptr) {
        _menu->invokeMenuActivity(getId(), _value ? "ON" : "OFF");
    }
    return CONFIRMED;
}

void BooleanMenuItem::getValueString(char* buffer, uint8_t bufferSize) {
    if (buffer != nullptr && bufferSize > 3) {
        if (_value) {
            buffer[0] = 'O';
            buffer[1] = 'N';
            buffer[2] = '\0';
        } else {
            buffer[0] = 'O';
            buffer[1] = 'F';
            buffer[2] = 'F';
            buffer[3] = '\0';
        }
    }
}
