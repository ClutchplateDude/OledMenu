#include "Menu.hpp"
#include <stdio.h>
#include <string.h>

Menu::Menu(MenuItem** items, uint8_t itemCount, Menu* parent, const char* title, int width)
    : items(items), itemCount(itemCount), parent(parent), title(title), _width(width), _onMenuActivity(nullptr) {
    _payloadBuffer[0] = '\0';
    for (uint8_t i = 0; i < itemCount; i++) {
        if (items[i] != nullptr) {
            items[i]->setMenu(this);
        }
    }
}

void Menu::invokeMenuActivity(uint16_t itemId, const char* valueStr) const {
    if (parent != nullptr) {
        parent->invokeMenuActivity(itemId, valueStr);
        return;
    }
    if (_onMenuActivity == nullptr) {
        return;
    }
    const char* val = (valueStr != nullptr) ? valueStr : "";
    snprintf(_payloadBuffer, PAYLOAD_BUFFER_SIZE, "%u|%s", (unsigned)itemId, val);
    _payloadBuffer[PAYLOAD_BUFFER_SIZE - 1] = '\0';
    _onMenuActivity(_payloadBuffer);
}

bool Menu::setItemValueById(uint16_t id, const char* valueStr) {
    for (uint8_t i = 0; i < itemCount; i++) {
        MenuItem* item = items[i];
        if (item == nullptr) continue;
        if (item->getId() == id) {
            item->setValueString(valueStr);
            return true;
        }
        Menu* child = item->getChildMenu();
        if (child != nullptr && child->setItemValueById(id, valueStr)) {
            return true;
        }
    }
    return false;
}

MenuItem* Menu::getItem(uint8_t index) const {
    if (index >= itemCount) {
        return nullptr;
    }
    return items[index];
}
