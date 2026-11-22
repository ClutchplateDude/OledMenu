#include "StringMenuItem.hpp"
#include "../Display/InfoDisplayRender.hpp"
#include "Menu.hpp"
#include "RowLayout.hpp"
#include <Arduino.h>
#include <string.h>

#define LONG_PRESS_MS 750
#define EDIT_MODE_SHORT_PRESS_IGNORE_MS 400

static const uint8_t ASCII_MIN = 32;   // SPACE
static const uint8_t ASCII_MAX = 127;   // DEL (exclusive in cycle: 32..126 visible)

StringMenuItem::StringMenuItem(uint16_t id, const char* name, bool caseInsensitive)
    : MenuItem(id, name),
      _caseInsensitive(caseInsensitive),
      _cursorPos(0),
      _isEditing(false),
      _pendingShortPress(false),
      _editModeEnterTime(0) {
    _buffer[0] = '\0';
    _editBuffer[0] = '\0';
}

void StringMenuItem::setValueString(const char* valueStr) {
    if (valueStr == nullptr) return;
    strncpy(_buffer, valueStr, STRING_BUFFER_SIZE - 1);
    _buffer[STRING_BUFFER_SIZE - 1] = '\0';
}

uint8_t StringMenuItem::getEditBufferLen() const {
    uint8_t i = 0;
    while (i < STRING_BUFFER_SIZE - 1 && _editBuffer[i] != '\0') {
        i++;
    }
    return i;
}

void StringMenuItem::cycleCharForward(uint8_t pos) {
    if (pos >= STRING_BUFFER_SIZE - 1) return;
    char& c = _editBuffer[pos];
    if (c == '\0') {
        c = (char)ASCII_MIN;  // Append: first cycle adds character (SPACE)
        if (pos < STRING_BUFFER_SIZE - 1)
            _editBuffer[pos + 1] = '\0';  // Extend string
    } else {
        uint8_t u = (uint8_t)c;
        u++;
        if (u > ASCII_MAX - 1) u = ASCII_MIN;
        c = (char)u;
    }
    if (_caseInsensitive && c >= 'a' && c <= 'z') {
        c = (char)(c - 'a' + 'A');
    }
}

void StringMenuItem::cycleCharBackward(uint8_t pos) {
    if (pos >= STRING_BUFFER_SIZE - 1) return;
    char& c = _editBuffer[pos];
    if (c == '\0') {
        c = (char)(ASCII_MAX - 1);  // Append: first cycle adds character
        if (pos < STRING_BUFFER_SIZE - 1)
            _editBuffer[pos + 1] = '\0';  // Extend string
    } else {
        uint8_t u = (uint8_t)c;
        if (u <= ASCII_MIN) u = ASCII_MAX;
        u--;
        c = (char)u;
    }
    if (_caseInsensitive && c >= 'a' && c <= 'z') {
        c = (char)(c - 'a' + 'A');
    }
}

void StringMenuItem::moveCursorRight() {
    uint8_t len = getEditBufferLen();
    if (len == 0) {
        _cursorPos = 0;
        return;
    }
    if (_cursorPos < len - 1) {
        _cursorPos++;
        return;
    }
    if (_cursorPos == len - 1 && len < STRING_BUFFER_SIZE - 1) {
        _cursorPos = len;  // Enter append position (one past last character)
        return;
    }
    // _cursorPos == len or len >= 16: wrap to 0 (no character appended)
    _cursorPos = 0;
}

void StringMenuItem::enterEditMode() {
    _isEditing = true;
    _pendingShortPress = false;
    _editModeEnterTime = millis();
    strncpy(_editBuffer, _buffer, STRING_BUFFER_SIZE - 1);
    _editBuffer[STRING_BUFFER_SIZE - 1] = '\0';
    _cursorPos = 0;
}

void StringMenuItem::confirmEdit() {
    strncpy(_buffer, _editBuffer, STRING_BUFFER_SIZE - 1);
    _buffer[STRING_BUFFER_SIZE - 1] = '\0';
    _isEditing = false;
    if (_menu != nullptr) {
        _menu->invokeMenuActivity(getId(), _buffer);
    }
}

