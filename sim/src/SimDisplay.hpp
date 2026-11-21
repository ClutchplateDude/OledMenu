#pragma once
#include <stdint.h>

#include "Display/InfoDisplayRender.hpp"  // OledMenu library
#include "OLEDDisplay.h"

// The real OLEDDisplay drawing core (fonts, strings, rects, the 128x64
// framebuffer) with the hardware I2C send replaced by a framebuffer
// hand-off: display() simply delivers the finished frame to the renderer.
class SimOLED : public OLEDDisplay
{
public:
    typedef void (*FrameFn)(const uint8_t* buffer, uint16_t width, uint16_t height);

    SimOLED(FrameFn onFrame) : _onFrame(onFrame)
    {
        setGeometry(GEOMETRY_128_64);
    }

    void display() override
    {
        if (_onFrame != nullptr && buffer != nullptr)
        {
            _onFrame(buffer, displayWidth, displayHeight);
        }
    }

protected:
    // No hardware to talk to: the "connection" always succeeds so that
    // OLEDDisplay::allocateBuffer() actually allocates the framebuffer.
    bool connect() override { return true; }

    // No command transport in the simulator.
    int getBufferOffset() override { return 0; }

private:
    FrameFn _onFrame;
};

// Menu-facing drawing surface backed by the simulated OLED.
class SimDisplay : public InfoDisplayRender
{
public:
    SimDisplay(SimOLED* oled) : InfoDisplayRender()
    {
        _display = oled;
    }
};
