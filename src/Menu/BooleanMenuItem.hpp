#ifndef BOOLEANMENUITEM_HPP
#define BOOLEANMENUITEM_HPP

#include "MenuItem.hpp"

/**
 * Menu item that toggles a boolean value (ON/OFF)
 *
 * Displays name left and "ON"/"OFF" right. On SELECT, toggles the value and returns CONFIRMED.
 */
class BooleanMenuItem : public MenuItem {
private:
    bool _value;                // Local value (no external pointer)

public:
    /**
     * Constructor
     *
     * @param id Globally unique menu item id (caller ensures uniqueness)
     * @param name Display name
     *
     * Pre-condition: name != nullptr
     * Post-condition: BooleanMenuItem ready for use; _menu set by Menu::Menu(); value can be set via setValueString
     */
    BooleanMenuItem(uint16_t id, const char* name);

    void setValueString(const char* valueStr) override;

    /**
     * Render this boolean item
     *
     * Displays name left-aligned, "ON" or "OFF" right-aligned
     *
     * @param display Display interface
     * @param x X coordinate
     * @param y Y coordinate
     * @param inverse True to highlight
     * @param width Display width for right-aligning value
     */
    void render(InfoDisplayRender* display, uint8_t x, uint8_t y, bool inverse, int width) override;

    /**
     * Handle SELECT press - toggle value
     *
     * @param input Input device
     * @return CONFIRMED (value toggled)
     */
    InputResult handleInput(InputDevice* input) override;

    virtual void getValueString(char* buffer, uint8_t bufferSize) override;
};

#endif // BOOLEANMENUITEM_HPP