void StringMenuItem::render(InfoDisplayRender* display, uint8_t x, uint8_t y, bool inverse, int width) {
    if (display == nullptr) return;
    const uint8_t rowHeight = 9;
    const int rowRight = rowValueRight(x, width);
    const char* valueStr = _isEditing ? _editBuffer : "";
    char buf[STRING_BUFFER_SIZE];
    if (!_isEditing) {
        getValueString(buf, STRING_BUFFER_SIZE);
        valueStr = buf;
    }
    const uint8_t valueLen = (uint8_t)strlen(valueStr);
    const int charW = 6;
    // When editing: show append position (one extra cell) when cursor at len and len < 16
    int drawLen = (_isEditing && valueLen == 0) ? 1 : (int)valueLen;
    if (_isEditing && _cursorPos == valueLen && valueLen < STRING_BUFFER_SIZE - 1)
        drawLen = (int)valueLen + 1;
    // Editing draws fixed-width character cells (one per cursor position);
    // the plain value is right-aligned with the font's measured width.
    const int valueStartX = _isEditing
                                ? rowRight - drawLen * charW
                                : rightAlignedStart(display, rowRight, valueStr);

    if (inverse) {
        display->getDisplayDevice()->setColor(WHITE);
        display->getDisplayDevice()->fillRect(x, y, width, rowHeight);
        display->getDisplayDevice()->setColor(INVERSE);
        display->drawString(x + 1, y + 1, name);
    } else {
        display->drawString(x + 1, y + 1, name);
    }

    if (drawLen == 0) return;

    if (_isEditing) {
        char oneChar[2] = { 0, 0 };
        uint8_t loopLen = (uint8_t)drawLen;  // includes append cell when cursor at len
        for (uint8_t i = 0; i < loopLen; i++) {
            if (i < valueLen)
                oneChar[0] = valueStr[i] ? valueStr[i] : ' ';
            else
                oneChar[0] = (_editBuffer[i] != '\0') ? _editBuffer[i] : ' ';  // append position: space when unedited
            int cx = valueStartX + (int)i * charW;
            if (i == _cursorPos) {
                display->getDisplayDevice()->setColor(BLACK);
                display->getDisplayDevice()->fillRect(cx - 1, y, charW + 1, rowHeight);
                display->getDisplayDevice()->setColor(WHITE);
                display->drawString(cx, y + 1, oneChar);
                display->getDisplayDevice()->setColor(inverse ? INVERSE : WHITE);
            } else {
                display->drawString(cx, y + 1, oneChar);
            }
        }
    } else {
        display->drawString(valueStartX, y + 1, valueStr);
    }

    if (inverse) {
        display->getDisplayDevice()->setColor(WHITE);
    }
}

InputResult StringMenuItem::handleInput(InputDevice* input) {
    if (input == nullptr) return CONFIRMED;
    if (!_isEditing) {
        if (input->isSelectPressed()) {
            enterEditMode();
        }
        return CONSUMED;
    }
    if (input->isUpPressed()) {
        cycleCharForward(_cursorPos);
        return CONSUMED;
    }
    if (input->isDownPressed()) {
        cycleCharBackward(_cursorPos);
        return CONSUMED;
    }
    if (input->isSelectPressed()) {
        if (input->getSelectPressDuration() >= LONG_PRESS_MS) {
            _pendingShortPress = false;
            confirmEdit();
            return CONFIRMED;
        }
        _pendingShortPress = true;
    } else {
        if (_pendingShortPress) {
            _pendingShortPress = false;
            if ((uint32_t)(millis() - _editModeEnterTime) > EDIT_MODE_SHORT_PRESS_IGNORE_MS) {
                moveCursorRight();
            }
        }
    }
    return CONSUMED;
}

void StringMenuItem::getValueString(char* buffer, uint8_t bufferSize) {
    if (buffer == nullptr || bufferSize == 0) return;
    strncpy(buffer, _buffer, bufferSize - 1);
    buffer[bufferSize - 1] = '\0';
}

void StringMenuItem::setValue(const char* value) {
    if (value == nullptr) return;
    strncpy(_buffer, value, STRING_BUFFER_SIZE - 1);
    _buffer[STRING_BUFFER_SIZE - 1] = '\0';
}
