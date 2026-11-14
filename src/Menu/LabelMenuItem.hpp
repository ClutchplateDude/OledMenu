#ifndef LABELMENUITEM_HPP
#define LABELMENUITEM_HPP

#include "MenuItem.hpp"

/**
 * Menu item that displays read-only text (e.g. version, copyright).
 * Participates in UP/DOWN navigation but does not invoke the callback when selected.
 */
class LabelMenuItem : public MenuItem {
public:
    /**
     * Constructor
     *
     * @param id Globally unique menu item id (caller ensures uniqueness)
     * @param labelText Text to display (stored as name in base; must outlive this item)
     *
     * Pre-condition: labelText != nullptr
     * Post-condition: LabelMenuItem ready for use; _menu set by Menu::Menu()
     */
    LabelMenuItem(uint16_t id, const char* labelText);

    /**
     * Render this label item (display text only; no value column, no ">")
     */
    void render(InfoDisplayRender* display, uint8_t x, uint8_t y, bool inverse, int width) override;

    /**
     * Handle SELECT - no callback. Returns CONFIRMED so navigator stays in navigation mode (avoids entering edit mode).
     */
    InputResult handleInput(InputDevice* input) override;

    /**
     * Get value string (empty for label items)
     */
    void getValueString(char* buffer, uint8_t bufferSize) override;

    /**
     * No-op; optionally could update displayed text in a future implementation
     */
    void setValueString(const char* valueStr) override;
};

#endif // LABELMENUITEM_HPP
