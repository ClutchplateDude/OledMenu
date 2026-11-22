#include "SimRenderer.hpp"

#include <windows.h>
#include <string.h>

// The Windows 10 console flag, absent from this toolchain's headers.
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif

namespace
{
    inline bool pixelOn(const uint8_t* buffer, uint16_t width, int x, int y)
    {
        return (buffer[x + (y / 8) * width] & (1 << (y % 8))) != 0;
    }

    // UTF-8 sequences for the four states of a two-pixel character cell.
    const char BLOCK_BOTH[]  = "\xE2\x96\x88";  // full block
    const char BLOCK_TOP[]   = "\xE2\x96\x80";  // upper half
    const char BLOCK_BOTTOM[] = "\xE2\x96\x84"; // lower half
}

bool SimRenderer::enableAnsi()
{
    // UTF-8 output + virtual terminal processing (in-place cursor moves).
    SetConsoleOutputCP(65001);
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (h == INVALID_HANDLE_VALUE || !GetConsoleMode(h, &mode))
    {
        return false;
    }
    mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    return SetConsoleMode(h, mode) != FALSE;
}

void SimRenderer::frame(const uint8_t* buffer, uint16_t width, uint16_t height)
{
    if (buffer == nullptr || width != WIDTH || height != HEIGHT)
    {
        return;
    }
    memcpy(_frame, buffer, sizeof(_frame));
    for (int r = 0; r < ROWS; r++)
    {
        const int yTop    = 2 * r;
        const int yBottom = 2 * r + 1;
        char* out = _rows[r];
        for (int x = 0; x < WIDTH; x++)
        {
            const bool top    = pixelOn(buffer, width, x, yTop);
            const bool bottom = pixelOn(buffer, width, x, yBottom);
            const char* cell  = " ";
            if (top && bottom)       cell = BLOCK_BOTH;
            else if (top)            cell = BLOCK_TOP;
            else if (bottom)         cell = BLOCK_BOTTOM;
            const size_t len = (cell[0] == ' ') ? 1 : 3;
            memcpy(out, cell, len);
            out += len;
        }
        *out = '\0';
    }
    _hasFrame = true;
}

void SimRenderer::paintInteractive(const char* footer)
{
    if (!_hasFrame)
    {
        return;
    }
    if (!_painted)
    {
        fputs("\x1b[2J", stdout);  // clear once, then repaint in place
        _painted = true;
    }
    fputs("\x1b[H", stdout);  // cursor home
    for (int r = 0; r < ROWS; r++)
    {
        fputs(_rows[r], stdout);
        fputs("\x1b[K", stdout);  // erase to end of line
        if (r < ROWS - 1)
        {
            fputc('\n', stdout);
        }
    }
    if (footer != nullptr && footer[0] != '\0')
    {
        // Move to the line below the frame. No trailing newline after it,
        // so the cursor never reaches the scroll margin.
        fputs("\n\x1b[K", stdout);
        fputs(footer, stdout);
        fputs("\x1b[K", stdout);
    }
    fflush(stdout);
}

void SimRenderer::paintPlain(FILE* out, const char* footer)
{
    if (!_hasFrame)
    {
        return;
    }
    for (int r = 0; r < ROWS; r++)
    {
        fputs(_rows[r], out);
        fputc('\n', out);
    }
    if (footer != nullptr && footer[0] != '\0')
    {
        fputs(footer, out);
        fputc('\n', out);
    }
}

void SimRenderer::paintAscii(FILE* out, const char* footer)
{
    if (!_hasFrame)
    {
        return;
    }
    char line[WIDTH + 1];
    for (int y = 0; y < HEIGHT; y++)
    {
        for (int x = 0; x < WIDTH; x++)
        {
            line[x] = pixelOn(_frame, WIDTH, x, y) ? '#' : '.';
        }
        line[WIDTH] = '\0';
        fputs(line, out);
        fputc('\n', out);
    }
    if (footer != nullptr && footer[0] != '\0')
    {
        fputs(footer, out);
        fputc('\n', out);
    }
}
