#include "MenuParser.hpp"
#include <Arduino.h>
#include "ActionMenuItem.hpp"
#include "BooleanMenuItem.hpp"
#include "NumericMenuItem.hpp"
#include "RangedIntegerMenuItem.hpp"
#include "MultiIntegerMenuItem.hpp"
#include "StringMenuItem.hpp"
#include "ListMenuItem.hpp"
#include "LabelMenuItem.hpp"
#include "SubmenuItem.hpp"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_LINE_LEN 160

/* ----- MenuParser ----- */

uint8_t MenuParser::countIndent(const char* line) {
    uint8_t n = 0;
    while (*line == ' ') {
        n++;
        line++;
    }
    return n;
}

/* Records where and why the parse gave up, and reports the failure. */
static bool parseFailed(MenuParser::Error* error, uint16_t line, const char* reason) {
    if (error != nullptr) {
        error->line = line;
        error->reason = reason;
    }
    return false;
}

bool MenuParser::parse(const char* def, IMenuBuilder* builder, Error* error) {
    if (error != nullptr) {
        error->line = 0;
        error->reason = nullptr;
    }
    if (def == nullptr || builder == nullptr) return parseFailed(error, 0, "no definition or builder");

    const char* p = def;
    char lineBuf[MAX_LINE_LEN];
    uint8_t indentStack[24];
    uint8_t indentDepth = 0;
    indentStack[0] = 0;

    bool inSelect = false;

    char stringBuffer[256];
    size_t stringNext = 0;

    bool seenMenu = false;
    uint8_t prevIndent = 0;
    uint16_t lineNo = 0;       /* 1-based number of the file line being read */
    bool atLineStart = true;   /* false while reading the tail of a line longer than lineBuf */

    while (*p) {
        if (atLineStart) lineNo++;

        /* Read one line */
        size_t i = 0;
        while (*p && *p != '\n' && i < MAX_LINE_LEN - 1)
            lineBuf[i++] = *p++;
        lineBuf[i] = '\0';
        /* Stopping on a newline or the end means the next chunk is a new line;
         * stopping on the buffer size means this line continues. */
        atLineStart = (*p == '\n' || *p == '\0');
        if (*p == '\n') p++;

        /* Trim trailing */
        while (i > 0 && (lineBuf[i - 1] == '\r' || lineBuf[i - 1] == ' ' || lineBuf[i - 1] == '\t'))
            lineBuf[--i] = '\0';

        const char* line = lineBuf;
        while (*line == ' ' || *line == '\t') line++;
        if (*line == '#' || *line == '\0') continue;

        uint8_t lineIndent = MenuParser::countIndent(lineBuf);
        /* Indentation is spaces only: a tab counts as one character here but
         * is drawn wider by editors, so it would end a submenu silently. */
        if (lineBuf[lineIndent] == '\t') {
            return parseFailed(error, lineNo, "tab in indentation; use spaces");
        }

        if (inSelect && strncmp(line, "Option", 6) != 0) {
            builder->endSelect();
            inSelect = false;
        }
        /* Close submenus until current line is at or below this level (sibling or parent indent) */
        while (indentDepth > 0 && lineIndent <= indentStack[indentDepth]) {
            builder->endSubmenu();
            indentDepth--;
        }

        if (!seenMenu) {
            if (strncmp(line, "Menu", 4) != 0 || (line[4] != ',' && line[4] != ' '))
                return parseFailed(error, lineNo, "syntax error");
            seenMenu = true;
        }

        char typeBuf[16];
        uint16_t id = 0;
        char nameBuf[64];
        uint8_t decimalPlaces = 2;

        if (strncmp(line, "Menu", 4) == 0 && (line[4] == ',' || line[4] == ' ')) {
            const char* args = line + 4;
            while (*args == ' ' || *args == ',') args++;
            /* id */
            id = (uint16_t)atoi(args);
            while (*args && *args != ',') args++;
            while (*args == ' ' || *args == ',') args++;
            if (*args != '"') return parseFailed(error, lineNo, "syntax error");
            args++;
            size_t ni = 0;
            while (*args && *args != '"' && ni < 63) {
                if (*args == '\\' && *(args + 1) == '"') { args += 2; nameBuf[ni++] = '"'; continue; }
                nameBuf[ni++] = *args++;
            }
            nameBuf[ni] = '\0';
            if (*args != '"') return parseFailed(error, lineNo, "syntax error");
            builder->beginRootMenu(id, nameBuf);
            prevIndent = lineIndent;
            continue;
        }

        if (strncmp(line, "Submenu", 7) == 0 && (line[7] == ',' || line[7] == ' ')) {
            const char* args = line + 7;
            while (*args == ' ' || *args == ',') args++;
            id = (uint16_t)atoi(args);
            while (*args && *args != ',') args++;
            while (*args == ' ' || *args == ',') args++;
            if (*args != '"') return parseFailed(error, lineNo, "syntax error");
            args++;
            size_t ni = 0;
            while (*args && *args != '"' && ni < 63) {
                if (*args == '\\' && *(args + 1) == '"') { args += 2; nameBuf[ni++] = '"'; continue; }
                nameBuf[ni++] = *args++;
            }
            nameBuf[ni] = '\0';
            if (*args != '"') return parseFailed(error, lineNo, "syntax error");
            if (lineIndent <= prevIndent && indentDepth > 0) {
                while (indentDepth > 0 && indentStack[indentDepth] >= lineIndent)
                    builder->endSubmenu(), indentDepth--;
            }
            builder->beginSubmenu(id, nameBuf);
            indentStack[++indentDepth] = lineIndent;
            prevIndent = lineIndent;
            continue;
        }

        if (strncmp(line, "Action", 6) == 0 && (line[6] == ',' || line[6] == ' ')) {
            if (inSelect) return parseFailed(error, lineNo, "syntax error");
            const char* args = line + 6;
            while (*args == ' ' || *args == ',') args++;
            id = (uint16_t)atoi(args);
            while (*args && *args != ',') args++;
            while (*args == ' ' || *args == ',') args++;
            if (*args != '"') return parseFailed(error, lineNo, "syntax error");
            args++;
            size_t ni = 0;
            while (*args && *args != '"' && ni < 63) { nameBuf[ni++] = *args++; }
            nameBuf[ni] = '\0';
            builder->addAction(id, nameBuf);
            prevIndent = lineIndent;
            continue;
        }

        if (strncmp(line, "Toggle", 6) == 0 && (line[6] == ',' || line[6] == ' ')) {
            if (inSelect) return parseFailed(error, lineNo, "syntax error");
            const char* args = line + 6;
            while (*args == ' ' || *args == ',') args++;
            id = (uint16_t)atoi(args);
            while (*args && *args != ',') args++;
            while (*args == ' ' || *args == ',') args++;
            if (*args != '"') return parseFailed(error, lineNo, "syntax error");
            args++;
            size_t ni = 0;
            while (*args && *args != '"' && ni < 63) { nameBuf[ni++] = *args++; }
            nameBuf[ni] = '\0';
            builder->addToggle(id, nameBuf);
            prevIndent = lineIndent;
            continue;
        }

        if (strncmp(line, "IntegerRanged", 13) == 0 && (line[13] == ',' || line[13] == ' ')) {
            if (inSelect) return parseFailed(error, lineNo, "syntax error");
            const char* args = line + 13;
            while (*args == ' ' || *args == ',') args++;
            id = (uint16_t)atoi(args);
            while (*args && *args != ',') args++;
            while (*args == ' ' || *args == ',') args++;
            if (*args != '"') return parseFailed(error, lineNo, "syntax error");
            args++;
            size_t ni = 0;
            while (*args && *args != '"' && ni < 63) { nameBuf[ni++] = *args++; }
            nameBuf[ni] = '\0';
            /* min, max: both required, signed */
            if (*args != '"') return parseFailed(error, lineNo, "syntax error");
            args++;
            while (*args == ' ' || *args == ',') args++;
            char* end = nullptr;
            long minValue = strtol(args, &end, 10);
            if (end == args) return parseFailed(error, lineNo, "syntax error");
            args = end;
            while (*args == ' ' || *args == ',') args++;
            long maxValue = strtol(args, &end, 10);
            if (end == args) return parseFailed(error, lineNo, "syntax error");
            builder->addIntegerRanged(id, nameBuf, minValue, maxValue);
            prevIndent = lineIndent;
            continue;
        }

        if (strncmp(line, "MultiInteger", 12) == 0 && (line[12] == ',' || line[12] == ' ')) {
            if (inSelect) return parseFailed(error, lineNo, "syntax error");
            const char* args = line + 12;
            while (*args == ' ' || *args == ',') args++;
            char* end = nullptr;
            long parsedId = strtol(args, &end, 10);
            if (end == args || parsedId < 0 || parsedId > 65535) return parseFailed(error, lineNo, "syntax error");
            id = (uint16_t)parsedId;
            args = end;
            while (*args == ' ') args++;
            if (*args != ',') return parseFailed(error, lineNo, "syntax error");
            args++;
            while (*args == ' ') args++;
            if (*args != '"') return parseFailed(error, lineNo, "syntax error");
            args++;
            size_t ni = 0;
            while (*args && *args != '"' && ni < 63) {
                if (*args == '\\' && *(args + 1) == '"') { args += 2; nameBuf[ni++] = '"'; continue; }
                nameBuf[ni++] = *args++;
            }
            nameBuf[ni] = '\0';
            if (*args != '"') return parseFailed(error, lineNo, "syntax error");
            args++;

            MultiIntegerMenuItem::Part parts[MultiIntegerMenuItem::MAX_PARTS];
            memset(parts, 0, sizeof(parts));
            uint8_t partCount = 0;

            for (;;) {
                while (*args == ' ') args++;
                if (*args == '\0' || *args == '#') break;
                if (*args != ',') return parseFailed(error, lineNo, "syntax error");
                args++;
                while (*args == ' ') args++;
                if (*args == '\0' || *args == '#') {
                    if (partCount > 0) break;  // optional trailing comma after parts
                    return parseFailed(error, lineNo, "syntax error");
                }
                if (partCount >= MultiIntegerMenuItem::MAX_PARTS) return parseFailed(error, lineNo, "syntax error");

                if (static_cast<uint8_t>(args[0]) == 0xC2 && static_cast<uint8_t>(args[1]) == 0xB1) {
                    if (partCount != 0) return parseFailed(error, lineNo, "syntax error");
                    args += 2;
                    if (*args != '\0' && *args != ' ' && *args != ',') return parseFailed(error, lineNo, "syntax error");
                    parts[partCount].isSign = true;
                    parts[partCount].step = 1;
                    partCount++;
                    continue;
                }

                long minValue = strtol(args, &end, 10);
                if (end == args) return parseFailed(error, lineNo, "syntax error");
                args = end;
                while (*args == ' ') args++;
                if (*args != ',') return parseFailed(error, lineNo, "syntax error");
                args++;
                while (*args == ' ') args++;

                long maxValue = strtol(args, &end, 10);
                if (end == args || minValue > maxValue) return parseFailed(error, lineNo, "syntax error");
                args = end;
                while (*args == ' ') args++;
                if (*args != ',') return parseFailed(error, lineNo, "syntax error");
                args++;
                while (*args == ' ') args++;

                long stepValue = 1;
                if (*args != '"') {
                    stepValue = strtol(args, &end, 10);
                    if (end == args || stepValue < 1) return parseFailed(error, lineNo, "syntax error");
                    args = end;
                    while (*args == ' ') args++;
                    if (*args != ',') return parseFailed(error, lineNo, "syntax error");
                    args++;
                    while (*args == ' ') args++;
                    if (*args != '"') return parseFailed(error, lineNo, "syntax error");
                }
                args++;  // skip opening quote

                char unitBuf[4];
                size_t ui = 0;
                while (*args && *args != '"') {
                    char ch;
                    if (*args == '\\' && (*(args + 1) == '"' || *(args + 1) == '\\')) {
                        ch = *(args + 1);
                        args += 2;
                    } else {
                        ch = *args++;
                    }
                    if (ch == '|' || ui >= 3) return parseFailed(error, lineNo, "syntax error");
                    unitBuf[ui++] = ch;
                }
                if (*args != '"') return parseFailed(error, lineNo, "syntax error");
                args++;  // skip closing quote
                unitBuf[ui] = '\0';

                parts[partCount].isSign = false;
                parts[partCount].min = minValue;
                parts[partCount].max = maxValue;
                parts[partCount].step = stepValue;
                memcpy(parts[partCount].unit, unitBuf, sizeof(unitBuf));
                partCount++;
            }

            if (partCount == 0 || (parts[0].isSign && partCount < 2)) {
                return parseFailed(error, lineNo, "syntax error");
            }
            builder->addMultiInteger(id, nameBuf, parts, partCount);
            prevIndent = lineIndent;
            continue;
        }

        if (strncmp(line, "Integer", 7) == 0 && (line[7] == ',' || line[7] == ' ')) {
            if (inSelect) return parseFailed(error, lineNo, "syntax error");
            const char* args = line + 7;
            while (*args == ' ' || *args == ',') args++;
            id = (uint16_t)atoi(args);
            while (*args && *args != ',') args++;
            while (*args == ' ' || *args == ',') args++;
            if (*args != '"') return parseFailed(error, lineNo, "syntax error");
            args++;
            size_t ni = 0;
            while (*args && *args != '"' && ni < 63) { nameBuf[ni++] = *args++; }
            nameBuf[ni] = '\0';
            builder->addInteger(id, nameBuf);
            prevIndent = lineIndent;
            continue;
        }

        if (strncmp(line, "Float", 5) == 0 && (line[5] == ',' || line[5] == ' ')) {
            if (inSelect) return parseFailed(error, lineNo, "syntax error");
            const char* args = line + 5;
            while (*args == ' ' || *args == ',') args++;
            id = (uint16_t)atoi(args);
            while (*args && *args != ',') args++;
            while (*args == ' ' || *args == ',') args++;
            if (*args != '"') return parseFailed(error, lineNo, "syntax error");
            args++;
            size_t ni = 0;
            while (*args && *args != '"' && ni < 63) { nameBuf[ni++] = *args++; }
            nameBuf[ni] = '\0';
            uint8_t dec = 2;
            while (*args && *args != '"') args++;
            if (*args == '"') args++;
            while (*args == ' ' || *args == ',') args++;
            if (*args >= '0' && *args <= '9') dec = (uint8_t)(*args - '0');
            builder->addFloat(id, nameBuf, dec);
            prevIndent = lineIndent;
            continue;
        }

        if (strncmp(line, "Select", 6) == 0 && (line[6] == ',' || line[6] == ' ')) {
            if (inSelect) return parseFailed(error, lineNo, "syntax error");
            const char* args = line + 6;
            while (*args == ' ' || *args == ',') args++;
            id = (uint16_t)atoi(args);
            while (*args && *args != ',') args++;
            while (*args == ' ' || *args == ',') args++;
            if (*args != '"') return parseFailed(error, lineNo, "syntax error");
            args++;
            size_t ni = 0;
            while (*args && *args != '"' && ni < 63) { nameBuf[ni++] = *args++; }
            nameBuf[ni] = '\0';
            builder->beginSelect(id, nameBuf);
            inSelect = true;
            prevIndent = lineIndent;
            continue;
        }

        if (strncmp(line, "Option", 6) == 0 && (line[6] == ',' || line[6] == ' ')) {
            if (!inSelect) return parseFailed(error, lineNo, "syntax error");
            const char* args = line + 6;
            while (*args == ' ' || *args == ',') args++;
            if (*args != '"') return parseFailed(error, lineNo, "syntax error");
            args++;
            size_t ni = 0;
            while (*args && *args != '"' && ni < 63) { nameBuf[ni++] = *args++; }
            nameBuf[ni] = '\0';
            builder->addOption(nameBuf);
            prevIndent = lineIndent;
            continue;
        }

        if (strncmp(line, "TextUpper", 9) == 0 && (line[9] == ',' || line[9] == ' ')) {
            if (inSelect) { builder->endSelect(); inSelect = false; }
            const char* args = line + 9;
            while (*args == ' ' || *args == ',') args++;
            id = (uint16_t)atoi(args);
            while (*args && *args != ',') args++;
            while (*args == ' ' || *args == ',') args++;
            if (*args != '"') return parseFailed(error, lineNo, "syntax error");
            args++;
            size_t ni = 0;
            while (*args && *args != '"' && ni < 63) { nameBuf[ni++] = *args++; }
            nameBuf[ni] = '\0';
            builder->addTextUpper(id, nameBuf);
            prevIndent = lineIndent;
            continue;
        }

        if (strncmp(line, "Text", 4) == 0 && (line[4] == ',' || line[4] == ' ')) {
            if (inSelect) { builder->endSelect(); inSelect = false; }
            const char* args = line + 4;
            while (*args == ' ' || *args == ',') args++;
            id = (uint16_t)atoi(args);
            while (*args && *args != ',') args++;
            while (*args == ' ' || *args == ',') args++;
            if (*args != '"') return parseFailed(error, lineNo, "syntax error");
            args++;
            size_t ni = 0;
            while (*args && *args != '"' && ni < 63) { nameBuf[ni++] = *args++; }
            nameBuf[ni] = '\0';
            builder->addText(id, nameBuf);
            prevIndent = lineIndent;
            continue;
        }

        if (strncmp(line, "Label", 5) == 0 && (line[5] == ',' || line[5] == ' ')) {
            if (inSelect) { builder->endSelect(); inSelect = false; }
            const char* args = line + 5;
            while (*args == ' ' || *args == ',') args++;
            id = (uint16_t)atoi(args);
            while (*args && *args != ',') args++;
            while (*args == ' ' || *args == ',') args++;
            if (*args != '"') return parseFailed(error, lineNo, "syntax error");
            args++;
            size_t ni = 0;
            while (*args && *args != '"' && ni < 63) { nameBuf[ni++] = *args++; }
            nameBuf[ni] = '\0';
            builder->addLabel(id, nameBuf);
            prevIndent = lineIndent;
            continue;
        }
    }

    if (inSelect) builder->endSelect();
    while (indentDepth > 0) builder->endSubmenu(), indentDepth--;
    builder->endRootMenu();
    return true;
}

