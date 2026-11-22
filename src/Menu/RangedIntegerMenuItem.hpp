#ifndef RANGEDINTEGERMENUITEM_HPP
#define RANGEDINTEGERMENUITEM_HPP

#include "MenuItem.hpp"

/**
 * Menu item for a whole-number value with a fixed range.
 *
 * Unlike NumericMenuItem there is no per-digit cursor: UP adds one to the
 * whole number, DOWN subtracts one, wrapping around at the limits (UP past
 * max continues at min, DOWN past min at max).
 *
 * Not editing: name left-aligned, value right-aligned.
 * Editing (SELECT enters, '>' shown before the name): UP +1, DOWN -1
 * (wrapping). A short SELECT click confirms and invokes the Menu callback
 * with "id|value"; a long SELECT press (>= LONG_PRESS_THRESHOLD_MS)
 * cancels and restores the value from before editing.
 *
 * The initial value is 0, clamped into the range; use setValueString to
 * set another one.
 */
class RangedIntegerMenuItem : public MenuItem {
public:
    /**
     * @param id Globally unique menu item id (caller ensures uniqueness)
     * @param name Display name
     * @param minValue Smallest allowed value
     * @param maxValue Largest allowed value (swapped with minValue if smaller)
     */
    RangedIntegerMenuItem(uint16_t id, const char* name, long minValue, long maxValue);

    void render(InfoDisplayRender* display, uint8_t x, uint8_t y, bool inverse, int width) override;
    InputResult handleInput(InputDevice* input) override;
    void getValueString(char* buffer, uint8_t bufferSize) override;
    void setValueString(const char* valueStr) override;

    long getValue() const { return _value; }

private:
    long clampToRange(long value) const;
    void confirmEdit();

    long _minValue;
    long _maxValue;
    long _value;
    long _valueBeforeEdit;    // Value to fall back to when the edit is cancelled
    bool _isEditing;
    bool _waitForSelectRelease;  // True after entering edit mode until SELECT is released
    bool _pendingShortPress;     // SELECT pressed; confirm when released before the long-press threshold
};

#endif // RANGEDINTEGERMENUITEM_HPP
