#pragma once
#include <stdint.h>

#include "Menu/InputDevice.hpp"  // OledMenu library

// Keyboard input for the simulator. Key mapping:
//   u / Up      one UP pulse
//   d / Down    one DOWN pulse
//   j           SELECT press (hold)
//   k           SELECT release
//   s / Enter   SELECT short click (press ~80 ms, auto-release)
//   r           reload the menu definition file
//   q / Esc     quit
// Long-press works for real: press j, wait >750 ms, press k.
class KeyboardInput : public InputDevice
{
public:
    void update() override;
    void realTimeUpdate() override;
    bool isUpPressed() override;
    bool isDownPressed() override;
    bool isSelectPressed() override;
    uint32_t getSelectPressDuration() override;

    bool wantsReload() { bool r = _reload; _reload = false; return r; }
    bool wantsQuit() { return _quit; }

private:
    void pressSelect();
    void releaseSelect();

    bool _upPulse    = false;
    bool _downPulse  = false;
    bool _selectHeld = false;
    uint32_t _selectPressStart = 0;
    uint32_t _autoReleaseAt    = 0;  // 0 = no scheduled release
    bool _reload = false;
    bool _quit   = false;
};

// Scripted input for headless runs (--script):
//   u, d   pulse   s press-select   x release-select
//   .      wait ~100 ms             q quit
//   R      reload the menu definition file
// Characters are consumed every ~60 ms (a '.' adds ~40 ms more).
class ScriptedInput : public InputDevice
{
public:
    explicit ScriptedInput(const char* script)
        : _script(script), _nextAt(millis() + 60)
    {
    }

    void update() override {}
    void realTimeUpdate() override;
    bool isUpPressed() override;
    bool isDownPressed() override;
    bool isSelectPressed() override;
    uint32_t getSelectPressDuration() override;

    bool done() const { return _done; }
    bool wantsQuit() const { return _quit; }
    bool wantsReload() { bool r = _reload; _reload = false; return r; }

private:
    const char* _script;
    unsigned int _index = 0;
    uint32_t _nextAt;
    bool _upPulse    = false;
    bool _downPulse  = false;
    bool _selectHeld = false;
    uint32_t _selectPressStart = 0;
    bool _done = false;
    bool _quit = false;
    bool _reload = false;
};
