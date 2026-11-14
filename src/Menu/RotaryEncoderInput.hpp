#ifndef ROTARYENCODER_HPP
#define ROTARYENCODER_HPP

#include <Arduino.h>
#include "InputDevice.hpp"

// Long-press threshold constant (750ms)
#define LONG_PRESS_THRESHOLD_MS 750

/**
 * Rotary encoder input device
 * 
 * Provides UP, DOWN, and SELECT button signals with short-press and long-press detection.
 * 
 * USAGE: Call update() every loop iteration, then query button states
 * 
 * Pre-condition: None
 * Post-condition: Button states updated, ready for queries
 * Call frequency: Every main loop iteration (≥100Hz)
 */
class RotaryEncoder : public InputDevice
{
  private:
    static const uint32_t CLOCK_DEBOUNCE_MS  = 2;
    static const uint32_t SWITCH_DEBOUNCE_MS = 20;

    uint8_t _clockPin;
    uint8_t _dataPin;
    uint8_t _switchPin;
    bool _currentClockState;   // committed debounced state (used for edge logic)
    bool _lastClockState;     // previous committed state (for edge detection)
    bool _clockDebounceCandidate;   // raw value we're considering
    uint32_t _clockDebounceStartTime; // when we first saw _clockDebounceCandidate
    bool _currentSwitchState;  // committed debounced state
    bool _switchDebounceCandidate;
    uint32_t _switchDebounceStartTime;
    int _encoderCount;
    bool _switchPressed;
    uint32_t _switchPressStartTime;

  public:
    RotaryEncoder(uint8_t clockPin, uint8_t dataPin, uint8_t switchPin) : _clockPin(clockPin), _dataPin(dataPin), _switchPin(switchPin)
    {
        pinMode(_clockPin, INPUT_PULLUP);
        pinMode(_dataPin, INPUT_PULLUP);
        pinMode(_switchPin, INPUT_PULLUP);
        bool initialClock  = digitalRead(_clockPin);
        bool initialSwitch = digitalRead(_switchPin);
        _currentClockState = initialClock;
        _lastClockState    = initialClock;
        _clockDebounceCandidate = initialClock;
        _clockDebounceStartTime = millis();
        _currentSwitchState     = initialSwitch;
        _switchDebounceCandidate = initialSwitch;
        _switchDebounceStartTime = millis();
        _encoderCount    = 0;
        _switchPressed   = false;
    }

    virtual void realTimeUpdate() override
    {
        uint32_t now = millis();
        // Debounce clock: commit only when the new value has been stable for CLOCK_DEBOUNCE_MS
        bool clockPinState = digitalRead(_clockPin);
        if (clockPinState == _clockDebounceCandidate)
        {
            if ((now - _clockDebounceStartTime >= CLOCK_DEBOUNCE_MS) && (_clockDebounceCandidate != _currentClockState))
            {
                _lastClockState     = _currentClockState;
                _currentClockState  = _clockDebounceCandidate;
                // Count only on committed high-to-low edge (falling edge of debounced clock)
                if (_currentClockState == LOW)
                {
                    bool currentDataState = digitalRead(_dataPin);
                    if (currentDataState == LOW)
                        _encoderCount++;
                    else
                        _encoderCount--;
                }
            }
        }
        else
        {
            _clockDebounceCandidate = clockPinState;
            _clockDebounceStartTime = now;
        }

        // Debounce switch: commit only when the new value has been stable for SWITCH_DEBOUNCE_MS
        bool switchPinState = digitalRead(_switchPin);
        if (switchPinState == _switchDebounceCandidate)
        {
            if ((now - _switchDebounceStartTime >= SWITCH_DEBOUNCE_MS) && (_switchDebounceCandidate != _currentSwitchState))
            {
                _currentSwitchState = _switchDebounceCandidate;
                if (_currentSwitchState == LOW)
                {
                    _switchPressed        = true;
                    _switchPressStartTime = now;
                }
            }
        }
        else
        {
            _switchDebounceCandidate = switchPinState;
            _switchDebounceStartTime = now;
        }
    }

    virtual void update() override
    {
    }
    /**
     * Check if UP button is currently pressed
     * 
     * Returns: true if UP button held down, false otherwise
     * Thread safety: Main loop only (not ISR-safe)
     */
    virtual bool isUpPressed() override
    {
        if (_encoderCount > 0)
        {
            Serial.println("RotaryEncoder::isUpPressed: UP pressed");
            _encoderCount--;
            return true;
        }
        return false;
    };

    /**
     * Check if DOWN button is currently pressed
     * 
     * Returns: true if DOWN button held down, false otherwise
     * Thread safety: Main loop only (not ISR-safe)
     */
    virtual bool isDownPressed() override
    {
        if (_encoderCount < 0)
        {
            Serial.println("RotaryEncoder::isDownPressed: DOWN pressed");
            _encoderCount++;
            return true;
        }
        return false;
    }

    /**
     * Check if SELECT button is currently pressed
     *
     * Returns: true while SELECT is held (LOW). Used for long-press detection in edit mode.
     * Thread safety: Main loop only (not ISR-safe)
     */
    virtual bool isSelectPressed() override
    {
        if (_currentSwitchState == LOW)
        {
            if (_switchPressed)
            {
                Serial.println("RotaryEncoder::isSelectPressed: SELECT pressed");
                _switchPressed = false;
            }
            return true;
        }
        return false;
    }

    /**
     * Get duration SELECT button has been held
     *
     * Returns: Milliseconds since SELECT first pressed (0 if not currently pressed)
     * Use: Compare to LONG_PRESS_THRESHOLD_MS to detect long-press
     */
    virtual uint32_t getSelectPressDuration() override
    {
        if (_currentSwitchState == LOW)
            return millis() - _switchPressStartTime;
        return 0;
    }
};

#endif  // ROTARYENCODER_HPP
