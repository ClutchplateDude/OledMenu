#ifndef MULTIINTEGERMENUITEM_HPP
#define MULTIINTEGERMENUITEM_HPP

#include "MenuItem.hpp"
#include <stddef.h>
#include <stdint.h>

/**
 * Menu item for 1-4 grouped integer parts with unit suffixes on one row
 * (e.g. RA "12h34m56s", DEC "-76°30'00\"", Date "11/30/26").
 *
 * An optional sign part (first part only, isSign == true) stores +/- and
 * merges its sign into the first numeric token of the '|'-separated payload
 * ("-76|30|0").
 */
class MultiIntegerMenuItem : public MenuItem {
public:
    static const uint8_t MAX_PARTS = 4;

    struct Part {
        bool isSign;
        long min;
        long max;
        long step;
        char unit[4];
        bool negative;
        long value;
    };

    MultiIntegerMenuItem(uint16_t id, const char* name, const Part* parts, uint8_t count);

    void render(InfoDisplayRender* display, uint8_t x, uint8_t y, bool inverse, int width) override;
    InputResult handleInput(InputDevice* input) override;
    void getValueString(char* buffer, uint8_t bufferSize) override;
    void setValueString(const char* valueStr) override;
    void getDisplayString(char* buffer, size_t bufferSize) const;

    uint8_t getPartCount() const { return _partCount; }
    long getPartValue(uint8_t index) const;
    bool isNegative() const;

private:
    bool hasSignPart() const { return _partCount > 0 && _parts[0].isSign; }
    long clampPart(uint8_t partIndex, long value) const;
    void formatPartValue(uint8_t partIndex, char* buffer, size_t bufferSize) const;
    void stepActivePart(int direction);
    void confirmEdit();

    Part _parts[MAX_PARTS];
    Part _partsBeforeEdit[MAX_PARTS];
    uint8_t _partCount;
    uint8_t _activePart;
    bool _isEditing;
    bool _waitForSelectRelease;
    bool _pendingShortPress;
};

#endif // MULTIINTEGERMENUITEM_HPP
