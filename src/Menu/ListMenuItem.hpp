#ifndef LISTMENUITEM_HPP
#define LISTMENUITEM_HPP

#include "MenuItem.hpp"

/**
 * Menu item that allows selection from a predefined list of options.
 *
 * Displays name left-aligned and current option right-aligned.
 * SELECT enters selection mode; UP/DOWN cycle options; short-press SELECT confirms.
 * On confirm, invokes Menu callback with this item's id (Phase 10).
 */
class ListMenuItem : public MenuItem {
private:
    const char* const* _options;   // Array of option strings (must outlive this item)
    uint8_t _optionCount;         // Number of options
    uint8_t _selectedIndex;       // Local selected index (0 .. optionCount-1)
    bool _inSelectionMode;        // True while user is cycling options
    uint8_t _tempIndex;            // Temporary selection while in selection mode
    bool _waitForSelectRelease;   // True after entering selection mode until SELECT is released (avoids confirming on same press)

public:
    /**
     * Constructor
     *
     * @param id Globally unique menu item id (caller ensures uniqueness)
     * @param name Display name
     * @param options Array of option strings (each null-terminated)
     * @param optionCount Number of options in array
     *
     * Pre-condition: name != nullptr, options != nullptr, optionCount > 0
     * Post-condition: ListMenuItem ready for use; _menu set by Menu::Menu(); use setValueString for initial selection
     */
    ListMenuItem(uint16_t id, const char* name, const char* const* options, uint8_t optionCount);

    void render(InfoDisplayRender* display, uint8_t x, uint8_t y, bool inverse, int width) override;
    InputResult handleInput(InputDevice* input) override;
    void getValueString(char* buffer, uint8_t bufferSize) override;
    void setValueString(const char* valueStr) override;

private:
    void enterSelectionMode();
};

#endif // LISTMENUITEM_HPP
