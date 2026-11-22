#include "SimInput.hpp"

#include <conio.h>
#include <string.h>

#include "Arduino.h"

// -- KeyboardInput -----------------------------------------------------------

void KeyboardInput::update()
{
    // Auto-release a short click after ~80 ms.
    if (_autoReleaseAt != 0 && millis() >= _autoReleaseAt)
    {
        releaseSelect();
    }
}

void KeyboardInput::realTimeUpdate()
{
    while (_kbhit())
    {
        int c = _getch();
        if (c == 0 || c == 0xE0)
        {
            // Extended key: the next code identifies the key.
            if (_kbhit())
            {
                switch (_getch())
                {
                    case 72: _upPulse = true; break;    // Up arrow
                    case 80: _downPulse = true; break;  // Down arrow
                    default: break;
                }
            }
            continue;
        }
        switch (c)
        {
            case 'u': _upPulse = true; break;
            case 'd': _downPulse = true; break;
            case 'j': pressSelect(); break;
            case 'k': releaseSelect(); break;
            case 's':
            case '\r': pressSelect(); _autoReleaseAt = millis() + 80; break;
            case 'r': _reload = true; break;
            case 'q':
            case 27: _quit = true; break;
            default: break;
        }
    }
}

bool KeyboardInput::isUpPressed()
{
    bool p = _upPulse;
    _upPulse = false;
    return p;
}

bool KeyboardInput::isDownPressed()
{
    bool p = _downPulse;
    _downPulse = false;
    return p;
}

bool KeyboardInput::isSelectPressed()
{
    return _selectHeld;
}

uint32_t KeyboardInput::getSelectPressDuration()
{
    return _selectHeld ? (uint32_t) (millis() - _selectPressStart) : 0;
}

void KeyboardInput::pressSelect()
{
    if (!_selectHeld)
    {
        _selectHeld = true;
        _selectPressStart = millis();
        _autoReleaseAt = 0;
    }
}

void KeyboardInput::releaseSelect()
{
    _selectHeld = false;
    _autoReleaseAt = 0;
}

// -- ScriptedInput -----------------------------------------------------------

void ScriptedInput::realTimeUpdate()
{
    if (_done || millis() < _nextAt)
    {
        return;
    }
    if (_index >= strlen(_script))
    {
        _done = true;
        return;
    }
    uint32_t wait = 60;
    switch (_script[_index++])
    {
        case 'u': _upPulse = true; break;
        case 'd': _downPulse = true; break;
        case 's':
            if (!_selectHeld)
            {
                _selectHeld = true;
                _selectPressStart = millis();
            }
            break;
        case 'x': _selectHeld = false; break;
        case '.': wait = 100; break;
        case 'R': _reload = true; break;
        case 'q': _quit = true; _done = true; return;
        default: break;
    }
    _nextAt = millis() + wait;
}

bool ScriptedInput::isUpPressed()
{
    bool p = _upPulse;
    _upPulse = false;
    return p;
}

bool ScriptedInput::isDownPressed()
{
    bool p = _downPulse;
    _downPulse = false;
    return p;
}

bool ScriptedInput::isSelectPressed()
{
    return _selectHeld;
}

uint32_t ScriptedInput::getSelectPressDuration()
{
    return _selectHeld ? (uint32_t) (millis() - _selectPressStart) : 0;
}
