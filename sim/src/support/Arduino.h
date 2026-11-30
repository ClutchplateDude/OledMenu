// Host-side Arduino environment for the menu simulator: the real
// ArduinoCore-API String plus just enough core surface for the OLED
// driver's platform-independent drawing core to compile and run. Unlike the
// HandController's test double, millis()/delay() use the real wall clock,
// because long-press behaviour needs actual time to pass.
#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>

#include "api/Common.h"
#include "api/String.h"

// PROGMEM/pgm_read_byte/PSTR/F already come in through api/String.h, which
// pulls the vendored deprecated-avr-comp pgmspace.h. millis()/delay()/
// yield() are declared (C linkage) by api/Common.h and defined in
// HostTime.cpp.

template <typename T> inline T min(T a, T b) { return a < b ? a : b; }
template <typename T> inline T max(T a, T b) { return a > b ? a : b; }

// Minimal Arduino Print base: the OLED driver derives from it.
class Print {
public:
    virtual ~Print() {}
    virtual size_t write(uint8_t) = 0;
    virtual size_t write(const char* str);
    size_t print(const char* str);
    size_t println(const char* str);
};

// Serial double: keeps the last printed line for the renderer's status
// footer, so menu parse errors and activity logs stay visible without
// corrupting the in-place frame.
class SimSerial {
public:
    void begin(long baudrate) { (void) baudrate; }
    void print(const char* s) { _line += s; }
    void println(const char* s) { _line = s; }
    void print(const String& s) { _line += s; }
    void println(const String& s) { _line = s; }
    String lastLine() const { return _line; }
private:
    String _line = "";
};

extern SimSerial Serial;

// Digital pin double for host tests of pin-reading input devices: a test
// drives a pin with digitalWrite() and the device reads it back through
// digitalRead(). Pins idle HIGH, like a pulled-up input; pinMode only
// records the requested mode so a test can assert on it. Call
// fake_resetPins() before constructing the device.
#define FAKE_PIN_COUNT 64
void fake_resetPins();
int  fake_pinMode(uint8_t pin);  // last mode passed to pinMode, -1 if never