// #if defined(ESP32) || defined(ESP8266) || defined(__AVR__)
// bool MenuParser::parseFromProgmem(const char* defProgmem, IMenuBuilder* builder) {
//     if (defProgmem == nullptr || builder == nullptr) return false;
//     static char ramBuffer[1536];
//     size_t i = 0;
//     for (;;) {
//         if (i >= sizeof(ramBuffer) - 1) return false;
//         char c = (char)pgm_read_byte(defProgmem + i);
//         ramBuffer[i] = c;
//         if (c == '\0') break;
//         i++;
//     }
//     return parse(ramBuffer, builder);
// }
// #endif

/* ----- DefaultMenuBuilder ----- */

DefaultMenuBuilder::DefaultMenuBuilder()
    : _rootMenu(nullptr), _rootItems(nullptr), _rootTitle(nullptr), _hadError(false), _stringNext(0), _itemCount(0), _menuCount(0),
      _stackDepth(0), _nextSubmenuRow(0), _currentCount(0), _currentCapacity(0), _inSelect(false),
      _selectArrayCount(0), _selectOptionCount(0) {
    _stringBuffer = (char*)malloc(STRING_BUFFER_SIZE);
    if (_stringBuffer) _stringBuffer[0] = '\0';
    for (uint8_t i = 0; i < MAX_ITEMS; i++) _itemPool[i] = nullptr;
    for (uint8_t i = 0; i < MAX_MENUS; i++) _menuPool[i] = nullptr;
    for (uint8_t i = 0; i < MAX_ITEMS; i++) _selectArrayPool[i] = nullptr;
    _currentItems = nullptr;
}

