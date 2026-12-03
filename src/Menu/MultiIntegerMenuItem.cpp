#include "MultiIntegerMenuItem.hpp"
#include "../Display/InfoDisplayRender.hpp"
#include "Menu.hpp"
#include "RowLayout.hpp"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {

void copyUnit(char dest[4], const char* src) {
    if (src == nullptr) {
        dest[0] = '\0';
        return;
    }
    size_t len = 0;
    while (len < 3 && src[len] != '\0') {
        dest[len] = src[len];
        len++;
    }
    // If we truncated mid-character in a multi-byte UTF-8 sequence, drop the
    // trailing incomplete code point. Strings of length <= 3 are kept verbatim
    // (preserving single-byte extended codes such as 0x80).
    if (src[len] != '\0' && (static_cast<uint8_t>(src[len]) & 0xC0) == 0x80) {
        while (len > 0 && (static_cast<uint8_t>(dest[len - 1]) & 0xC0) == 0x80) {
            len--;
        }
        if (len > 0 && (static_cast<uint8_t>(dest[len - 1]) & 0x80) != 0) {
            len--;
        }
    }
    dest[len] = '\0';
}

bool isDigitChar(char c) {
    return c >= '0' && c <= '9';
}

int digitWidth(long maxValue) {
    unsigned long v = (maxValue < 0)
        ? (static_cast<unsigned long>(-(maxValue + 1)) + 1UL)
        : static_cast<unsigned long>(maxValue);
    int digits = 1;
    while (v >= 10UL) {
        v /= 10UL;
        digits++;
    }
    return digits;
}

} // namespace

MultiIntegerMenuItem::MultiIntegerMenuItem(uint16_t id, const char* name, const Part* parts, uint8_t count)
    : MenuItem(id, name),
      _partCount(0),
      _activePart(0),
      _isEditing(false),
      _waitForSelectRelease(false),
      _pendingShortPress(false) {
    memset(_parts, 0, sizeof(_parts));
    memset(_partsBeforeEdit, 0, sizeof(_partsBeforeEdit));
    if (parts == nullptr || count == 0) {
        return;
    }
    if (count > MAX_PARTS) {
        count = MAX_PARTS;
    }
    _partCount = count;
    for (uint8_t i = 0; i < _partCount; i++) {
        Part& dst = _parts[i];
        const Part& src = parts[i];
        dst.isSign = src.isSign;
        dst.min = src.min;
        dst.max = src.max;
        if (!dst.isSign && dst.min > dst.max) {
            const long swap = dst.min;
            dst.min = dst.max;
            dst.max = swap;
        }
        dst.step = (src.step < 1) ? 1 : src.step;
        copyUnit(dst.unit, src.unit);
        dst.negative = false;
        dst.value = dst.isSign ? 0 : clampPart(i, 0);
    }
}

long MultiIntegerMenuItem::clampPart(uint8_t partIndex, long value) const {
    if (partIndex >= _partCount) return 0;
    const Part& p = _parts[partIndex];
    if (value < p.min) return p.min;
    if (value > p.max) return p.max;
    return value;
}

long MultiIntegerMenuItem::getPartValue(uint8_t index) const {
    const uint8_t offset = hasSignPart() ? 1 : 0;
    const uint8_t partIndex = offset + index;
    if (partIndex >= _partCount || _parts[partIndex].isSign) {
        return 0;
    }
    return _parts[partIndex].value;
}

bool MultiIntegerMenuItem::isNegative() const {
    return hasSignPart() ? _parts[0].negative : false;
}

