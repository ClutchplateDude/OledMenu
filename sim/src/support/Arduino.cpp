// Host-side implementations backing the simulator's Arduino.h. Wall-clock
// millis()/delay()/yield() live in HostTime.cpp (they need windows.h,
// which must not meet the Arduino headers here).
#include "Arduino.h"

#include <stdio.h>

SimSerial Serial;

// Digital pin double (see Arduino.h). api/Common.h declares the pin
// functions with C linkage, so the definitions match.
static int pinLevels[FAKE_PIN_COUNT];
static int pinModes[FAKE_PIN_COUNT];

void fake_resetPins()
{
    for (int i = 0; i < FAKE_PIN_COUNT; i++)
    {
        pinLevels[i] = HIGH;
        pinModes[i] = -1;
    }
}

int fake_pinMode(uint8_t pin)
{
    return pin < FAKE_PIN_COUNT ? pinModes[pin] : -1;
}

extern "C" {

void pinMode(pin_size_t pin, PinMode mode)
{
    if (pin < FAKE_PIN_COUNT)
        pinModes[pin] = (int) mode;
}

PinStatus digitalRead(pin_size_t pin)
{
    return (pin < FAKE_PIN_COUNT && pinLevels[pin]) ? HIGH : LOW;
}

void digitalWrite(pin_size_t pin, PinStatus status)
{
    if (pin < FAKE_PIN_COUNT)
        pinLevels[pin] = (status == HIGH);
}

}  // extern "C"

size_t Print::write(const char* str)
{
    size_t n = 0;
    while (*str)
    {
        write((uint8_t) *str++);
        n++;
    }
    return n;
}

size_t Print::print(const char* str)
{
    return write(str);
}

size_t Print::println(const char* str)
{
    size_t n = write(str);
    write((uint8_t) '\n');
    return n + 1;
}

// Non-ISO conversions String.cpp expects from the AVR world.
extern "C" {

char* itoa(int value, char* str, int radix)
{
    sprintf(str, radix == 10 ? "%d" : "%x", value);
    return str;
}

char* ltoa(long value, char* str, int radix)
{
    sprintf(str, radix == 10 ? "%ld" : "%lx", value);
    return str;
}

char* ultoa(unsigned long value, char* str, int radix)
{
    sprintf(str, radix == 10 ? "%lu" : "%lx", value);
    return str;
}

char* utoa(unsigned value, char* str, int radix)
{
    sprintf(str, radix == 10 ? "%u" : "%x", value);
    return str;
}

char* dtostrf(double val, signed char width, unsigned char prec, char* sout)
{
    sprintf(sout, "%*.*f", width, prec, val);
    return sout;
}

}  // extern "C"
