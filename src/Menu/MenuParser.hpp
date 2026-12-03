#ifndef MENUPARSER_HPP
#define MENUPARSER_HPP

#include <Arduino.h>
#include "Menu.hpp"
#include "MultiIntegerMenuItem.hpp"

/**
 * Builder interface for constructing a menu tree from parsed lines.
 * Parser calls these methods in order; implementation allocates and wires Menu/MenuItem.
 * Allocation strategy: implementation-defined (e.g. DefaultMenuBuilder uses minimal heap with caps).
 */
class IMenuBuilder {
public:
    virtual ~IMenuBuilder() {}

    /** Start root menu (first line: Menu, id, "title"). */
    virtual void beginRootMenu(uint16_t id, const char* title) = 0;

    /** End root menu (after all top-level items). */
    virtual void endRootMenu() = 0;

    /** Start a submenu; child items follow until endSubmenu(). */
    virtual void beginSubmenu(uint16_t id, const char* name) = 0;

    /** End current submenu (all its items have been added). */
    virtual void endSubmenu() = 0;

    /** Add action item. */
    virtual void addAction(uint16_t id, const char* name) = 0;

    /** Add toggle (boolean) item. */
    virtual void addToggle(uint16_t id, const char* name) = 0;

    /** Add integer numeric item. */
    virtual void addInteger(uint16_t id, const char* name) = 0;

    /** Add whole-number item with a range: UP/DOWN step the whole value by one, clamped to [min, max]. */
    virtual void addIntegerRanged(uint16_t id, const char* name, long minValue, long maxValue) = 0;

    /** Add 1-4 grouped integer parts with units edited part by part in place. */
    virtual void addMultiInteger(uint16_t id, const char* name, const MultiIntegerMenuItem::Part* parts, uint8_t count) = 0;

    /** Add float numeric item; decimalPlaces default 2. */
    virtual void addFloat(uint16_t id, const char* name, uint8_t decimalPlaces) = 0;

    /** Start a Select (list) item; addOption() follows, then endSelect(). */
    virtual void beginSelect(uint16_t id, const char* name) = 0;

    /** Add one option to the current Select (order = index). */
    virtual void addOption(const char* text) = 0;

    /** End current Select (create ListMenuItem with collected options). */
    virtual void endSelect() = 0;

    /** Add text (case-sensitive) string item. */
    virtual void addText(uint16_t id, const char* name) = 0;

    /** Add text (uppercase / case-insensitive) string item. */
    virtual void addTextUpper(uint16_t id, const char* name) = 0;

    /** Add display-only label. */
    virtual void addLabel(uint16_t id, const char* text) = 0;
};

/**
 * Parses menu definition string per menu-format.md.
 * Line-based, indentation = hierarchy; builds tree via IMenuBuilder.
 * Supports definition in RAM; for PROGMEM use parseFromProgmem().
 */
class MenuParser {
public:
    /**
     * Where and why parse() failed. line is 1-based; after a successful
     * parse line is 0 and reason is nullptr. reason points at static text.
     */
    struct Error {
        uint16_t line;
        const char* reason;
    };

    /**
     * Parse definition string and drive the builder.
     * @param def Null-terminated menu definition (in RAM)
     * @param builder Builder to receive parsed items
     * @param error Optional: receives where and why parsing failed
     * @return true on success, false on parse error (builder state undefined)
     */
    static bool parse(const char* def, IMenuBuilder* builder, Error* error = nullptr);

private:
    static bool parseLine(const char* line, uint8_t indentSpaces,
                          IMenuBuilder* builder, bool* inSelect, uint8_t* selectIdLen,
                          char* selectIdName, const char** optionPtrs, uint8_t* optionCount,
                          uint8_t maxOptions, char* stringBuffer, size_t stringBufferSize, size_t* stringNext);
    static uint8_t countIndent(const char* line);
    static bool parseQuotedString(const char* p, char* out, size_t outSize);
};

/**
 * Default builder: allocates Menu and MenuItem with new (minimal heap).
 * Caps: max items, max menus, max options per Select, string buffer size.
 * Call getRootMenu() after parse(); builder owns all allocated objects.
 */
class DefaultMenuBuilder : public IMenuBuilder {
public:
    // Sized to hold the HandController draft menu (sim/menu.txt: the mount
    // firmware's LCD menu mirrored item for item - 56 items, one Select
    // with 21 options) plus headroom.
    static const uint8_t MAX_ITEMS = 96;
    static const uint8_t MAX_MENUS = 14;
    static const uint8_t MAX_OPTIONS_PER_SELECT = 24;
    static const size_t STRING_BUFFER_SIZE = 2048;

    DefaultMenuBuilder();
    virtual ~DefaultMenuBuilder();

    void beginRootMenu(uint16_t id, const char* title) override;
    void endRootMenu() override;
    void beginSubmenu(uint16_t id, const char* name) override;
    void endSubmenu() override;
    void addAction(uint16_t id, const char* name) override;
    void addToggle(uint16_t id, const char* name) override;
    void addInteger(uint16_t id, const char* name) override;
    void addIntegerRanged(uint16_t id, const char* name, long minValue, long maxValue) override;
    void addMultiInteger(uint16_t id, const char* name, const MultiIntegerMenuItem::Part* parts, uint8_t count) override;
    void addFloat(uint16_t id, const char* name, uint8_t decimalPlaces) override;
    void beginSelect(uint16_t id, const char* name) override;
    void addOption(const char* text) override;
    void endSelect() override;
    void addText(uint16_t id, const char* name) override;
    void addTextUpper(uint16_t id, const char* name) override;
    void addLabel(uint16_t id, const char* text) override;

    /** After parse(), return root menu (or nullptr if parse failed / not yet parsed). */
    Menu* getRootMenu() const { return _rootMenu; }

    /** Whether the last build hit an error (capacity or invalid state). */
    bool hadError() const { return _hadError; }

private:
    const char* copyString(const char* str);
    void pushMenuContext(MenuItem** itemArray, uint8_t count, uint8_t capacity, uint16_t submenuId, const char* submenuName);
    void popMenuContext();
    void addItemToCurrent(MenuItem* item);

    Menu* _rootMenu;
    MenuItem** _rootItems;
    const char* _rootTitle;  // title given on the Menu line (copied into the string buffer)
    bool _hadError;
    char* _stringBuffer;
    size_t _stringNext;

    MenuItem* _itemPool[MAX_ITEMS];
    uint8_t _itemCount;
    Menu* _menuPool[MAX_MENUS];
    uint8_t _menuCount;

    struct MenuContext {
        MenuItem** items;
        uint8_t count;
        uint8_t capacity;
        uint16_t submenuId;      // for Submenu: id of the submenu we're building
        const char* submenuName; // for Submenu: name
    };
    MenuContext _stack[MAX_MENUS];
    uint8_t _stackDepth;
    uint8_t _nextSubmenuRow;  /* next row index for submenuArrays (monotonic, never reuse) */

    MenuItem** _currentItems;
    uint8_t _padItems[3];  /* padding so _currentCount is not adjacent to pointer (avoid overwrite on packed layout) */
    uint8_t _currentCount;
    uint8_t _currentCapacity;

    bool _inSelect;
    const char* _selectOptionPtrs[MAX_OPTIONS_PER_SELECT];  // scratch, reused for every Select
    const char** _selectArrayPool[MAX_ITEMS];                // per-Select option arrays handed to ListMenuItems
    uint8_t _selectArrayCount;
    uint8_t _selectOptionCount;
    uint16_t _selectId;
    const char* _selectName;
};

#endif // MENUPARSER_HPP
