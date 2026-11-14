#ifndef MENUNAVIGATOR_HPP
#define MENUNAVIGATOR_HPP

#include <Arduino.h>
#include "Menu.hpp"
#include "MenuItem.hpp"
#include "InputDevice.hpp"

class InfoDisplayRender;  // Forward declaration

/**
 * Manages navigation state, scrolling, and input routing for menu system
 * 
 * Handles: navigation (UP/DOWN), selection (SELECT), scrolling, edit mode routing
 */
class MenuNavigator {
private:
    Menu* _currentMenu;          // Current active menu
    uint8_t _selectedIndex;      // Currently highlighted item (0-based)
    uint8_t _scrollOffset;       // First visible item index (for scrolling)
    InputDevice* _inputDevice;         // Input device reference
    InfoDisplayRender* _display; // Display reference
    
    // Edit mode tracking
    bool _isInEditMode;          // True if currently editing a menu item
    bool _isActive;              // True if menu is active
    MenuItem* _activeItem;       // Item being edited (if isInEditMode)
    
    // Long-press detection
    uint32_t _selectPressStart;  // millis() when SELECT first pressed
    bool _selectWasPressed;      // Previous frame SELECT state
    
    // Display constants
    static const uint8_t ITEMS_PER_SCREEN = 5;  
    static const uint8_t ITEM_SPACING = 9;       // Vertical pixels between items
    static const uint8_t DISPLAY_WIDTH = 128;    // Display width in pixels
    static const uint8_t DISPLAY_HEIGHT = 64;    // Display height in pixels
    
public:
    /**
     * Constructor
     * 
     * @param rootMenu Initial menu to display
     * @param input Input device for navigation
     * @param display Display for rendering
     * 
     * Pre-condition: All parameters != nullptr
     * Post-condition: Navigator initialized, ready for use
     */
    MenuNavigator(Menu* rootMenu, InputDevice* input, InfoDisplayRender* display);
    
    /**
     * Main update method - call every loop iteration
     * 
     * Processes input, updates state, handles navigation and edit mode
     * 
     * @return true if display needs refresh, false otherwise
     * 
     * Pre-condition: input->update() already called this frame
     * Post-condition: Navigator state updated based on input
     * Call frequency: Every main loop iteration (≥100Hz)
     * Performance: Must complete in <1ms
     */
     bool update();
     void realTimeUpdate();
    
    /**
     * Render current menu state to display
     * 
     * Draws menu title, visible items, highlights selected item
     * 
     * Pre-condition: display != nullptr
     * Post-condition: Current menu rendered to display
     * Call frequency: When update() returns true (~30-60Hz typical)
     * Performance: Must complete in <15ms for 7-item menu
     */
    void render();
    
    /**
     * Navigate to previous menu item (UP)
     * 
     * Moves selection up, wraps to bottom if at top
     * Adjusts scrollOffset if needed to keep selection visible
     * 
     * Pre-condition: None
     * Post-condition: selectedIndex decremented (with wraparound)
     */
    void navigateUp();
    
    /**
     * Navigate to next menu item (DOWN)
     * 
     * Moves selection down, wraps to top if at bottom
     * Adjusts scrollOffset if needed to keep selection visible
     * 
     * Pre-condition: None
     * Post-condition: selectedIndex incremented (with wraparound)
     */
    void navigateDown();
    
    /**
     * Handle SELECT button press
     * 
     * For ActionMenuItem: execute callback
     * For editable items: enter edit mode
     * For SubmenuItem: navigate to child menu
     * 
     * Pre-condition: None
     * Post-condition: Action executed or edit mode entered
     */
    void select();
    
    /**
     * Return to parent menu (if in submenu)
     * 
     * Pre-condition: currentMenu->isSubmenu() == true
     * Post-condition: currentMenu = parent menu
     */
    void returnToParent();
    
    /**
     * Get current menu
     * 
     * @return Current menu pointer
     */
    Menu* getCurrentMenu() const { return _currentMenu; }
    
    /**
     * Check if currently in edit mode
     * 
     * @return true if editing a menu item, false otherwise
     */
    bool isEditing() const { return _isInEditMode; }
    
    /**
     * Check if menu is active
     * 
     * @return true if menu is active, false otherwise
     */
    bool isActive() const { return _isActive; }
    void setActive(bool active) { _isActive = active; }
    
private:
    /**
     * Adjust scroll offset to keep selected item visible
     * 
     * Called after navigation to ensure selectedIndex is in view
     */
    void adjustScrollOffset();
    
    /**
     * Check if long-press SELECT has been held long enough
     * 
     * @return true if SELECT held for >= LONG_PRESS_THRESHOLD_MS
     */
    bool isLongPress() const;
};

#endif // MENUNAVIGATOR_HPP
