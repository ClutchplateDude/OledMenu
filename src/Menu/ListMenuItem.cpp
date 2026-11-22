#include "ListMenuItem.hpp"
#include "../Display/InfoDisplayRender.hpp"
#include "Menu.hpp"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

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
    char trimmedValue[64];  // holds the value when it has to be shortened to fit the row
    const uint8_t rowHeight = 9;
    const int charW = 6;
    // Trim the value at its end so that the name (drawn at x + 1), one blank
    // column and the value all fit inside the row. Without this, a long
    // name + option pair overlapped and corrupted the row.
    const int nameRight = x + 1 + (int) strlen(name) * charW;
    int maxValueChars = (x + width - nameRight - charW) / charW;
    if (maxValueChars < 0) {
        maxValueChars = 0;
    }
    if (maxValueChars > (int) sizeof(trimmedValue) - 1) {
        maxValueChars = (int) sizeof(trimmedValue) - 1;
    }
    int valueLen = (int) strlen(valueStr);
    if (valueLen > maxValueChars) {
        memcpy(trimmedValue, valueStr, maxValueChars);
        trimmedValue[maxValueChars] = '\0';
        valueStr = trimmedValue;
        valueLen = maxValueChars;
    }
    const int valueWidth = valueLen * charW;
    const int valueX = x + width - valueWidth;

    if (inverse) {
        display->getDisplayDevice()->setColor(WHITE);
        display->getDisplayDevice()->fillRect(x, y, width, rowHeight);
        display->getDisplayDevice()->setColor(INVERSE);
        display->drawString(x + 1, y + 1, name);
        if (valueLen > 0) {
            display->drawString(valueX, y + 1, valueStr);
        }
        display->getDisplayDevice()->setColor(WHITE);
    } else {
        display->drawString(x + 1, y + 1, name);
        if (valueLen > 0) {
            display->drawString(valueX, y + 1, valueStr);
        }
    }
}

bool ListMenuItem::renderExclusive(InfoDisplayRender* display, uint8_t x, uint8_t contentY, uint8_t rows) {
    if (display == nullptr || _options == nullptr || _optionCount == 0 || !_inSelectionMode) {
        return false;
    }
    const uint8_t rowHeight = 9;
    const int charW = 6;
    const uint8_t top = listWindowTop(_tempIndex, _optionCount, rows);
    // Marker + option must fit on one line: trim the option at its end.
    const int displayWidth = (int) display->getDisplayDevice()->getWidth();
    int maxOptionChars = (displayWidth - x) / charW - 1;
    if (maxOptionChars < 0) {
        maxOptionChars = 0;
    }
    char line[64];
    const int lineCap = (int) sizeof(line) - 1;
    if (maxOptionChars > lineCap - 1) {
        maxOptionChars = lineCap - 1;
    }
    for (uint8_t row = 0; row < rows; row++) {
        const uint8_t idx = top + row;
        if (idx >= _optionCount) {
            break;
        }
        const char* option = _options[idx] != nullptr ? _options[idx] : "";
        // One-space indent; the marker takes the place of the indent.
        line[0] = (idx == _tempIndex) ? '>' : ' ';
        int len = (int) strlen(option);
        if (len > maxOptionChars) {
            len = maxOptionChars;
        }
        memcpy(line + 1, option, len);
        line[1 + len] = '\0';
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
