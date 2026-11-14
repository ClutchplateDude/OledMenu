#ifndef NUMERICMENUITEM_HPP
#define NUMERICMENUITEM_HPP

#include "MenuItem.hpp"
#include "InputDevice.hpp"

/**
 * Menu item for editing int16 or float values digit-by-digit.
 *
 * Normal mode: display value. SELECT enters edit mode.
 * Edit mode: UP/DOWN change digit (0-9 wrap), short SELECT move cursor left (wrap right),
 * long SELECT (750ms) confirm and exit.
 */
class NumericMenuItem : public MenuItem {
public:
    enum class NumericType { INT16, FLOAT };

private:
    static const uint8_t EDIT_BUFFER_SIZE = 8;
    static const uint8_t MAX_DECIMAL_PLACES = 2;  // for float

    NumericType _type;
    int16_t _valueInt;                  // Local value when INT16
    float _valueFloat;                  // Local value when FLOAT
    char _editBuffer[EDIT_BUFFER_SIZE];
    uint8_t _cursorPos;                 // index of digit being edited (0 = leftmost)
    bool _isEditing;
    bool _pendingShortPress;             // true while SELECT held < 750ms, move cursor on release
    uint32_t _editModeEnterTime;         // millis() when edit mode entered; ignore short-press for 400ms
    uint8_t _decimalPlaces;             // for float: digits after decimal

public:
    NumericMenuItem(uint16_t id, const char* name);  // int16_t mode
    NumericMenuItem(uint16_t id, const char* name, uint8_t decimalPlaces);  // float mode

    void render(InfoDisplayRender* display, uint8_t x, uint8_t y, bool inverse, int width) override;
    InputResult handleInput(InputDevice* input) override;
    void getValueString(char* buffer, uint8_t bufferSize) override;
    void setValueString(const char* valueStr) override;

    bool isEditing() const { return _isEditing; }
    NumericType getNumericType() const { return _type; }

private:
    void enterEditMode();
    void confirmEdit();
    void incrementDigitAt(uint8_t pos);
    void decrementDigitAt(uint8_t pos);
    void moveCursorLeft();
    uint8_t getEditBufferLen() const;
    static void formatFloat(float value, char* buffer, uint8_t bufferSize, uint8_t decimalPlaces);
};

#endif // NUMERICMENUITEM_HPP
