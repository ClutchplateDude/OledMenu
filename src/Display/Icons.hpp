#pragma once
#include <Arduino.h>
#include <String.h>
#include "fonts128x64.h"
#include "../libs/MappedDict/MappedDict.hpp"

enum IconType
{
    ICON_TYPE_LED_SIDE,  // KL - BoardSymbols
    ICON_TYPE_LED_TOP,   // NO - BoardSymbols

    ICON_TYPE_RELAY_A,     // AB - BoardSymbols
    ICON_TYPE_RELAY_B,     // PQ - BoardSymbols
    ICON_TYPE_RELAY_C,     // RS - BoardSymbols
    ICON_TYPE_RELAY_D,     // \] - BoardSymbols
    ICON_TYPE_RELAY_E,     // XY - Comms
    ICON_TYPE_TIMER_ANIM,  // OPQRSTUV- Comms
    ICON_TYPE_COMM_ANIM,   // WCDEF- Comms

    ICON_TYPE_STEPPER_CW_ANIM, // MCDEF- Comms
    ICON_TYPE_STEPPER_CCW_ANIM, // MGHIJ- Comms

    ICON_TYPE_CHECKMARK_SMALL,   // Z[ - Comms
    ICON_TYPE_CHECKMARK_MEDIUM,  // Z[ - BoardSymbols
    ICON_TYPE_SQUARE_CHECK,      // XY - BoardSymbols
    ICON_TYPE_ROUNDED_CHECK,     // TU - BoardSymbols
    ICON_TYPE_LABELLED_CHECK,    // VW - BoardSymbols

    ICON_TYPE_ARROW_LEFT_SMALL,   // \ - Comms
    ICON_TYPE_ARROW_UP_SMALL,     // ] - Comms
    ICON_TYPE_ARROW_RIGHT_SMALL,  // ^ - Commn
    ICON_TYPE_ARROW_DOWN_SMALL,   // _ - Comms

    ICON_TYPE_ARROW_LEFT_MEDIUM,   // c - Comms
    ICON_TYPE_ARROW_UP_MEDIUM,     // d - Comms
    ICON_TYPE_ARROW_RIGHT_MEDIUM,  // e - Commn
    ICON_TYPE_ARROW_DOWN_MEDIUM,   // f - Comms

    ICON_TYPE_ARROW_LEFT_LARGE,   // e - BoardSymbols
    ICON_TYPE_ARROW_UP_LARGE,     // d - BoardSymbols
    ICON_TYPE_ARROW_RIGHT_LARGE,  // c - BoardSymbols
    ICON_TYPE_ARROW_DOWN_LARGE,   // f - BoardSymbols

    ICON_TYPE_ARROW_LEFT_RIGHT_A,       // B - Comms
    ICON_TYPE_ARROW_LEFT_RIGHT_DIAG_A,  // I
    ICON_TYPE_ARROW_LEFT_RIGHT_DIAG_B,  // J

    ICON_TYPE_CHIP_SMALL,   //K - Comms
    ICON_TYPE_CHIP_MEDIUM,  // L - Comms

    ICON_TYPE_CHAT_BUBBLE, // G - Commm
    ICON_TYPE_RSS_SMALL,  // A - Comms

    ICON_TYPE_BLUETOOTH_SMALL,   // ` - Comms
    ICON_TYPE_BLUETOOTH_MEDIUM,  // ^ - BoardSymbols
    ICON_TYPE_BLUETOOTH_LARGE,   // _ - BoardSymbols

    ICON_TYPE_BLUETOOTH_BUTTON,          // h - BoardSymbols
    ICON_TYPE_BLUETOOTH_BUTTON_INVERSE,  // g - BoardSymbols

    ICON_TYPE_WIFI_SMALL,   // a - Comms
    ICON_TYPE_WIFI_MEDIUM,  // ` - BoardSymbols

    ICON_TYPE_WARNING_SIGN,   // a - BoardSymbols
    ICON_TYPE_WARNING_SMALL,  // b - Comms
    ICON_TYPE_STOP_SIGN,      // b - BoardSymbols7

    ICON_TYPE_ROTATE_RIGHT,  // g - Comms
    ICON_TYPE_ROTATE_LEFT,   // h - Comms

    ICON_TYPE_PLAY_RIGHT,  // i - Comms
    ICON_TYPE_PLAY_LEFT,   // m - Comms
    ICON_TYPE_PAUSE,       // j - Comms
    ICON_TYPE_STOP,        // k - Comms
};

struct IconTypeData {
    const uint8_t *charFont;
    const char *frameChars;
};

extern const MappedDict<IconType, IconTypeData> iconTypeLookupTable;

extern IconTypeData getIconData(IconType iconType);
