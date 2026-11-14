#include "LabelMenuItem.hpp"
#include "../Display/InfoDisplayRender.hpp"

LabelMenuItem::LabelMenuItem(uint16_t id, const char* labelText)
    : MenuItem(id, labelText) {
}

void LabelMenuItem::render(InfoDisplayRender* display, uint8_t x, uint8_t y, bool inverse, int width) {
    if (display == nullptr) {
        return;
    }
    if (inverse) {
        display->drawStringInverse(x, y, name, width);
    } else {
        display->drawString(x + 1, y + 1, name);
    }
}

InputResult LabelMenuItem::handleInput(InputDevice* input) {
    (void)input;
    /* Display-only: no callback, no edit mode. Return CONFIRMED so navigator stays in navigation (does not enter edit mode). */
    return CONFIRMED;
}

void LabelMenuItem::getValueString(char* buffer, uint8_t bufferSize) {
    if (buffer != nullptr && bufferSize > 0) {
        buffer[0] = '\0';
    }
}

void LabelMenuItem::setValueString(const char* valueStr) {
    (void)valueStr;
    /* No-op for label; optionally could update displayed text if we stored a mutable buffer */
}
