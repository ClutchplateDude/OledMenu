#include "MenuNavigator.hpp"
#include "MenuNavigator.hpp"
#include "../Display/InfoDisplayRender.hpp"

MenuNavigator::MenuNavigator(Menu* rootMenu, InputDevice* input, InfoDisplayRender* display)
    : _currentMenu(rootMenu), _selectedIndex(0), _scrollOffset(0),
      _inputDevice(input), _display(display),
      _isInEditMode(false), _activeItem(nullptr),
      _selectPressStart(0), _selectWasPressed(false),
      _isActive(false) {
}

void MenuNavigator::realTimeUpdate() 
{
    _inputDevice->realTimeUpdate();
}

bool MenuNavigator::update() {
    if (!_isActive) {
        return false;
    }

    bool needsRedraw = false;
    _inputDevice->update();
    
    if (_isInEditMode && _activeItem != nullptr) {
        // Route input to active item for editing
        InputResult result = _activeItem->handleInput(_inputDevice);

        if (result == CONSUMED) {
            // The item changed visible state (digit, cursor, selection) -
            // the display must refresh while editing, not only on exit.
            needsRedraw = true;
        }
        else if (result == CONFIRMED || result == CANCELLED) {
            // Exit edit mode
            _isInEditMode = false;
            _activeItem = nullptr;
            needsRedraw = true;
        }
    } else {
        // Normal navigation mode (no delay() — InputDevice handles debounce; target <1ms per update)
        if (_inputDevice->isUpPressed()) {
            navigateUp();
            needsRedraw = true;
        }
        if (_inputDevice->isDownPressed()) {
            navigateDown();
            needsRedraw = true;
        }
        bool selectPressed = _inputDevice->isSelectPressed();
        if (selectPressed && !_selectWasPressed) {
            _selectPressStart = millis();
            select();
            needsRedraw = true;
        }
        _selectWasPressed = selectPressed;
    }
    
    return needsRedraw;
}

void MenuNavigator::render() {
    if (_display == nullptr || _currentMenu == nullptr || !_isActive) {
        return;
    }
    int width = _currentMenu->getWidth();
    uint8_t contentY = 0;
    if (_currentMenu->getTitle() != nullptr) {
        _display->drawString(0, 0, _currentMenu->getTitle());
        _display->drawHorizontalLine(0, 8, width);
        contentY = 10;  // Start content below title
    }

    // An item being edited may take over the content area (e.g. the option
    // list of a Select item) instead of showing the menu rows.
    if (_isInEditMode && _activeItem != nullptr
        && _activeItem->renderExclusive(_display, 1, contentY, ITEMS_PER_SCREEN)) {
        return;
    }

    // Display count: real items + virtual RETURN for submenus
    uint8_t totalItems = _currentMenu->getItemCount();
    if (_currentMenu->isSubmenu()) {
        totalItems++;
    }
    uint8_t visibleCount = min((int)ITEMS_PER_SCREEN, (int)(totalItems - _scrollOffset));

    for (uint8_t i = 0; i < visibleCount; i++) {
        uint8_t itemIndex = _scrollOffset + i;
        bool highlight = (itemIndex == _selectedIndex);
        uint8_t y = contentY + (i * ITEM_SPACING);

        if (_currentMenu->isSubmenu() && itemIndex == _currentMenu->getItemCount()) {
            // Virtual RETURN item
            if (highlight) {
                _display->drawStringInverse(1, y, "< Back", width);
            } else {
                _display->drawString(1, y + 1, "< Back");
            }
        } else {
            MenuItem* item = _currentMenu->getItem(itemIndex);
            if (item != nullptr) {
                item->render(_display, 1, y, highlight, width);
            }
        }
    }
}

void MenuNavigator::navigateUp() {
    if (_currentMenu == nullptr) {
        return;
    }

    uint8_t displayCount = _currentMenu->getItemCount();
    if (_currentMenu->isSubmenu()) {
        displayCount++;
    }
    if (displayCount == 0) {
        return;
    }

    if (_selectedIndex == 0) {
        _selectedIndex = displayCount - 1;
    } else {
        _selectedIndex--;
    }

    adjustScrollOffset();
}

void MenuNavigator::navigateDown() {
    if (_currentMenu == nullptr) {
        return;
    }

    uint8_t displayCount = _currentMenu->getItemCount();
    if (_currentMenu->isSubmenu()) {
        displayCount++;
    }
    if (displayCount == 0) {
        return;
    }

    if (_selectedIndex >= displayCount - 1) {
        _selectedIndex = 0;
    } else {
        _selectedIndex++;
    }

    adjustScrollOffset();
}

void MenuNavigator::select() {
    if (_currentMenu == nullptr) {
        return;
    }

    // Virtual RETURN item: when in submenu and RETURN row is selected, go back to parent
    if (_currentMenu->isSubmenu() && _selectedIndex == _currentMenu->getItemCount()) {
        returnToParent();
        return;
    }

    MenuItem* item = _currentMenu->getItem(_selectedIndex);
    if (item == nullptr) {
        return;
    }

    InputResult result = item->handleInput(_inputDevice);

    if (result == CONSUMED) {
        _isInEditMode = true;
        _activeItem = item;
    }
    if (result == CONFIRMED && item->getChildMenu() != nullptr) {
        _currentMenu = item->getChildMenu();
        _selectedIndex = 0;
        _scrollOffset = 0;
    }
}

void MenuNavigator::returnToParent() {
    if (_currentMenu != nullptr && _currentMenu->isSubmenu()) {
        _currentMenu = _currentMenu->getParent();
        _selectedIndex = 0;
        _scrollOffset = 0;
    }
}

void MenuNavigator::adjustScrollOffset() {
    if (_currentMenu == nullptr) {
        return;
    }

    uint8_t displayCount = _currentMenu->getItemCount();
    if (_currentMenu->isSubmenu()) {
        displayCount++;
    }

    if (displayCount <= ITEMS_PER_SCREEN) {
        _scrollOffset = 0;
        return;
    }

    if (_selectedIndex < _scrollOffset) {
        _scrollOffset = _selectedIndex;
    } else if (_selectedIndex >= _scrollOffset + ITEMS_PER_SCREEN) {
        _scrollOffset = _selectedIndex - ITEMS_PER_SCREEN + 1;
    }
}

bool MenuNavigator::isLongPress() const {
    if (_selectPressStart == 0) {
        return false;
    }
    return (millis() - _selectPressStart) >= LONG_PRESS_THRESHOLD_MS;
}
