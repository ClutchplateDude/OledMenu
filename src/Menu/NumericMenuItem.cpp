#include "NumericMenuItem.hpp"
#include "../Display/InfoDisplayRender.hpp"
#include "Menu.hpp"
#include "RowLayout.hpp"
#include <Arduino.h>
#include <stdlib.h>

#define LONG_PRESS_MS 750

#define EDIT_MODE_SHORT_PRESS_IGNORE_MS 400

NumericMenuItem::NumericMenuItem(uint16_t id, const char* name)
    : MenuItem(id, name), _type(NumericType::INT16), _valueInt(0), _valueFloat(0),
      _cursorPos(0), _isEditing(false), _pendingShortPress(false), _editModeEnterTime(0), _decimalPlaces(0) {
    _editBuffer[0] = '\0';
}

NumericMenuItem::NumericMenuItem(uint16_t id, const char* name, uint8_t decimalPlaces)
    : MenuItem(id, name), _type(NumericType::FLOAT), _valueInt(0), _valueFloat(0),
      _cursorPos(0), _isEditing(false), _pendingShortPress(false), _editModeEnterTime(0), _decimalPlaces(decimalPlaces < 5 ? decimalPlaces : 4) {
    _editBuffer[0] = '\0';
}

void NumericMenuItem::setValueString(const char* valueStr) {
    if (valueStr == nullptr) return;
    if (_type == NumericType::INT16) {
        _valueInt = (int16_t)atoi(valueStr);
    } else {
        _valueFloat = atof(valueStr);
    }
}

void NumericMenuItem::formatFloat(float value, char* buffer, uint8_t bufferSize, uint8_t decimalPlaces) {
    if (buffer == nullptr || bufferSize < 3) return;
    uint8_t pos = 0;
    if (value < 0) {
        buffer[pos++] = '-';
        value = -value;
    }
    int32_t intPart = (int32_t)value;
    if (intPart == 0) {
        buffer[pos++] = '0';
    } else {
        char tmp[8];
        uint8_t i = 0;
        int32_t n = intPart;
        if (n < 0) n = -n;
        while (n > 0 && i < 7) {
            tmp[i++] = '0' + (n % 10);
            n /= 10;
        }
        while (i > 0 && pos < (uint8_t)(bufferSize - 1))
            buffer[pos++] = tmp[--i];
    }
    if (decimalPlaces > 0 && pos < (uint8_t)(bufferSize - 2)) {
        buffer[pos++] = '.';
        float frac = value - (int32_t)value;
        if (frac < 0) frac = -frac;
        for (uint8_t d = 0; d < decimalPlaces && pos < bufferSize - 1; d++) {
            frac *= 10;
            uint8_t digit = (uint8_t)frac;
            buffer[pos++] = '0' + digit;
            frac -= digit;
        }
    }
    buffer[pos] = '\0';
}

void NumericMenuItem::enterEditMode() {
    _isEditing = true;
    _pendingShortPress = false;
    _editModeEnterTime = millis();
    if (_type == NumericType::INT16) {
        snprintf(_editBuffer, EDIT_BUFFER_SIZE, "%d", (int)_valueInt);
    } else {
        formatFloat(_valueFloat, _editBuffer, EDIT_BUFFER_SIZE, _decimalPlaces);
    }
    uint8_t len = getEditBufferLen();
    _cursorPos = (len > 0) ? (len - 1) : 0;
}

uint8_t NumericMenuItem::getEditBufferLen() const {
    uint8_t i = 0;
    while (i < EDIT_BUFFER_SIZE && _editBuffer[i] != '\0') i++;
    return i;
}

void NumericMenuItem::confirmEdit() {
    if (_type == NumericType::INT16) {
        _valueInt = (int16_t)atoi(_editBuffer);
    } else {
        _valueFloat = atof(_editBuffer);
    }
    _isEditing = false;
    if (_menu != nullptr) {
        _menu->invokeMenuActivity(getId(), _editBuffer);
    }
}

void NumericMenuItem::incrementDigitAt(uint8_t pos) {
    if (pos >= getEditBufferLen()) return;
    char& c = _editBuffer[pos];
    if (c == '-') {
        int16_t v = (int16_t)atoi(_editBuffer);
        v = -v;
        snprintf(_editBuffer, EDIT_BUFFER_SIZE, "%d", (int)v);
        return;
    }
    if (c >= '0' && c <= '9') {
        if (c == '9') c = '0';
        else c++;
    }
}