DefaultMenuBuilder::~DefaultMenuBuilder() {
    if (_stringBuffer) free(_stringBuffer);
    for (uint8_t i = 0; i < _itemCount; i++) {
        if (_itemPool[i]) delete _itemPool[i];
    }
    for (uint8_t i = 0; i < _menuCount; i++) {
        if (_menuPool[i]) delete _menuPool[i];
    }
    for (uint8_t i = 0; i < _selectArrayCount; i++) {
        delete[] _selectArrayPool[i];
    }
}

const char* DefaultMenuBuilder::copyString(const char* str) {
    if (_stringBuffer == nullptr || str == nullptr) return "";
    size_t len = strlen(str);
    if (_stringNext + len + 1 > STRING_BUFFER_SIZE) return "";
    char* dest = _stringBuffer + _stringNext;
    strcpy(dest, str);
    _stringNext += len + 1;
    return dest;
}

void DefaultMenuBuilder::pushMenuContext(MenuItem** itemArray, uint8_t count, uint8_t capacity, uint16_t submenuId, const char* submenuName) {
    if (_stackDepth >= MAX_MENUS) { _hadError = true; return; }
    _stack[_stackDepth].items = itemArray;
    _stack[_stackDepth].count = count;
    _stack[_stackDepth].capacity = capacity;
    _stack[_stackDepth].submenuId = submenuId;
    _stack[_stackDepth].submenuName = submenuName;
    _stackDepth++;
}

