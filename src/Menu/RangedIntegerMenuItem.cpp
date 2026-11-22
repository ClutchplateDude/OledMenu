#include "RangedIntegerMenuItem.hpp"
#include "../Display/InfoDisplayRender.hpp"
#include "Menu.hpp"
#include "RowLayout.hpp"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

RangedIntegerMenuItem::RangedIntegerMenuItem(uint16_t id, const char* name, long minValue, long maxValue)
    : MenuItem(id, name),
      _minValue(minValue),
      _maxValue(maxValue),
      _value(0),
      _valueBeforeEdit(0),
      _isEditing(false),
      _waitForSelectRelease(false),
      _pendingShortPress(false) {
    if (_minValue > _maxValue) {
        const long swap = _minValue;
        _minValue = _maxValue;
        _maxValue = swap;
    }
    _value = clampToRange(0);
}

long RangedIntegerMenuItem::clampToRange(long value) const {
    if (value < _minValue) return _minValue;
    if (value > _maxValue) return _maxValue;
    return value;
}

void RangedIntegerMenuItem::setValueString(const char* valueStr) {
    if (valueStr == nullptr) return;
    _value = clampToRange(strtol(valueStr, nullptr, 10));
}

void RangedIntegerMenuItem::getValueString(char* buffer, uint8_t bufferSize) {
    if (buffer == nullptr || bufferSize == 0) return;
    snprintf(buffer, bufferSize, "%ld", _value);
}

void RangedIntegerMenuItem::confirmEdit() {
    _isEditing = false;
    if (_menu != nullptr) {
        char value[16];
        getValueString(value, sizeof(value));
        _menu->invokeMenuActivity(getId(), value);
    }
}

void RangedIntegerMenuItem::render(InfoDisplayRender* display, uint8_t x, uint8_t y, bool inverse, int width) {
    if (display == nullptr) return;
    const uint8_t rowHeight = 9;
    const int valueRight = rowValueRight(x, width);
    char value[16];
    getValueString(value, sizeof(value));
    const int valueX = rightAlignedStart(display, valueRight, value);

    // The name, with '>' marking edit mode. Shortened at its end if it would
    // run into the value (one blank column is kept between them).
    char label[68];
    snprintf(label, sizeof(label), "%s%s", _isEditing ? ">" : "", name);
    const int labelMaxWidth = valueX - 6 - (x + 1);
    int labelLen = (int) strlen(label);
    while (labelLen > 0 && (int) display->getStringWidth(label) > labelMaxWidth) {
        label[--labelLen] = '\0';
    }

    if (inverse) {
        display->getDisplayDevice()->setColor(WHITE);
        display->getDisplayDevice()->fillRect(x, y, width, rowHeight);
        display->getDisplayDevice()->setColor(INVERSE);
        display->drawString(x + 1, y + 1, label);
        display->drawString(valueX, y + 1, value);
        display->getDisplayDevice()->setColor(WHITE);
    } else {
        display->drawString(x + 1, y + 1, label);
        display->drawString(valueX, y + 1, value);
    }
}

InputResult RangedIntegerMenuItem::handleInput(InputDevice* input) {
    if (input == nullptr) return CONFIRMED;

    if (!_isEditing) {
        if (input->isSelectPressed()) {
            _isEditing = true;
            _valueBeforeEdit = _value;
            _waitForSelectRelease = true;
            _pendingShortPress = false;
        }
        return CONSUMED;
    }

    if (input->isUpPressed()) {
        // Wrap at the limits: past max continues at min.
        _value = (_value >= _maxValue) ? _minValue : _value + 1;
        return CONSUMED;
    }
    if (input->isDownPressed()) {
        _value = (_value <= _minValue) ? _maxValue : _value - 1;
        return CONSUMED;
    }

    if (input->isSelectPressed()) {
        if (_waitForSelectRelease) {
            return CONSUMED;  // Still the press that entered edit mode
        }
        if (input->getSelectPressDuration() >= LONG_PRESS_THRESHOLD_MS) {
            // Held long enough: cancel, restoring the value from before editing.
            _pendingShortPress = false;
            _value = _valueBeforeEdit;
            _isEditing = false;
            return CANCELLED;
        }
        _pendingShortPress = true;
    } else {
        _waitForSelectRelease = false;  // SELECT released; the next press counts
        if (_pendingShortPress) {
            // Released before the long-press threshold: a short click.
            _pendingShortPress = false;
            confirmEdit();
            return CONFIRMED;
        }
    }
    return CONSUMED;
}
