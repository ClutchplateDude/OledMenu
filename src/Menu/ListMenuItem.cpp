#include "ListMenuItem.hpp"
#include "../Display/InfoDisplayRender.hpp"
#include "Menu.hpp"
#include "RowLayout.hpp"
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
      _waitForSelectRelease(false),
      _pendingShortPress(false) {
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
    _pendingShortPress = false;
    _tempIndex = (_selectedIndex < _optionCount) ? _selectedIndex : 0;
}

void ListMenuItem::confirmSelection() {
    _selectedIndex = _tempIndex;
    _inSelectionMode = false;
    if (_menu != nullptr && _options != nullptr && _selectedIndex < _optionCount && _options[_selectedIndex] != nullptr) {
        _menu->invokeMenuActivity(getId(), _options[_selectedIndex]);
    } else if (_menu != nullptr) {
        _menu->invokeMenuActivity(getId(), "");
    }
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
    const int valueRight = rowValueRight(x, width);

    // The option, shortened at its end until it fits: the name is drawn at
    // x + 1 and its advance ends with a blank column, which serves as the
    // gap before the value. Without this a long name + option pair
    // overlapped and corrupted the row.
    char value[64];
    strncpy(value, valueStr, sizeof(value) - 1);
    value[sizeof(value) - 1] = '\0';
    const int available = valueRight - (x + 1 + (int) display->getStringWidth(name));
    int valueLen = (int) strlen(value);
    while (valueLen > 0 && (int) display->getStringWidth(value) > available) {
        value[--valueLen] = '\0';
    }
    const int valueX = rightAlignedStart(display, valueRight, value);

    if (inverse) {
        display->getDisplayDevice()->setColor(WHITE);
        display->getDisplayDevice()->fillRect(x, y, width, rowHeight);
        display->getDisplayDevice()->setColor(INVERSE);
        display->drawString(x + 1, y + 1, name);
        if (valueLen > 0) {
            display->drawString(valueX, y + 1, value);
        }
        display->getDisplayDevice()->setColor(WHITE);
    } else {
        display->drawString(x + 1, y + 1, name);
        if (valueLen > 0) {
            display->drawString(valueX, y + 1, value);
        }
    }
}

bool ListMenuItem::renderExclusive(InfoDisplayRender* display, uint8_t x, uint8_t contentY, uint8_t rows) {
    if (display == nullptr || _options == nullptr || _optionCount == 0 || !_inSelectionMode) {
        return false;
    }
    const uint8_t rowHeight = 9;
    const uint8_t top = listWindowTop(_tempIndex, _optionCount, rows);
    // Marker + option must fit on one line, ending one column inside the
    // display edge: trim the option at its end until it does.
    const int lineRight = (int) display->getDisplayDevice()->getWidth() - 1;
    char line[64];
    for (uint8_t row = 0; row < rows; row++) {
        const uint8_t idx = top + row;
        if (idx >= _optionCount) {
            break;
        }
        const char* option = _options[idx] != nullptr ? _options[idx] : "";
        // One-space indent; the marker takes the place of the indent.
        line[0] = (idx == _tempIndex) ? '>' : ' ';
        strncpy(line + 1, option, sizeof(line) - 2);
        line[sizeof(line) - 1] = '\0';
        int len = (int) strlen(line);
        while (len > 1 && (int) display->getStringWidth(line) > lineRight - x) {
            line[--len] = '\0';
        }
        display->drawString(x, contentY + row * rowHeight, line);
    }
    return true;
}

InputResult ListMenuItem::handleInput(InputDevice* input) {
    if (input == nullptr) {
        return CONFIRMED;
    }
    if (!_inSelectionMode) {
        if (input->isSelectPressed()) {
            enterSelectionMode();
        }
        return CONSUMED;
    }
    if (input->isDownPressed()) {
        // Wrap at the ends: the scroll window follows (see listWindowTop), so
        // wrapping down to the first option shows the top of the list with
        // the marker on the first line.
        _tempIndex = (_tempIndex + 1 >= _optionCount) ? 0 : (uint8_t) (_tempIndex + 1);
        return CONSUMED;
    }
    if (input->isUpPressed()) {
        // Wrapping up to the last option shows the bottom of the list with
        // the marker on the last line.
        _tempIndex = (_tempIndex == 0) ? (uint8_t) (_optionCount - 1) : (uint8_t) (_tempIndex - 1);
        return CONSUMED;
    }
    if (input->isSelectPressed()) {
        if (_waitForSelectRelease) {
            return CONSUMED;  // Still the press that entered selection mode
        }
        if (input->getSelectPressDuration() >= LONG_PRESS_THRESHOLD_MS) {
            // Held long enough: cancel, leaving the value unchanged.
            _pendingShortPress = false;
            _inSelectionMode = false;
            return CANCELLED;
        }
        _pendingShortPress = true;
    } else {
        _waitForSelectRelease = false;  // SELECT released; the next press counts
        if (_pendingShortPress) {
            // Released before the long-press threshold: a short click.
            _pendingShortPress = false;
            confirmSelection();
            return CONFIRMED;
        }
    }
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
