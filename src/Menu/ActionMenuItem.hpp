#ifndef ACTIONMENUITEM_HPP
#define ACTIONMENUITEM_HPP

#include "MenuItem.hpp"

/**
 * Menu item that, when selected, causes the Menu callback to be invoked with this item's id.
 */
class ActionMenuItem : public MenuItem {
public:
    /**
     * Constructor
     *
     * @param id Globally unique menu item id (caller ensures uniqueness)
     * @param name Display name
     *
     * Pre-condition: name != nullptr
     * Post-condition: ActionMenuItem ready for use; _menu set by Menu::Menu()
     */
    ActionMenuItem(uint16_t id, const char* name);
    
    /**
     * Render this action item
     * 
     * Displays name only (no value text)
     * 
     * @param display Display interface
     * @param x X coordinate
     * @param y Y coordinate
     * @param inverse True to highlight
     */
    void render(InfoDisplayRender* display, uint8_t x, uint8_t y, bool inverse, int width) override;
    
    /**
     * Handle SELECT press - execute callback
     * 
     * @param input Input device
     * @return CONFIRMED (callback executed)
     */
    InputResult handleInput(InputDevice* input) override;
    
    /**
     * Get value string (empty for action items)
     * 
     * @param buffer Output buffer
     * @param bufferSize Buffer size
     */
    void getValueString(char* buffer, uint8_t bufferSize) override;
};

#endif // ACTIONMENUITEM_HPP
