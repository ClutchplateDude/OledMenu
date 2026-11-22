#pragma once
#include <stdint.h>
#include <stdio.h>

// Renders the 128x64 1bpp OLED framebuffer as terminal text-art: two pixel
// rows per character cell via Unicode half blocks, so the whole screen is
// 128 columns x 32 rows. Interactive mode repaints in place with ANSI
// escapes (never writing past the bottom line, so nothing scrolls); plain
// mode writes one frame to a stream for --dump/headless use.
class SimRenderer
{
public:
    static const int WIDTH  = 128;
    static const int HEIGHT = 64;
    static const int ROWS   = HEIGHT / 2;  // two pixel rows per character

    // Enable ANSI escapes + UTF-8 on the Windows console.
    // Returns false if the terminal cannot do in-place updates.
    static bool enableAnsi();

    // Frame callback wired to SimOLED::display().
    void frame(const uint8_t* buffer, uint16_t width, uint16_t height);

    // In-place repaint (interactive). footer is written under the frame.
    void paintInteractive(const char* footer);

    // Write the last frame (plus footer) to a stream, no ANSI.
    void paintPlain(FILE* out, const char* footer);

    // Write the last frame as plain ASCII ('#' = pixel on, one char per
    // pixel) - the most readable form for debugging glyph-level issues.
    void paintAscii(FILE* out, const char* footer);

    bool hasFrame() const { return _hasFrame; }

private:
    char _rows[ROWS][WIDTH * 3 + 1];  // UTF-8 half-block cells
    uint8_t _frame[WIDTH * HEIGHT / 8];  // raw 1bpp copy of the last frame
    bool _hasFrame  = false;
    bool _painted   = false;
};
