#include "ActionMenuItem.hpp"
#include "../Display/InfoDisplayRender.hpp"
#include "Menu.hpp"

ActionMenuItem::ActionMenuItem(uint16_t id, const char* name)
    : MenuItem(id, name) {
}

void ActionMenuItem::render(InfoDisplayRender* display, uint8_t x, uint8_t y, bool inverse, int width) {
    if (display == nullptr) {
        return;
    }
    
    if (inverse) {
        // Highlighted - use inverse rendering
        display->drawStringInverse(x, y, name, width);
    } else {
        // Normal rendering
        display->drawString(x+1, y+1, name);
    }
}

InputResult ActionMenuItem::handleInput(InputDevice* input) {
    (void)input;
    if (_menu != nullptr) {
        _menu->invokeMenuActivity(getId(), "");  // payload "id|"
    }
    return CONFIRMED;
}

void ActionMenuItem::getValueString(char* buffer, uint8_t bufferSize) {
    // Action items have no value
    if (buffer != nullptr && bufferSize > 0) {
        buffer[0] = '\0';  // Empty string
    }
}