void DefaultMenuBuilder::popMenuContext() {
    if (_stackDepth == 0) return;
    _stackDepth--;
}

void DefaultMenuBuilder::addItemToCurrent(MenuItem* item) {
    if (_hadError || item == nullptr) return;
    if (_currentItems == nullptr || _currentCount >= _currentCapacity) { _hadError = true; return; }
    if (_itemCount >= MAX_ITEMS) { _hadError = true; return; }
    _itemPool[_itemCount++] = item;
    _currentItems[_currentCount++] = item;
    /* Do not update parent context count here; parent count is only updated in endSubmenu when we append the SubmenuItem. */
}

void DefaultMenuBuilder::beginRootMenu(uint16_t id, const char* title) {
    (void)id;
    _hadError = false;
    _stringNext = 0;
    _itemCount = 0;
    _menuCount = 0;
    _stackDepth = 0;
    _rootTitle = copyString(title);  // copied after the string buffer is reset
    static MenuItem* rootItems[MAX_ITEMS];
    _rootItems = rootItems;
    _currentItems = rootItems;
    _currentCount = 0;
    _currentCapacity = MAX_ITEMS;
    _rootMenu = nullptr;
    _nextSubmenuRow = 0;
}

void DefaultMenuBuilder::endRootMenu() {
    if (_currentItems == nullptr) { _hadError = true; return; }
    if (_menuCount >= MAX_MENUS) { _hadError = true; return; }
    const char* title = (_rootTitle != nullptr && _rootTitle[0] != '\0') ? _rootTitle : "Main Menu";
    _rootMenu = new Menu(_currentItems, _currentCount, nullptr, title);
    _menuPool[_menuCount++] = _rootMenu;
    for (uint8_t i = 0; i < _currentCount; i++) {
        Menu* child = _currentItems[i]->getChildMenu();
        if (child != nullptr) child->setParent(_rootMenu);
    }
}

