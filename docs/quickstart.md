# Quickstart Guide: Menu System

**Feature**: Menu System (002-menu-system)  
**Date**: 2026-01-18  
**Purpose**: Tutorial for defining and using menus in the ESP32 ExperimentalBoard firmware

---

## Table of Contents

1. [Simple Action Menu](#1-simple-action-menu)
2. [Adding Value Items (Boolean, Numeric, String)](#2-adding-value-items)
3. [Creating Hierarchical Submenus](#3-creating-hierarchical-submenus)
4. [Enabling Persistence](#4-enabling-persistence)
5. [Integration into Main Loop](#5-integration-into-main-loop)
6. [Complete Example](#6-complete-example)
7. [Optional — String-based menu definition (FR-026)](#7-optional--string-based-menu-definition-fr-026)

---

## 1. Simple Action Menu

**Goal**: Create a menu with 3 action items that execute callbacks when selected.

### Step 1: Define Callback Functions

```cpp
// In your main.cpp or appropriate module
void resetSystem() {
    Serial.println("System reset!");
    // Actual reset logic here
}

void calibrateSensors() {
    Serial.println("Calibrating sensors...");
    // Calibration logic here
}

void runDiagnostics() {
    Serial.println("Running diagnostics...");
    // Diagnostics logic here
}
```

**Important**: Callbacks must be non-blocking (Constitution Principle III). Complete in <10ms.

### Step 2: Create Static Menu Items

```cpp
// Static menu item instances (global or in appropriate scope)
static ActionMenuItem resetItem("Reset", &resetSystem);
static ActionMenuItem calibrateItem("Calibrate", &calibrateSensors);
static ActionMenuItem diagnosticsItem("Diagnostics", &runDiagnostics);
```

### Step 3: Create Menu Structure

```cpp
// Static array of menu item pointers
static MenuItem* mainMenuItems[] = {
    &resetItem,
    &calibrateItem,
    &diagnosticsItem
};

// Create menu (items array, count, parent=nullptr, title)
static Menu mainMenu(mainMenuItems, 3, nullptr, "Main Menu");
```

**Result**: You now have a 3-item action menu!

---

## 2. Adding Value Items

**Goal**: Add boolean, numeric, and string configuration items to your menu.

### Boolean Item (Toggle)

```cpp
// Create boolean menu item (id, name) — item owns value locally
static BooleanMenuItem motorItem(101, "Motor Enable");
```

**Usage**: Selecting this item toggles the item's local value; the root menu callback is invoked with payload `"101|ON"` or `"101|OFF"`. Use the callback to sync application state if needed.

### Numeric Item (Integer)

```cpp
// Create numeric menu item (id, name) — item owns value locally
static NumericMenuItem speedItem(102, "Motor Speed");
// Optional: speedItem.setValue(100); for initial value
```

**Usage**: Selecting enters edit mode, use UP/DOWN to change digits, long-press SELECT to confirm. Callback receives e.g. `"102|100"`.

### Numeric Item (Float)

```cpp
// Create float numeric item (id, name, decimalPlaces)
static NumericMenuItem thresholdItem(103, "Threshold", 2);
```

**Usage**: Same as integer, but allows decimal point editing. Callback receives e.g. `"103|12.50"`.

### String Item

```cpp
// Create string menu item (id, name, caseInsensitive) — item owns buffer locally
static StringMenuItem deviceNameItem(104, "Device Name", false);
deviceNameItem.setValue("ESP32-001");  // Optional initial value
```

**Usage**: Edit character-by-character, UP/DOWN cycles through ASCII 32-127, max 16 chars. Callback receives e.g. `"104|ESP32-001"`.

### List Selection Item

```cpp
// Define list of options (must be static or global)
static const char* motorModes[] = { "Off", "Slow", "Fast" };

// Create list menu item (id, name, options, count) — item owns selected index locally
static ListMenuItem modeItem(105, "Motor Mode", motorModes, 3);
```

**Usage**: Selecting enters selection mode, UP/DOWN cycles through options, SELECT confirms. Callback receives e.g. `"105|Slow"` (selected option text).

### Updated Menu

```cpp
static MenuItem* settingsMenuItems[] = {
    &motorItem,        // Boolean
    &speedItem,        // Numeric (int16)
    &thresholdItem,    // Numeric (float)
    &deviceNameItem,   // String
    &modeItem          // List selection
};

static Menu settingsMenu(settingsMenuItems, 5, nullptr, "Settings");
```

---

## 3. Creating Hierarchical Submenus

**Goal**: Organize menu items into submenus for better structure.

### Define Parent Menu

```cpp
// Main menu actions
static ActionMenuItem resetItem("Reset", &resetSystem);
static ActionMenuItem diagnosticsItem("Diagnostics", &runDiagnostics);

// Submenu placeholder (will create submenu below)
static SubmenuItem settingsSubmenuItem("Settings", &settingsMenu);

static MenuItem* mainMenuItems[] = {
    &resetItem,
    &diagnosticsItem,
    &settingsSubmenuItem  // Points to settings submenu
};

static Menu mainMenu(mainMenuItems, 3, nullptr, "Main Menu");
```

### Define Child Menu (Settings)

```cpp
// Settings menu items (from section 2)
static BooleanMenuItem motorItem("Motor Enable", &motorEnabled, false);
static NumericMenuItem speedItem("Speed", &motorSpeed, false);

static MenuItem* settingsMenuItems[] = {
    &motorItem,
    &speedItem
};

// Important: parent pointer = &mainMenu (links to parent)
static Menu settingsMenu(settingsMenuItems, 2, &mainMenu, "Settings");
```

**Automatic RETURN Item**: MenuNavigator automatically adds a "< Return" item to submenus.

### Navigation Flow

1. Main menu displays: "Reset", "Diagnostics", "Settings >"
2. Select "Settings >" → Navigates to settings submenu
3. Settings menu displays: "Motor Enable", "Speed", "< Return"
4. Select "< Return" → Navigates back to main menu

---

## 4. Menu Values (In-Memory Only)

**Goal**: Understand that menu item values are volatile; no EEPROM or persistence is provided by the menu system.

### Menu Values Are Volatile

Per spec FR-021, the menu system does **not** provide EEPROM or other persistent storage. All menu item values (boolean, numeric, string, list selection) are in-memory only and reset on power cycle. To persist values, the application may write them in the root menu callback (e.g. to EEPROM or flash) when it receives `"id|value"` payloads; that logic is outside the menu system.

---

## 5. Integration into Main Loop

**Goal**: Integrate menu system into existing ExperimentalBoard main loop.

### Root menu callback (single handler, payload "id|value")

Only the **root menu** registers a callback. The callback has signature `void (const char* payload)`. The payload is the string `"id|value"`: the first part is the item id (as string), the second is the confirmed value (e.g. `"ON"`, `"123"`, option text, or empty for actions), separated by a pipe.

```cpp
void onMenuActivity(const char* payload) {
    // Parse "id|value" — find first '|', split
    const char* p = strchr(payload, '|');
    if (!p) return;
    uint16_t id = (uint16_t) atoi(payload);  // or parse id from payload
    const char* value = p + 1;               // value part after '|'
    if (id == 100) { /* action: reset */ }
    else if (id == 101) { /* boolean: value is "ON" or "OFF" */ }
    else if (id == 102) { /* numeric: value is "123" etc. */ }
    // ...
}

// When building the root menu:
rootMenu.setOnMenuActivity(onMenuActivity);  // or pass in constructor
```

### In ExperimentalBoard Class

```cpp
// ExperimentalBoard.hpp
class ExperimentalBoard {
private:
    InfoDisplayRender display;
    GPIOInputDevice input;  // Concrete InputDevice implementation
    MenuNavigator menuNavigator;
    
    // ... other components
    
public:
    ExperimentalBoard();
    void setup();
    void loop();
};
```

### In ExperimentalBoard Constructor

```cpp
ExperimentalBoard::ExperimentalBoard()
    : display(),
      input(UP_PIN, DOWN_PIN, SELECT_PIN),
      menuNavigator(&mainMenu, &input, &display)
{
    // Constructor initializations
}
```

### In setup()

```cpp
void ExperimentalBoard::setup() {
    // Initialize display
    display.init();
    
    // ... other setup
}
```

### In loop()

```cpp
void ExperimentalBoard::loop() {
    // Update input device (debouncing, long-press detection)
    input.update();
    
    // Update menu navigator (handle navigation, editing)
    bool menuNeedsRedraw = menuNavigator.update();
    
    // Render menu if changed
    if (menuNeedsRedraw) {
        menuNavigator.render();
    }
    
    // ... other loop tasks
}
```

**Performance**: Menu update+render completes in <5ms, leaving ≥5ms for other tasks (meets ≥100Hz loop goal).

---

## 6. Complete Example

Here's a complete, runnable example:

```cpp
#include <Arduino.h>
#include "Menu/Menu.hpp"
#include "Menu/MenuNavigator.hpp"
#include "Menu/ActionMenuItem.hpp"
#include "Menu/BooleanMenuItem.hpp"
#include "Menu/NumericMenuItem.hpp"
#include "Menu/StringMenuItem.hpp"
#include "Menu/ListMenuItem.hpp"
#include "Menu/SubmenuItem.hpp"
#include "Display/InfoDisplayRender.hpp"

// Pin definitions
#define UP_PIN 12
#define DOWN_PIN 14
#define SELECT_PIN 27

// Global state variables
static bool motorEnabled = false;
static int16_t motorSpeed = 100;
static float sensorThreshold = 12.5;
static const char* motorModes[] = { "Off", "Slow", "Fast" };
static uint8_t selectedMode = 0;

// Callback functions
void resetSystem() {
    Serial.println("System reset!");
}

void runDiagnostics() {
    Serial.println("Running diagnostics...");
}

// ===== MAIN MENU =====
static ActionMenuItem resetItem("Reset", &resetSystem);
static ActionMenuItem diagnosticsItem("Diagnostics", &runDiagnostics);

// Submenu forward declaration
static Menu settingsMenu;

static SubmenuItem settingsSubmenuItem("Settings", &settingsMenu);

// String item needs a writable buffer (17 bytes: 16 chars + null)
static char deviceNameBuffer[17] = "ESP32-001";

static MenuItem* mainMenuItems[] = {
    &resetItem,
    &diagnosticsItem,
    &settingsSubmenuItem
};

static Menu mainMenu(mainMenuItems, 3, nullptr, "Main Menu");

// ===== SETTINGS SUBMENU =====
static BooleanMenuItem motorItem("Motor Enable", &motorEnabled);
static NumericMenuItem speedItem("Speed", &motorSpeed);
static NumericMenuItem thresholdItem("Threshold", &sensorThreshold);
static ListMenuItem modeItem("Mode", motorModes, 3, &selectedMode);
static StringMenuItem nameItem("Device", deviceNameBuffer, true);  // caseInsensitive

static MenuItem* settingsMenuItems[] = {
    &motorItem,
    &speedItem,
    &thresholdItem,
    &modeItem,
    &nameItem
};

// Link to parent
static Menu settingsMenu(settingsMenuItems, 5, &mainMenu, "Settings");

// ===== INPUT & DISPLAY =====
static InfoDisplayRender display;
static GPIOInputDevice input(UP_PIN, DOWN_PIN, SELECT_PIN);
static MenuNavigator menuNavigator(&mainMenu, &input, &display);

// ===== ARDUINO SETUP & LOOP =====
void setup() {
    Serial.begin(115200);
    
    // Initialize display
    display.init();
    
    Serial.println("Menu system initialized!");
}

void loop() {
    // Update input
    input.update();
    
    // Update menu navigator
    bool needsRedraw = menuNavigator.update();
    
    // Render if changed
    if (needsRedraw) {
        menuNavigator.render();
    }
    
    // Other tasks here
    delay(1);  // Small delay to maintain ~100Hz loop (Constitution allows during loop)
}
```

**Result**: Fully functional 2-level menu system!

---

## Tips & Best Practices

### 1. Memory Management
- Keep menu structures static (global or file-scope) for zero dynamic allocation
- Limit menu depth to 3 levels to avoid stack overflow
- Use short menu item names (≤12 chars) for display readability

### 2. Callback Design
- Callbacks should complete in <10ms (non-blocking)
- For long operations, set a flag and process in separate state machine
- Example:
  ```cpp
  static bool calibrationRequested = false;
  
  void calibrateSensors() {
      calibrationRequested = true;  // Set flag, return immediately
  }
  
  void loop() {
      menuNavigator.update();
      
      if (calibrationRequested) {
          // Perform one step of calibration per loop
          performCalibrationStep();
          if (calibrationComplete()) {
              calibrationRequested = false;
          }
      }
  }
  ```

### 3. Display Layout
- Keep menu item names concise (≤10 chars ideal)
- Test with maximum value length to ensure no overflow
- Use title strings to provide context ("Settings", "Advanced", etc.)

### 4. Input Device
- When physical buttons are added, implement debouncing in InputDevice::update()
- Recommended debounce period: 50ms
- Test long-press threshold (750ms) for comfortable UX

---

## 7. Optional — String-based menu definition (FR-026)

You can define the full menu (including submenus) as a static string in source and parse it at init. Format is line-based with indentation for hierarchy; see [menu-format.md](menu-format.md).

### API

- **MenuParser::parse(const char* def, IMenuBuilder* builder)** — Parse definition in RAM; returns true on success.
- **MenuParser::parseFromProgmem(const char* defProgmem, IMenuBuilder* builder)** — Parse definition in PROGMEM (ESP32/ESP8266/AVR); reads into a temporary buffer then parses.
- **DefaultMenuBuilder** — Implements `IMenuBuilder`; allocates Menu and MenuItem with `new` (minimal heap). Caps: 56 items, 14 menus, 16 options per Select, 384-byte string buffer. Call **getRootMenu()** after parse; **hadError()** indicates capacity or invalid state.

### Example

1. Store the menu string (e.g. in PROGMEM):

   ```cpp
   static const char MENU_DEF[] PROGMEM =
       "Menu, 1, \"Main Menu\"\n"
       "  Submenu, 20, \"Settings\"\n"
       "    Action, 10, \"Option A\"\n"
       "    Toggle, 12, \"Motor enable\"\n"
       "    MultiInteger, 13, \"Time\", 0, 23, \":\", 0, 59, \":\", 0, 59, \"\"\n"
       "    Select, 15, \"Motor mode\"\n"
       "      Option, \"Off\"\n"
       "      Option, \"Fast\"\n"
       "  Submenu, 22, \"About\"\n"
       "    Label, 24, \"Version 1.0\"\n"
       "  Action, 23, \"Exit\"\n";
   ```

2. Parse at setup and attach:

   ```cpp
   DefaultMenuBuilder builder;
   if (MenuParser::parseFromProgmem(MENU_DEF, &builder) && !builder.hadError()) {
       Menu* root = builder.getRootMenu();
       if (root) {
           root->setOnMenuActivity(onMenuActivity);
           root->setItemValueById(12, "OFF");
           navigatorOrBoard->setMenu(root, &input);
       }
   }
   ```

3. Use the same **id|value** callback and **setItemValueById** as with hand-built menus. IDs in the string must match the IDs you handle in the callback.

### Keywords (see menu-format.md)

Menu, Submenu, Action, Toggle, Integer, IntegerRanged, MultiInteger, Float, Select, Option, Text, TextUpper, Label. Indentation defines parent-child; first line is usually `Menu, id, "title"`.

---

## Troubleshooting

| Problem | Solution |
|---------|----------|
| Menu items not displaying | Check that InfoDisplayRender::drawStringInverse() is implemented |
| Long-press not working | Verify InputDevice::getSelectPressDuration() returns correct value, check 750ms threshold |
| Submenu RETURN missing | MenuNavigator adds it automatically - check parent pointer is set correctly |
| Display flickering | Reduce render frequency, ensure update() returns false when no changes |
| Callback crashes | Check that callback is non-blocking, completes quickly, doesn't use delay() |

---

## Next Steps

- Implement concrete InputDevice for your hardware (GPIO buttons, joystick, etc.)
- Add InfoDisplayRender::drawStringInverse() method
- Define your application's menu structure
- Test persistence by power-cycling the board
- Proceed to task implementation phase (`/speckit.tasks`)

---

## Revision History

| Version | Date | Changes |
|---------|------|---------|
| 1.0 | 2026-01-18 | Initial quickstart guide |
