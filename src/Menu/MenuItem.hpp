#ifndef MENUITEM_HPP
#define MENUITEM_HPP

#include <Arduino.h>
#include "InputDevice.hpp"

class InfoDisplayRender;  // Forward declaration
class Menu;               // Forward declaration (for SubmenuItem::getChildMenu)

// Result codes from handleInput()
enum InputResult {
    CONSUMED,       // Input processed, stay in current mode
    CONFIRMED,      // Action confirmed, exit edit mode
    CANCELLED       // Action cancelled, exit edit mode
};

/**
 * Abstract base class for all menu items
 *
 * Provides polymorphic interface for rendering, input handling.
 * All derived classes must implement pure virtual methods.
 *
 * Memory (approximate per instance on ESP32, excluding name string):
 *   MenuItem base: ~16 bytes (id, name ptr, _menu, vtable)
 *   ActionMenuItem: +0
 *   BooleanMenuItem: +4 (value ptr)
 *   NumericMenuItem: +~30 (edit buffer, cursor state)
 *   StringMenuItem: +~25 (edit buffer 17, cursor state)
 *   ListMenuItem: +~12 (options ptr, counts, temp index)
 *   SubmenuItem: +4 (child menu ptr)
 * A typical 7-item mixed menu is well under 500 bytes of heap for item objects.
 */
class MenuItem {
protected:
    const uint16_t id;          // Globally unique id (caller ensures uniqueness)
    const char* name;           // Display name (max ~12 chars for readability)
    Menu* _menu;                // Pointer to containing Menu; set at construction by Menu, not reassigned

public:
    /**
     * Constructor
     *
     * @param id Globally unique menu item id (caller ensures uniqueness)
     * @param name Display name (null-terminated string, must outlive MenuItem)
     *
     * Pre-condition: name != nullptr
     * Post-condition: MenuItem initialized; _menu is set by Menu::Menu() after construction
     */
    MenuItem(uint16_t id, const char* name);
    
    virtual ~MenuItem() {}
    
    /**
     * Render this menu item on display
     * 
     * @param display Display interface to draw on
     * @param x X coordinate (pixels, left edge)
     * @param y Y coordinate (pixels, top edge)
     * @param inverse True to render highlighted (inverse video)
     * 
     * Pre-condition: display != nullptr
     * Post-condition: Item drawn at (x,y), name left-aligned, value right-aligned
     * Call frequency: Every display refresh cycle (~30-60Hz)
     * Performance: Must complete in <2ms
     */
    virtual void render(InfoDisplayRender* display, uint8_t x, uint8_t y, bool inverse, int width) = 0;
    
    /**
     * Handle input when this item is active
     * 
     * @param input Input device to read from
     * @return CONSUMED (stay in edit mode), CONFIRMED (exit, save), CANCELLED (exit, discard)
     * 
     * Pre-condition: input != nullptr, input->update() already called this frame
     * Post-condition: Input processed, internal state updated
     * Call frequency: Every loop iteration while item active
     * Performance: Must complete in <1ms
     */
    virtual InputResult handleInput(InputDevice* input) = 0;
    
    /**
     * Get string representation of current value
     * 
     * @param buffer Output buffer (must be >= 17 bytes)
     * @param bufferSize Size of buffer
     * 
     * Pre-condition: buffer != nullptr, bufferSize >= 17
     * Post-condition: buffer contains null-terminated value string
     * 
     * Example outputs: "ON", "123", "Motor", ">"
     */
    virtual void getValueString(char* buffer, uint8_t bufferSize) = 0;

    /**
     * Set local value from string (used by root menu setItemValueById).
     * Default: no-op. Editable types (Boolean, Numeric, String, List) override; Action/Submenu/Label use no-op.
     */
    virtual void setValueString(const char* valueStr);

    /**
     * Get child menu (for SubmenuItem only)
     *
     * @return Child menu pointer, or nullptr for non-submenu items
     */
    virtual Menu* getChildMenu() const { return nullptr; }

    /**
     * Set containing Menu (called by Menu constructor; do not call elsewhere)
     */
    void setMenu(Menu* menu) { _menu = menu; }

    // Accessors
    uint16_t getId() const { return id; }
    Menu* getMenu() const { return _menu; }
    const char* getName() const { return name; }
};

#endif // MENUITEM_HPP