void DefaultMenuBuilder::beginSubmenu(uint16_t id, const char* name) {
    if (_inSelect) { _hadError = true; return; }
    static MenuItem* submenuArrays[MAX_MENUS][MAX_ITEMS];
    if (_stackDepth >= MAX_MENUS || _nextSubmenuRow >= MAX_MENUS) { _hadError = true; return; }
    const char* nameCopy = copyString(name);
    pushMenuContext(_currentItems, _currentCount, _currentCapacity, id, nameCopy);
    /* Use monotonic row index so each submenu gets a distinct row (Settings=0, About=1, ...). */
    MenuItem** subItems = submenuArrays[_nextSubmenuRow++];
    memset(subItems, 0, sizeof(MenuItem*) * MAX_ITEMS);
    _currentItems = subItems;
    _currentCount = 0;
    _currentCapacity = MAX_ITEMS;
}

void DefaultMenuBuilder::endSubmenu() {
    if (_stackDepth < 1) { _hadError = true; return; }
    MenuContext& cur = _stack[_stackDepth - 1];
    if (_menuCount >= MAX_MENUS) { _hadError = true; return; }
    uint8_t itemCount = (_currentCount <= MAX_ITEMS) ? _currentCount : MAX_ITEMS;
    Menu* childMenu = new Menu(_currentItems, itemCount, nullptr, cur.submenuName ? cur.submenuName : "");
    _menuPool[_menuCount++] = childMenu;
    /* Wire parent links for nested submenus: any item here that opens a
     * submenu (e.g. Target inside Goto) needs its child menu's parent set
     * to this menu, or "< Back" from the nested screen cannot leave it.
     * endRootMenu does the same for the root's children. */
    for (uint8_t i = 0; i < itemCount; i++) {
        Menu* grandchild = _currentItems[i]->getChildMenu();
        if (grandchild != nullptr) grandchild->setParent(childMenu);
    }
    SubmenuItem* subItem = new SubmenuItem(cur.submenuId, cur.submenuName ? cur.submenuName : "", childMenu);
    uint8_t parentCount = cur.count;
    if (subItem) {
        _itemPool[_itemCount++] = subItem;
        cur.items[cur.count++] = subItem;
        parentCount = cur.count;
    }
    popMenuContext();  /* already decrements _stackDepth */
    if (_stackDepth > 0) {
        /* cur IS the parent context of the submenu just closed: the
         * SubmenuItem was appended into it (cur.count incremented) above.
         * Restoring from _stack[_stackDepth - 1] here would restore the
         * grandparent - with a nested submenu, items then land in the root
         * array and the submenu's child menu ends up containing the
         * submenu itself (an infinitely recursive tree). */
        _currentItems = cur.items;
        _currentCount = cur.count;
        _currentCapacity = cur.capacity;
    } else {
        _currentItems = _rootItems;
        _currentCount = parentCount;
        _currentCapacity = MAX_ITEMS;
    }
}

