#include "Icons.hpp"

#define ARRAY_SIZE(x) (sizeof(x) / sizeof(x[0]))

const MappedDict<IconType, IconTypeData>::DictEntry_t iconTypeLookupEntries[] = {
    {ICON_TYPE_LED_SIDE, {BoardSymbols, "KL"}},  // KL - BoardSymbols
    {ICON_TYPE_LED_TOP, {BoardSymbols, "NO"}},   // NO - BoardSymbols
    {ICON_TYPE_RELAY_A, {BoardSymbols, "AB"}},   // AB - BoardSymbols
    {ICON_TYPE_RELAY_B, {BoardSymbols, "PQ"}},   // PQ - BoardSymbols
    {ICON_TYPE_RELAY_C, {BoardSymbols, "RS"}},   // RS - BoardSymbols
    {ICON_TYPE_RELAY_D, {BoardSymbols, "\\]"}},   // \] - BoardSymbols
    {ICON_TYPE_RELAY_E, {CommSymbols, "XY"}},    // XY - Comms

    {ICON_TYPE_TIMER_ANIM, {CommSymbols, "WOPQRSTUV"}},  // WPQRSTUV- Comms
    {ICON_TYPE_COMM_ANIM, {CommSymbols, "WCDEF"}},      // WCDEF- Comms

    {ICON_TYPE_STEPPER_CW_ANIM, {BoardSymbols, "MCDEF"}},  // MCDEF- Comms
    {ICON_TYPE_STEPPER_CCW_ANIM, {BoardSymbols, "MGHIJ"}},  // MGHIJ- Comms

    {ICON_TYPE_CHECKMARK_SMALL, {CommSymbols, "Z["}},    // Z[ - Comms
    {ICON_TYPE_CHECKMARK_MEDIUM, {BoardSymbols, "Z["}},  // Z[ - BoardSymbols
    {ICON_TYPE_SQUARE_CHECK, {BoardSymbols, "XY"}},      // XY - BoardSymbols
    {ICON_TYPE_ROUNDED_CHECK, {BoardSymbols, "TU"}},     // TU - BoardSymbols
    {ICON_TYPE_LABELLED_CHECK, {BoardSymbols, "VW"}},    // VW - BoardSymbols

    
    {ICON_TYPE_SQUARE_CHECK, {BoardSymbols, "XY"}},      // XY - BoardSymbols
    {ICON_TYPE_ROUNDED_CHECK, {BoardSymbols, "TU"}},     // TU - BoardSymbols
    {ICON_TYPE_LABELLED_CHECK, {BoardSymbols, "VW"}},    // VW - BoardSymbols
    
    {ICON_TYPE_ARROW_LEFT_SMALL, {CommSymbols, "\\"}},  // \ - Comms
    {ICON_TYPE_ARROW_UP_SMALL, {CommSymbols, "]"}},     // ] - Comms
    {ICON_TYPE_ARROW_RIGHT_SMALL, {CommSymbols, "^"}},  // ^ - Commn
    {ICON_TYPE_ARROW_DOWN_SMALL, {CommSymbols, "_"}},   // _ - Comms

    {ICON_TYPE_ARROW_LEFT_MEDIUM, {CommSymbols, "c"}},   // c - Comms
    {ICON_TYPE_ARROW_UP_MEDIUM, {CommSymbols, "d"}},     // d - Comms
    {ICON_TYPE_ARROW_RIGHT_MEDIUM, {CommSymbols, "e"}},  // e - Commn
    {ICON_TYPE_ARROW_DOWN_MEDIUM, {CommSymbols, "f"}},   // f - Comms

    {ICON_TYPE_ARROW_LEFT_LARGE, {BoardSymbols, "e"}},   // e - BoardSymbols
    {ICON_TYPE_ARROW_UP_LARGE, {BoardSymbols, "d"}},     // d - BoardSymbols
    {ICON_TYPE_ARROW_RIGHT_LARGE, {BoardSymbols, "c"}},  // c - BoardSymbols
    {ICON_TYPE_ARROW_DOWN_LARGE, {BoardSymbols, "f"}},   // f - BoardSymbols

    {ICON_TYPE_ARROW_LEFT_RIGHT_A, {CommSymbols, "B"}},       // B - Comms
    {ICON_TYPE_ARROW_LEFT_RIGHT_DIAG_A, {CommSymbols, "I"}},  // I
    {ICON_TYPE_ARROW_LEFT_RIGHT_DIAG_B, {CommSymbols, "J"}},  // J

    {ICON_TYPE_CHIP_SMALL, {CommSymbols, "K"}},   //K - Comms
    {ICON_TYPE_CHIP_MEDIUM, {CommSymbols, "L"}},  // L - Comms

    {ICON_TYPE_CHAT_BUBBLE, {CommSymbols, "G"}},  // G - Commm
    {ICON_TYPE_RSS_SMALL, {CommSymbols, "A"}},    // A - Comms

    {ICON_TYPE_BLUETOOTH_SMALL, {CommSymbols, "`"}},    // ` - Comms
    {ICON_TYPE_BLUETOOTH_MEDIUM, {BoardSymbols, "^"}},  // ^ - BoardSymbols
    {ICON_TYPE_BLUETOOTH_LARGE, {BoardSymbols, "_"}},   // _ - BoardSymbols

    {ICON_TYPE_BLUETOOTH_BUTTON, {BoardSymbols, "h"}},          // h - BoardSymbols
    {ICON_TYPE_BLUETOOTH_BUTTON_INVERSE, {BoardSymbols, "g"}},  // g - BoardSymbols

    {ICON_TYPE_WIFI_SMALL, {CommSymbols, "a"}},    // a - Comms
    {ICON_TYPE_WIFI_MEDIUM, {BoardSymbols, "`"}},  // ` - BoardSymbols

    {ICON_TYPE_WARNING_SIGN, {BoardSymbols, "a"}},  // a - BoardSymbols
    {ICON_TYPE_WARNING_SMALL, {CommSymbols, "b"}},  // b - Comms
    {ICON_TYPE_STOP_SIGN, {BoardSymbols, "b"}},     // b - BoardSymbols7

    {ICON_TYPE_ROTATE_RIGHT, {CommSymbols, "g"}},  // g - Comms
    {ICON_TYPE_ROTATE_LEFT, {CommSymbols, "h"}},   // h - Comms

    {ICON_TYPE_PLAY_RIGHT, {CommSymbols, "i"}},  // i - Comms
    {ICON_TYPE_PLAY_LEFT, {CommSymbols, "m"}},   // m - Comms
    {ICON_TYPE_PAUSE, {CommSymbols, "j"}},       // j - Comms
    {ICON_TYPE_STOP, {CommSymbols, "k"}},        // k - Comms
};

const MappedDict<IconType, IconTypeData> iconTypeLookupTable(iconTypeLookupEntries, ARRAY_SIZE(iconTypeLookupEntries));

IconTypeData getIconData(IconType iconType)
{
    IconTypeData rtn;
    if (iconTypeLookupTable.tryGet(iconType, &rtn))
    {
        return rtn;
    }
    return IconTypeData {nullptr, nullptr};
}