void NumericMenuItem::decrementDigitAt(uint8_t pos) {
    if (pos >= getEditBufferLen()) return;
    char& c = _editBuffer[pos];
    if (c == '-') {
        int16_t v = (int16_t)atoi(_editBuffer);
        v = -v;
        snprintf(_editBuffer, EDIT_BUFFER_SIZE, "%d", (int)v);
        return;
    }
    if (c >= '0' && c <= '9') {
        if (c == '0') c = '9';
        else c--;
    }
}

void NumericMenuItem::moveCursorLeft() {
    uint8_t len = getEditBufferLen();
    if (len == 0) return;
    const uint8_t leftmostDigitPos = (_editBuffer[0] == '-') ? 1 : 0;
    if (_cursorPos == leftmostDigitPos) {
        if (_editBuffer[leftmostDigitPos] == '0') {
            _cursorPos = len - 1;
        } else if (len < EDIT_BUFFER_SIZE - 1) {
            for (uint8_t i = len; i > leftmostDigitPos; i--)
                _editBuffer[i] = _editBuffer[i - 1];
            _editBuffer[leftmostDigitPos] = '0';
            _editBuffer[len + 1] = '\0';
            _cursorPos = leftmostDigitPos;
        } else {
            _cursorPos = len - 1;
        }
    } else {
        _cursorPos--;
        if (_type == NumericType::FLOAT && _editBuffer[_cursorPos] == '.')
            _cursorPos = (_cursorPos == 0) ? len - 1 : _cursorPos - 1;
    }
}

InputResult NumericMenuItem::handleInput(InputDevice* input) {
    if (input == nullptr) return CONFIRMED;
    if (!_isEditing) {
        if (input->isSelectPressed())
            enterEditMode();
        return CONSUMED;
    }
    if (input->isUpPressed()) {
        incrementDigitAt(_cursorPos);
        return CONSUMED;
    }
    if (input->isDownPressed()) {
        decrementDigitAt(_cursorPos);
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
                moveCursorLeft();
            }
        }
    }
    return CONSUMED;
}

void NumericMenuItem::render(InfoDisplayRender* display, uint8_t x, uint8_t y, bool inverse, int width) {
    if (display == nullptr) return;
    const uint8_t rowHeight = 9;
    const int rowRight = rowValueRight(x, width);
    const char* valueStr = _isEditing ? _editBuffer : "";
    char buf[EDIT_BUFFER_SIZE];
    if (!_isEditing) {
        getValueString(buf, EDIT_BUFFER_SIZE);
        valueStr = buf;
    }
    const uint8_t valueLen = (uint8_t)strlen(valueStr);
    const int charW = 6;
    // Editing draws fixed-width digit cells (one per cursor position); the
    // plain value is right-aligned with the font's measured width.
    const int valueStartX = _isEditing
                                ? rowRight - (int) valueLen * charW
                                : rightAlignedStart(display, rowRight, valueStr);

    if (inverse) {
        display->getDisplayDevice()->setColor(WHITE);
        display->getDisplayDevice()->fillRect(x, y, width, rowHeight);
        display->getDisplayDevice()->setColor(INVERSE);
        display->drawString(x + 1, y + 1, name);
    } else {
        display->drawString(x + 1, y + 1, name);
    }

    if (valueLen == 0) return;

    if (_isEditing) {
        char oneChar[2] = { 0, 0 };
        for (uint8_t i = 0; i < valueLen; i++) {
            oneChar[0] = valueStr[i];
            int cx = valueStartX + (int)i * charW;
            if (i == _cursorPos) {
                display->getDisplayDevice()->setColor(BLACK);
                display->getDisplayDevice()->fillRect(cx-1, y, charW+1, rowHeight);
                display->getDisplayDevice()->setColor(WHITE);
                display->drawString(cx, y+1 , oneChar);
                display->getDisplayDevice()->setColor(inverse ? INVERSE : WHITE);
            } else {
                display->drawString(cx, y + 1, oneChar);
            }
        }
    } else {
        display->drawString(valueStartX, y + 1, valueStr);
    }

    if (inverse)
        display->getDisplayDevice()->setColor(WHITE);
}

void NumericMenuItem::getValueString(char* buffer, uint8_t bufferSize) {
    if (buffer == nullptr || bufferSize < 2) return;
    if (_type == NumericType::INT16) {
        snprintf(buffer, bufferSize, "%d", (int)_valueInt);
    } else {
        formatFloat(_valueFloat, buffer, bufferSize, _decimalPlaces);
    }
}
