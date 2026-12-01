#ifndef ROTARYENCODER_HPP
#define ROTARYENCODER_HPP

#include <Arduino.h>
#include "InputDevice.hpp"

// Long-press threshold constant (750ms)
#define LONG_PRESS_THRESHOLD_MS 750

// Quadrature transition table indexed by (previous state << 2) | state,
// state being (CLK << 1) | DT: +1 for a forward step, -1 for backward, 0
// for no change or an impossible jump (both lines at once). The cycle
// 11 -> 10 -> 00 -> 01 -> 11 (CLK falls while DT is low) is forward, the
// convention of the earlier edge-counting decoder. File-static: the
// header is included from several translation units.
static const int8_t ROTARY_TRANSITIONS[16] = {
     0,  1, -1,  0,   // from 00: to 00, 01, 10, 11
    -1,  0,  0,  1,   // from 01
     1,  0,  0, -1,   // from 10
     0, -1,  1,  0};  // from 11

/**
 * Rotary encoder input device
 *
 * Provides UP, DOWN, and SELECT button signals with short-press and long-press detection.
 *
 * Decoding: CLK and DT form a 2-bit Gray code and one detent is one full
 * cycle through its four states. Every poll looks up the transition from
 * the previously sampled state in ROTARY_TRANSITIONS: +1 for a forward
 * step, -1 for backward, 0 for no change or an impossible jump (both lines
 * at once - a transition skipped during a long loop stall). A count is
 * emitted per four net steps, i.e. per completed detent, so:
 *   - contact bounce is a step followed by its inverse and cancels out,
 *   - a bounce on DT cannot flip the direction (DT is never sampled "at
 *     the moment" CLK moves; both lines carry the state),
 *   - wiggling the shaft between detents never counts,
 *   - no time-based debounce is needed, which makes the decoder tolerant
 *     of slow polling.
 * Forward (UP) is the direction in which CLK falls while DT is low, the
 * convention of the earlier edge-counting decoder.
 *
 * USAGE: Call realTimeUpdate() every loop iteration, then query button states
 *
 * Pre-condition: None
 * Post-condition: Button states updated, ready for queries
 * Call frequency: Every main loop iteration (≥100Hz), and faster than the
 *                shaft can move a quarter cycle
 */
class RotaryEncoder : public InputDevice
{
  private:
    static const uint32_t SWITCH_DEBOUNCE_MS = 20;

    uint8_t _clockPin;
    uint8_t _dataPin;
    uint8_t _switchPin;

    uint8_t _pinState;      // last sampled (CLK << 1) | DT
    int8_t _cycleProgress;  // net forward steps since the last count
    int _encoderCount;      // completed detents, + forward / - backward

    bool _currentSwitchState;  // committed debounced state
    bool _switchDebounceCandidate;
    uint32_t _switchDebounceStartTime;
    uint32_t _switchPressStartTime;

    // Samples the two lines and folds the transition into the count.
    void sampleEncoder()
    {
        const uint8_t state = (digitalRead(_clockPin) == HIGH ? 2 : 0)
                            | (digitalRead(_dataPin) == HIGH ? 1 : 0);
        _cycleProgress += ROTARY_TRANSITIONS[(_pinState << 2) | state];
        _pinState = state;
        if (_cycleProgress >= 4)
        {
            _cycleProgress -= 4;
            _encoderCount++;
        }
        else if (_cycleProgress <= -4)
        {
            _cycleProgress += 4;
            _encoderCount--;
        }
    }

  public:
    RotaryEncoder(uint8_t clockPin, uint8_t dataPin, uint8_t switchPin) : _clockPin(clockPin), _dataPin(dataPin), _switchPin(switchPin)
    {
        pinMode(_clockPin, INPUT_PULLUP);
        pinMode(_dataPin, INPUT_PULLUP);
        pinMode(_switchPin, INPUT_PULLUP);
        _pinState = (digitalRead(_clockPin) == HIGH ? 2 : 0)
                  | (digitalRead(_dataPin) == HIGH ? 1 : 0);
        _cycleProgress = 0;
        _encoderCount = 0;
        bool initialSwitch = digitalRead(_switchPin);
        _currentSwitchState     = initialSwitch;
        _switchDebounceCandidate = initialSwitch;
        _switchDebounceStartTime = millis();
    }

    virtual void realTimeUpdate() override
    {
        sampleEncoder();

        // Debounce switch: commit only when the new value has been stable for SWITCH_DEBOUNCE_MS
        uint32_t now = millis();
        bool switchPinState = digitalRead(_switchPin);
        if (switchPinState == _switchDebounceCandidate)
        {
            if ((now - _switchDebounceStartTime >= SWITCH_DEBOUNCE_MS) && (_switchDebounceCandidate != _currentSwitchState))
            {
                _currentSwitchState = _switchDebounceCandidate;
                if (_currentSwitchState == LOW)
                {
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
     * Returns: true once per detent turned forward, false otherwise
     * Thread safety: Main loop only (not ISR-safe)
     */
    virtual bool isUpPressed() override
    {
        if (_encoderCount > 0)
        {
            _encoderCount--;
            return true;
        }
        return false;
    };

    /**
     * Check if DOWN button is currently pressed
     *
     * Returns: true once per detent turned backward, false otherwise
     * Thread safety: Main loop only (not ISR-safe)
     */
    virtual bool isDownPressed() override
    {
        if (_encoderCount < 0)
        {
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
        return _currentSwitchState == LOW;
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
