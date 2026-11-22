#ifndef LISTMENUITEM_HPP
#define LISTMENUITEM_HPP

#include "MenuItem.hpp"

/**
 * Index of the option shown on the first row of a scrolling list window.
 *
 * Keeps the selected option on the middle row while the list scrolls, until
 * the first or last option is pinned to the top/bottom row - after which
 * the selection marker itself walks towards that edge. With 5 rows the
 * marker moves down over rows 0-2, the list scrolls while the marker stays
 * on row 2, and once the last option is on the last row the marker moves on
 * down to row 4 (symmetric when moving up).
 *
 * @param selected Index of the selected option
 * @param count Total number of options
 * @param rows Number of visible rows
 * @return Index of the option to draw on the first row
 */
inline uint8_t listWindowTop(uint8_t selected, uint8_t count, uint8_t rows) {
    if (count <= rows || rows == 0) {
        return 0;
    }
    const int middle = rows / 2;
    int top = (int) selected - middle;
    if (top < 0) {
        top = 0;
    }
    const int maxTop = (int) count - (int) rows;
    if (top > maxTop) {
        top = maxTop;
    }
    return (uint8_t) top;
}

/**
 * Menu item that allows selection from a predefined list of options.
 *
 * Not editing: displays name left-aligned and current option right-aligned.
 * While selecting, takes over the menu's content area with one option per
 * line (indented one space, '>' marking the selection) and scroll-while-
 * centered behaviour (see listWindowTop). UP/DOWN move the selection and
 * wrap around at the ends: wrapping down to the first option shows the top
 * of the list with the marker on the first line; wrapping up to the last
 * option shows the bottom of the list with the marker on the last line.
 * A short SELECT click confirms the highlighted option and invokes the
 * Menu callback with this item's id; a long SELECT press
 * (>= LONG_PRESS_THRESHOLD_MS) cancels without changing the value.
 */
class ListMenuItem : public MenuItem {
private:
    const char* const* _options;   // Array of option strings (must outlive this item)
    uint8_t _optionCount;         // Number of options
    uint8_t _selectedIndex;       // Local selected index (0 .. optionCount-1)
    bool _inSelectionMode;        // True while user is choosing an option
    uint8_t _tempIndex;            // Highlighted index while in selection mode
    bool _waitForSelectRelease;   // True after entering selection mode until SELECT is released (avoids acting on same press)
    bool _pendingShortPress;      // SELECT pressed; confirm when released before the long-press threshold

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
    bool renderExclusive(InfoDisplayRender* display, uint8_t x, uint8_t contentY, uint8_t rows) override;
    InputResult handleInput(InputDevice* input) override;
    void getValueString(char* buffer, uint8_t bufferSize) override;
    void setValueString(const char* valueStr) override;

private:
    void enterSelectionMode();
    void confirmSelection();
};

#endif // LISTMENUITEM_HPP
