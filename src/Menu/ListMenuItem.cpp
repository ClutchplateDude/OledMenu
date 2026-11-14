#include "ListMenuItem.hpp"
#include "../Display/InfoDisplayRender.hpp"
#include "Menu.hpp"
#include <string.h>
#include <stdlib.h>

ListMenuItem::ListMenuItem(uint16_t id, const char* name, const char* const* options,
                           uint8_t optionCount)
    : MenuItem(id, name),
      _options(options),
      _optionCount(optionCount > 0 ? optionCount : 1),
      _selectedIndex(0),
      _inSelectionMode(false),
      _tempIndex(0),
      _waitForSelectRelease(false) {
}

void ListMenuItem::setValueString(const char* valueStr) {
    if (valueStr == nullptr || _options == nullptr) return;
    for (uint8_t i = 0; i < _optionCount; i++) {
        if (_options[i] != nullptr && strcmp(_options[i], valueStr) == 0) {
            _selectedIndex = i;
            return;
        }
    }
    int idx = atoi(valueStr);
    if (idx >= 0 && (uint8_t)idx < _optionCount) {
        _selectedIndex = (uint8_t)idx;
    }
}

void ListMenuItem::enterSelectionMode() {
    _inSelectionMode = true;
    _waitForSelectRelease = true;  // Ignore confirm until user releases and presses SELECT again
    _tempIndex = (_selectedIndex < _optionCount) ? _selectedIndex : 0;
}

void ListMenuItem::render(InfoDisplayRender* display, uint8_t x, uint8_t y, bool inverse, int width) {
    if (display == nullptr || _options == nullptr || _optionCount == 0) {
        return;
    }
    uint8_t idx = _inSelectionMode ? _tempIndex : _selectedIndex;
    if (idx >= _optionCount) {
        idx = _optionCount - 1;
    }
    const char* valueStr = _options[idx];
    if (valueStr == nullptr) {
        valueStr = "";
    }
    const uint8_t rowHeight = 9;
    const int charW = 6;
    const int valueLen = (int)strlen(valueStr);
    const int valueWidth = valueLen * charW;
    const int valueX = x + width - valueWidth;

    if (inverse) {
        display->getDisplayDevice()->setColor(WHITE);
        display->getDisplayDevice()->fillRect(x, y, width, rowHeight);
        display->getDisplayDevice()->setColor(INVERSE);
        display->drawString(x + 1, y + 1, _inSelectionMode? (String(">") + String(name)).c_str() : name);
        display->drawString(valueX, y + 1, valueStr);
        display->getDisplayDevice()->setColor(WHITE);
    } else {
        display->drawString(x + 1, y + 1, name);
        display->drawString(valueX, y + 1, valueStr);
    }
}

InputResult ListMenuItem::handleInput(InputDevice* input) {
    if (input == nullptr) {
        return CONFIRMED;
    }
    if (!_inSelectionMode) {
        if (input->isSelectPressed()) {
            enterSelectionMode();
            return CONSUMED;
        }
        return CONSUMED;
    }
    if (input->isUpPressed()) {
        _tempIndex = (_tempIndex + 1) % _optionCount;
        return CONSUMED;
    }
    if (input->isDownPressed()) {
        _tempIndex = (_tempIndex == 0) ? (_optionCount - 1) : (_tempIndex - 1);
        return CONSUMED;
    }
    if (input->isSelectPressed()) {
        if (_waitForSelectRelease) {
            return CONSUMED;  // Same press that entered selection mode; wait for release then new press
        }
        _selectedIndex = _tempIndex;
        _inSelectionMode = false;
        if (_menu != nullptr && _options != nullptr && _selectedIndex < _optionCount && _options[_selectedIndex] != nullptr) {
            _menu->invokeMenuActivity(getId(), _options[_selectedIndex]);
        } else if (_menu != nullptr) {
            _menu->invokeMenuActivity(getId(), "");
        }
        return CONFIRMED;
    }
    _waitForSelectRelease = false;  // SELECT released; next press can confirm
    return CONSUMED;
}

void ListMenuItem::getValueString(char* buffer, uint8_t bufferSize) {
    if (buffer == nullptr || bufferSize == 0) {
        return;
    }
    uint8_t idx = (_selectedIndex < _optionCount) ? _selectedIndex : 0;
    const char* opt = _options != nullptr ? _options[idx] : "";
    if (opt == nullptr) {
        opt = "";
    }
    strncpy(buffer, opt, bufferSize - 1);
    buffer[bufferSize - 1] = '\0';
}