void DefaultMenuBuilder::addAction(uint16_t id, const char* name) {
    if (_inSelect) { _hadError = true; return; }
    const char* n = copyString(name);
    ActionMenuItem* item = new ActionMenuItem(id, n);
    addItemToCurrent(item);
}

void DefaultMenuBuilder::addToggle(uint16_t id, const char* name) {
    if (_inSelect) { _hadError = true; return; }
    const char* n = copyString(name);
    BooleanMenuItem* item = new BooleanMenuItem(id, n);
    addItemToCurrent(item);
}

void DefaultMenuBuilder::addInteger(uint16_t id, const char* name) {
    if (_inSelect) { _hadError = true; return; }
    const char* n = copyString(name);
    NumericMenuItem* item = new NumericMenuItem(id, n);
    addItemToCurrent(item);
}

void DefaultMenuBuilder::addIntegerRanged(uint16_t id, const char* name, long minValue, long maxValue) {
    if (_inSelect) { _hadError = true; return; }
    const char* n = copyString(name);
    RangedIntegerMenuItem* item = new RangedIntegerMenuItem(id, n, minValue, maxValue);
    addItemToCurrent(item);
}

void DefaultMenuBuilder::addMultiInteger(uint16_t id, const char* name, const MultiIntegerMenuItem::Part* parts, uint8_t count) {
    if (_inSelect) { _hadError = true; return; }
    const char* n = copyString(name);
    MultiIntegerMenuItem* item = new MultiIntegerMenuItem(id, n, parts, count);
    addItemToCurrent(item);
}

