#ifndef STRINGMENUITEM_HPP
#define STRINGMENUITEM_HPP

#include "MenuItem.hpp"
#include "InputDevice.hpp"

/**
 * Menu item for editing string values character-by-character (left to right).
 *
 * Normal mode: display value. SELECT enters edit mode at leftmost character.
 * Edit mode: UP/DOWN cycle ASCII 32-127 (wrap SPACE<->DEL); optional case-insensitive (uppercase only).
 * Short SELECT moves cursor right (wrap to leftmost); long SELECT (750ms) confirms and invokes Menu callback.
 * Max 16 characters; buffer is 17 bytes (16 + null).
 */
class StringMenuItem : public MenuItem {
private:
    static const uint8_t STRING_BUFFER_SIZE = 17;  // 16 chars + null

    char _buffer[STRING_BUFFER_SIZE]; // Local value (owned)
    bool _caseInsensitive;            // If true, only uppercase letters (a-z -> A-Z)
    char _editBuffer[STRING_BUFFER_SIZE];
    uint8_t _cursorPos;               // Index of character being edited (0 = leftmost)
    bool _isEditing;
    bool _pendingShortPress;          // True while SELECT held < 750ms, move cursor on release
    uint32_t _editModeEnterTime;      // millis() when edit mode entered; ignore short-press for 400ms

    uint8_t getEditBufferLen() const;
    void cycleCharForward(uint8_t pos);
    void cycleCharBackward(uint8_t pos);
    void moveCursorRight();

public:
    /**
     * Constructor
     *
     * @param id Globally unique menu item id (caller ensures uniqueness)
     * @param name Display name
     * @param caseInsensitive True to restrict to uppercase only (a-z converted to A-Z)
     *
     * Pre-condition: name != nullptr
     * Post-condition: StringMenuItem ready for use; _menu set by Menu::Menu(); use setValue/setValueString for initial value
     */
    StringMenuItem(uint16_t id, const char* name, bool caseInsensitive = false);

    void render(InfoDisplayRender* display, uint8_t x, uint8_t y, bool inverse, int width) override;
    InputResult handleInput(InputDevice* input) override;
    void getValueString(char* buffer, uint8_t bufferSize) override;
    void setValueString(const char* valueStr) override;

    /**
     * Set value from string (copy up to 16 chars, null-terminate).
     * Call when not in edit mode.
     */
    void setValue(const char* value);

private:
    void enterEditMode();
    void confirmEdit();
};

#endif // STRINGMENUITEM_HPP
