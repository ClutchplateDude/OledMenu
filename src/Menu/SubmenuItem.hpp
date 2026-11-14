#ifndef SUBMENUITEM_HPP
#define SUBMENUITEM_HPP

#include "MenuItem.hpp"
#include "Menu.hpp"

/**
 * Menu item that navigates to a child menu when selected
 *
 * Displays name with ">" on the right. On SELECT, the navigator switches to the child menu.
 */
class SubmenuItem : public MenuItem {
private:
    Menu* _childMenu;           // Child menu to navigate to

public:
    /**
     * Constructor
     *
     * @param id Globally unique menu item id (caller ensures uniqueness)
     * @param name Display name
     * @param childMenu Child menu to open on SELECT (must outlive this item)
     *
     * Pre-condition: name != nullptr, childMenu != nullptr
     * Post-condition: SubmenuItem ready for use; _menu set by Menu::Menu().
     * Note: Submenu open does NOT invoke Menu callback (spec).
     */
    SubmenuItem(uint16_t id, const char* name, Menu* childMenu);

    /**
     * Render this submenu item
     *
     * Displays name with ">" on the right edge
     *
     * @param display Display interface
     * @param x X coordinate
     * @param y Y coordinate
     * @param inverse True to highlight
     * @param width Display width for right-aligning ">"
     */
    void render(InfoDisplayRender* display, uint8_t x, uint8_t y, bool inverse, int width) override;

    /**
     * Handle SELECT press - signal navigator to enter child menu
     *
     * @param input Input device
     * @return CONFIRMED (navigator will switch to child menu)
     */
    InputResult handleInput(InputDevice* input) override;

    /**
     * Get value string (">" for submenu items)
     *
     * @param buffer Output buffer
     * @param bufferSize Buffer size
     */
    void getValueString(char* buffer, uint8_t bufferSize) override;
    void setValueString(const char* valueStr) override;  // No-op for submenu

    /**
     * Get child menu pointer
     *
     * @return Child menu to navigate to
     */
    Menu* getChildMenu() const override { return _childMenu; }
};

#endif // SUBMENUITEM_HPP
