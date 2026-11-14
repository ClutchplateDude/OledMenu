#ifndef INPUTDEVICE_HPP
#define INPUTDEVICE_HPP

#include <Arduino.h>

// Long-press threshold constant (750ms)
#define LONG_PRESS_THRESHOLD_MS 750

/**
 * Abstract interface for menu input device
 * 
 * Provides UP, DOWN, and SELECT button signals with short-press and long-press detection.
 * Concrete implementations handle hardware-specific button reading and debouncing.
 * 
 * USAGE: Call update() every loop iteration, then query button states
 */
class InputDevice {
public:
    virtual ~InputDevice() {}
    
    /**
     * Update input state - MUST be called every loop iteration
     * 
     * Performs debouncing, press/release detection, and duration tracking.
     * Non-blocking - completes in <100μs typical.
     * 
     * Pre-condition: None
     * Post-condition: Button states updated, ready for queries
     * Call frequency: Every main loop iteration (≥100Hz)
     */
     virtual void update() = 0;

     /**
     * Real-time update input state - MUST be called every loop iteration
     */
     virtual void realTimeUpdate() = 0;
    
    /**
     * Check if UP button is currently pressed
     * 
     * Returns: true if UP button held down, false otherwise
     * Thread safety: Main loop only (not ISR-safe)
     */
    virtual bool isUpPressed() = 0;
    
    /**
     * Check if DOWN button is currently pressed
     * 
     * Returns: true if DOWN button held down, false otherwise
     * Thread safety: Main loop only (not ISR-safe)
     */
    virtual bool isDownPressed() = 0;
    
    /**
     * Check if SELECT button is currently pressed
     * 
     * Returns: true if SELECT button held down, false otherwise
     * Thread safety: Main loop only (not ISR-safe)
     */
    virtual bool isSelectPressed() = 0;
    
    /**
     * Get duration SELECT button has been held
     * 
     * Returns: Milliseconds since SELECT first pressed (0 if not currently pressed)
     * Use: Compare to LONG_PRESS_THRESHOLD_MS to detect long-press
     * 
     * Example:
     *   if (input->getSelectPressDuration() >= LONG_PRESS_THRESHOLD_MS) {
     *       // Long-press detected
     *   }
     */
    virtual uint32_t getSelectPressDuration() = 0;
};

#endif // INPUTDEVICE_HPP
