#ifndef MOCKINPUTDEVICE_HPP
#define MOCKINPUTDEVICE_HPP

#include "InputDevice.hpp"

/**
 * Mock input device for testing without physical buttons
 * 
 * Simulates button presses - useful for initial testing
 * Replace with GPIOInputDevice when hardware buttons are available
 */
class MockInputDevice : public InputDevice {
private:
    bool upPressed;
    bool downPressed;
    bool selectPressed;
    uint32_t selectPressStartTime;
    uint32_t upPressStartTime;
    uint32_t downPressStartTime;
    bool selectWasPressedLastFrame;
    bool upWasPressedLastFrame;
    bool downWasPressedLastFrame;
    
public:
    MockInputDevice()
        : upPressed(false), downPressed(false), selectPressed(false),
          selectPressStartTime(0), upPressStartTime(0), downPressStartTime(0),
          selectWasPressedLastFrame(false), upWasPressedLastFrame(false), downWasPressedLastFrame(false) {
    }
    
    void realTimeUpdate() override {
        // Nothing to do for a simulated device.
    }

    void update() override {
        // Handle UP button auto-release after 100ms
        if (upPressed) {
            if (!upWasPressedLastFrame) {
                // Just pressed - start timer
                upPressStartTime = millis();
            } else if (upPressStartTime != 0 && (millis() - upPressStartTime > 100)) {
                // 100ms has passed - auto-release
                upPressed = false;
                upPressStartTime = 0;
            }
        } else {
            // Button not pressed - reset timer
            upPressStartTime = 0;
        }
        upWasPressedLastFrame = upPressed;
        
        // Handle DOWN button auto-release after 100ms
        if (downPressed) {
            if (!downWasPressedLastFrame) {
                // Just pressed - start timer
                downPressStartTime = millis();
            } else if (downPressStartTime != 0 && (millis() - downPressStartTime > 100)) {
                // 100ms has passed - auto-release
                downPressed = false;
                downPressStartTime = 0;
            }
        } else {
            // Button not pressed - reset timer
            downPressStartTime = 0;
        }
        downWasPressedLastFrame = downPressed;
        
        // Handle SELECT button - track for long-press detection
        if (selectPressed) {
            if (!selectWasPressedLastFrame) {
                // Just pressed - start timer
                selectPressStartTime = millis();
            } else if (selectPressStartTime != 0 && (millis() - selectPressStartTime > 100)) {
                // 100ms has passed - auto-release
                selectPressed = false;
                selectPressStartTime = 0;
            }
        } else {
            // Button not pressed - reset timer
            if (selectWasPressedLastFrame) {
                // Just released
                selectPressStartTime = 0;
            }
        }
        selectWasPressedLastFrame = selectPressed;
    }
    
    bool isUpPressed() override {
        return upPressed;
    }
    
    bool isDownPressed() override {
        return downPressed;
    }
    
    bool isSelectPressed() override {
        return selectPressed;
    }
    
    uint32_t getSelectPressDuration() override {
        if (selectPressStartTime == 0) {
            return 0;
        }
        return millis() - selectPressStartTime;
    }
    
    // Helper methods for testing - call these to simulate button presses
    void simulateUp(bool pressed) { upPressed = pressed; }
    void simulateDown(bool pressed) { downPressed = pressed; }
    void simulateSelect(bool pressed) { selectPressed = pressed; }
};

#endif // MOCKINPUTDEVICE_HPP