void MultiIntegerMenuItem::setValueString(const char* valueStr) {
    if (valueStr == nullptr || _partCount == 0) return;

    const bool hasSign = hasSignPart();
    uint8_t partIndex = hasSign ? 1 : 0;
    bool firstNumeric = true;
    const char* p = valueStr;

    while (partIndex < _partCount) {
        const char* sep = strchr(p, '|');
        const size_t tokLen = (sep != nullptr) ? static_cast<size_t>(sep - p) : strlen(p);
        if (tokLen == 0) {
            break;
        }

        // Copy token to a small stack buffer for clean strtol boundary checking.
        if (tokLen >= 24) {
            break;
        }
        char tok[24];
        memcpy(tok, p, tokLen);
        tok[tokLen] = '\0';

        if (firstNumeric && hasSign) {
            bool neg = false;
            const char* numStart = tok;
            if (tok[0] == '-') {
                neg = true;
                numStart = tok + 1;
            } else if (tok[0] == '+') {
                numStart = tok + 1;
            }
            if (!isDigitChar(numStart[0])) {
                break;
            }
            char* end = nullptr;
            const long val = strtol(numStart, &end, 10);
            if (end == numStart || *end != '\0') {
                break;
            }
            _parts[0].negative = neg;
            _parts[partIndex].value = clampPart(partIndex, val);
        } else {
            const char* check = tok;
            if (check[0] == '-' || check[0] == '+') {
                check++;
            }
            if (!isDigitChar(check[0])) {
                break;
            }
            char* end = nullptr;
            const long val = strtol(tok, &end, 10);
            if (end == tok || *end != '\0') {
                break;
            }
            _parts[partIndex].value = clampPart(partIndex, val);
        }

        firstNumeric = false;
        partIndex++;
        if (sep == nullptr) {
            break;
        }
        p = sep + 1;
    }
}

void MultiIntegerMenuItem::getValueString(char* buffer, uint8_t bufferSize) {
    if (buffer == nullptr || bufferSize == 0) return;
    buffer[0] = '\0';

    const bool hasSign = hasSignPart();
    uint8_t start = hasSign ? 1 : 0;
    size_t pos = 0;

    for (uint8_t i = start; i < _partCount; i++) {
        if (_parts[i].isSign) continue;
        const bool isFirst = (i == start);
        int written = 0;
        if (isFirst && hasSign && _parts[0].negative) {
            written = snprintf(buffer + pos, bufferSize - pos, "-%ld", _parts[i].value);
        } else if (isFirst) {
            written = snprintf(buffer + pos, bufferSize - pos, "%ld", _parts[i].value);
        } else {
            written = snprintf(buffer + pos, bufferSize - pos, "|%ld", _parts[i].value);
        }
        if (written < 0) break;
        if (pos + static_cast<size_t>(written) >= bufferSize) {
            pos = bufferSize - 1;
            break;
        }
        pos += static_cast<size_t>(written);
    }
    buffer[pos] = '\0';
}

void MultiIntegerMenuItem::stepActivePart(int direction) {
    if (_activePart >= _partCount) return;
    Part& p = _parts[_activePart];
    if (p.isSign) {
        p.negative = !p.negative;
        return;
    }
    if (direction > 0) {
        p.value = (p.value > p.max - p.step) ? p.min : (p.value + p.step);
    } else {
        p.value = (p.value < p.min + p.step) ? p.max : (p.value - p.step);
    }
}

void MultiIntegerMenuItem::confirmEdit() {
    _isEditing = false;
    if (_menu != nullptr) {
        char payload[32];
        getValueString(payload, sizeof(payload));
        _menu->invokeMenuActivity(getId(), payload);
    }
}

InputResult MultiIntegerMenuItem::handleInput(InputDevice* input) {
    if (input == nullptr || _partCount == 0) return CONFIRMED;

    if (!_isEditing) {
        if (input->isSelectPressed()) {
            _isEditing = true;
            _activePart = 0;
            memcpy(_partsBeforeEdit, _parts, sizeof(_parts));
            _waitForSelectRelease = true;
            _pendingShortPress = false;
        }
        return CONSUMED;
    }

    if (input->isUpPressed()) {
        stepActivePart(+1);
        return CONSUMED;
    }
    if (input->isDownPressed()) {
        stepActivePart(-1);
        return CONSUMED;
    }

    if (input->isSelectPressed()) {
        if (_waitForSelectRelease) {
            return CONSUMED;  // Still the press that entered edit mode
        }
        if (input->getSelectPressDuration() >= LONG_PRESS_THRESHOLD_MS) {
            // Held long enough: cancel, restoring every part from before editing.
            _pendingShortPress = false;
            memcpy(_parts, _partsBeforeEdit, sizeof(_parts));
            _isEditing = false;
            return CANCELLED;
        }
        _pendingShortPress = true;
    } else {
        _waitForSelectRelease = false;
        if (_pendingShortPress) {
            _pendingShortPress = false;
            if (_activePart + 1 < _partCount) {
                _activePart++;
                return CONSUMED;
            }
            confirmEdit();
            return CONFIRMED;
        }
    }
    return CONSUMED;
}

