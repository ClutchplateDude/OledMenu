#ifndef MENU_HPP
#define MENU_HPP

#include <Arduino.h>
#include "MenuItem.hpp"

/** Callback type: invoked with payload "id|value" when item is selected, toggled, or edit/list confirmed. Only root menu registers this. */
typedef void (*OnMenuActivityFn)(const char* payload);

/**
 * Container for a collection of menu items at one hierarchical level
 *
 * Represents one menu screen with N items. Only the root menu (parent==nullptr) registers the callback.
 * Callback is invoked with payload "id|value" on Action select, Boolean toggle, and confirm (edit/list);
 * not invoked on Submenu open or BACK/RETURN. When an item in a submenu triggers, the root menu's callback is invoked.
 */
class Menu {
private:
    static const uint8_t PAYLOAD_BUFFER_SIZE = 32;  // "id|value" e.g. "65535|123.45" or "1|ON"

    MenuItem** items;           // Static array of MenuItem pointers
    uint8_t itemCount;          // Number of items in array
    Menu* parent;               // Parent menu (null for root menu)
    const char* title;          // Optional title for this menu level
    int _width;
    OnMenuActivityFn _onMenuActivity;   // Single callback: void (payload); only root should have this set
    mutable char _payloadBuffer[PAYLOAD_BUFFER_SIZE];  // Built by invokeMenuActivity; lifetime: until next call

public:
    /**
     * Constructor
     *
     * @param items Array of MenuItem pointers (must outlive Menu)
     * @param itemCount Number of items in array
     * @param parent Parent menu pointer (nullptr for root menu)
     * @param title Optional title string (nullptr if no title)
     *
     * Pre-condition: items != nullptr, itemCount > 0
     * Post-condition: Menu initialized; each item's setMenu(this) called
     */
    Menu(MenuItem** items, uint8_t itemCount, Menu* parent = nullptr, const char* title = nullptr, int width = 128);

    /**
     * Set the single callback invoked with payload "id|value" (Action select, Boolean toggle, confirm edit/list).
     * Only the root menu should have this set; submenus forward to root.
     * Call with nullptr to clear.
     */
    void setOnMenuActivity(OnMenuActivityFn fn) { _onMenuActivity = fn; }

    /**
     * Invoke the root menu's callback with payload "id|value". If this menu has a parent, forwards to parent;
     * otherwise builds payload into internal buffer and calls callback. Payload pointer is valid only until next invoke.
     */
    void invokeMenuActivity(uint16_t itemId, const char* valueStr) const;

    /**
     * Find menu item by id in this menu and all descendants; call setValueString(valueStr) on it.
     * Typically called on root menu only. No-op if item not found.
     * @return true if item was found and setValueString was called
     */
    bool setItemValueById(uint16_t id, const char* valueStr);
    
    /**
     * Get menu item by index
     * 
     * @param index Item index (0-based)
     * @return Pointer to MenuItem at index, or nullptr if out of range
     */
    MenuItem* getItem(uint8_t index) const;
    
    /**
     * Get total number of items in this menu
     * 
     * @return Item count
     */
    uint8_t getItemCount() const { return itemCount; }
    
    /**
     * Get parent menu
     *
     * @return Parent menu pointer, or nullptr if this is root menu
     */
    Menu* getParent() const { return parent; }

    /**
     * Set parent menu (for submenus created before parent exists)
     *
     * @param p Parent menu pointer
     */
    void setParent(Menu* p) { parent = p; }
    
    /**
     * Get menu title
     * 
     * @return Title string, or nullptr if no title
     */
    const char* getTitle() const { return title; }
    
    /**
     * Get menu width
     * 
     * @return Width in pixels
     */
    int getWidth() const { return _width; }

    /**
     * Set menu width
     * 
     * @param width Width in pixels
     */
    void setWidth(int width) { _width = width; }
    /**
     * Check if this is a submenu (has parent)
     * 
     * @return true if this menu has a parent, false if root
     */
    bool isSubmenu() const { return parent != nullptr; }
};

#endif // MENU_HPP