void DefaultMenuBuilder::addFloat(uint16_t id, const char* name, uint8_t decimalPlaces) {
    if (_inSelect) { _hadError = true; return; }
    const char* n = copyString(name);
    NumericMenuItem* item = new NumericMenuItem(id, n, decimalPlaces);
    addItemToCurrent(item);
}

void DefaultMenuBuilder::beginSelect(uint16_t id, const char* name) {
    _inSelect = true;
    _selectId = id;
    _selectName = copyString(name);
    _selectOptionCount = 0;
}

void DefaultMenuBuilder::addOption(const char* text) {
    if (!_inSelect || _selectOptionCount >= MAX_OPTIONS_PER_SELECT) { _hadError = true; return; }
    _selectOptionPtrs[_selectOptionCount++] = copyString(text);
}

void DefaultMenuBuilder::endSelect() {
    if (!_inSelect) { _hadError = true; return; }
    // Each ListMenuItem needs its own option-pointer array: _selectOptionPtrs
    // is scratch that the next Select overwrites (sharing it made every
    // Select item show the last-parsed Select's options).
    if (_selectArrayCount >= MAX_ITEMS || _selectOptionCount == 0) { _hadError = true; _inSelect = false; return; }
    const char** optionPtrs = new const char*[_selectOptionCount];
    memcpy(optionPtrs, _selectOptionPtrs, _selectOptionCount * sizeof(const char*));
    _selectArrayPool[_selectArrayCount++] = optionPtrs;

    ListMenuItem* item = new ListMenuItem(_selectId, _selectName, optionPtrs, _selectOptionCount);
    addItemToCurrent(item);
    _inSelect = false;
}

void DefaultMenuBuilder::addText(uint16_t id, const char* name) {
    if (_inSelect) { _hadError = true; return; }
    const char* n = copyString(name);
    StringMenuItem* item = new StringMenuItem(id, n, false);
    addItemToCurrent(item);
}

void DefaultMenuBuilder::addTextUpper(uint16_t id, const char* name) {
    if (_inSelect) { _hadError = true; return; }
    const char* n = copyString(name);
    StringMenuItem* item = new StringMenuItem(id, n, true);
    addItemToCurrent(item);
}

void DefaultMenuBuilder::addLabel(uint16_t id, const char* text) {
    if (_inSelect) { _hadError = true; return; }
    const char* n = copyString(text);
    LabelMenuItem* item = new LabelMenuItem(id, n);
    addItemToCurrent(item);
}