void MultiIntegerMenuItem::formatPartValue(uint8_t partIndex, char* buffer, size_t bufferSize) const {
    if (buffer == nullptr || bufferSize == 0) return;
    if (partIndex >= _partCount) {
        buffer[0] = '\0';
        return;
    }
    const Part& p = _parts[partIndex];
    if (p.isSign) {
        snprintf(buffer, bufferSize, "%c", p.negative ? '-' : '+');
        return;
    }
    snprintf(buffer, bufferSize, "%0*ld", digitWidth(p.max), p.value);
}

void MultiIntegerMenuItem::getDisplayString(char* buffer, size_t bufferSize) const {
    if (buffer == nullptr || bufferSize == 0) return;
    buffer[0] = '\0';
    size_t pos = 0;
    for (uint8_t i = 0; i < _partCount; i++) {
        char partBuf[20];
        formatPartValue(i, partBuf, sizeof(partBuf));
        const int written = snprintf(buffer + pos, bufferSize - pos, "%s%s",
                                     partBuf, _parts[i].isSign ? "" : _parts[i].unit);
        if (written < 0) break;
        if (pos + static_cast<size_t>(written) >= bufferSize) {
            pos = bufferSize - 1;
            break;
        }
        pos += static_cast<size_t>(written);
    }
    buffer[pos] = '\0';
}

void MultiIntegerMenuItem::render(InfoDisplayRender* display, uint8_t x, uint8_t y, bool inverse, int width) {
    if (display == nullptr) return;
    const uint8_t rowHeight = 9;
    const int valueRight = rowValueRight(x, width);

    char value[48];
    getDisplayString(value, sizeof(value));
    int valueX = rightAlignedStart(display, valueRight, value);
    if (valueX < x + 1) {
        valueX = x + 1;
    }

    // The name, with '>' marking edit mode. Shortened at its end if it would
    // run into the value (one blank column is kept between them).
    char label[68];
    snprintf(label, sizeof(label), "%s%s", _isEditing ? ">" : "", name);
    const int labelMaxWidth = valueX - 6 - (x + 1);
    int labelLen = static_cast<int>(strlen(label));
    while (labelLen > 0 && static_cast<int>(display->getStringWidth(label)) > labelMaxWidth) {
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

    if (_isEditing && _activePart < _partCount) {
        char prefix[48];
        prefix[0] = '\0';
        size_t pos = 0;
        for (uint8_t i = 0; i < _activePart; i++) {
            char partBuf[20];
            formatPartValue(i, partBuf, sizeof(partBuf));
            const int written = snprintf(prefix + pos, sizeof(prefix) - pos, "%s%s",
                                         partBuf, _parts[i].isSign ? "" : _parts[i].unit);
            if (written < 0) break;
            if (pos + static_cast<size_t>(written) >= sizeof(prefix)) {
                pos = sizeof(prefix) - 1;
                break;
            }
            pos += static_cast<size_t>(written);
        }
        prefix[pos] = '\0';

        char partText[20];
        formatPartValue(_activePart, partText, sizeof(partText));

        const int glyphX = valueX + static_cast<int>(display->getStringWidth(prefix));
        const int partW = static_cast<int>(display->getStringWidth(partText));
        if (glyphX >= 0 && glyphX < 128 && partW > 0) {
            const int boxX = (glyphX > 0) ? (glyphX - 1) : 0;
            const int boxW = partW + 1;

            if (inverse) {
                // Highlighted row (white bar): dark box with white text on active part.
                display->getDisplayDevice()->setColor(BLACK);
                display->getDisplayDevice()->fillRect(boxX, y, boxW, rowHeight);
                display->getDisplayDevice()->setColor(WHITE);
                display->drawString(glyphX, y + 1, partText);
            } else {
                // Normal row (black background): white box with black text on active part.
                display->getDisplayDevice()->setColor(WHITE);
                display->getDisplayDevice()->fillRect(boxX, y, boxW, rowHeight);
                display->getDisplayDevice()->setColor(BLACK);
                display->drawString(glyphX, y + 1, partText);
                display->getDisplayDevice()->setColor(WHITE);
            }
        }
    }
}
