#ifndef ROWLAYOUT_HPP
#define ROWLAYOUT_HPP

#include <string.h>
#include "../Display/InfoDisplayRender.hpp"

// Row layout shared by the item types that draw a value on the right.
//
// The menu font is proportional (i, l, r and t are narrower than 5 px), so
// values must be placed with the font's measured advance width rather than
// a fixed per-character estimate. With the estimate, a value made only of
// full-width letters ended on the display's last column while others fell
// 1-8 px short of the edge.

// Exclusive right edge of a row's value: one blank column inside the row's
// right edge, mirroring the one-column left padding (names start at x + 1).
// Each glyph's advance ends with the font's built-in blank column, so the
// value's ink stops one column further in again.
inline int rowValueRight(int x, int width)
{
    return x + width - 1;
}

// Column at which `text` must start for its advance to end at `valueRight`.
inline int rightAlignedStart(InfoDisplayRender* display, int valueRight, const char* text)
{
    return valueRight - (int) display->getStringWidth(text);
}

#endif // ROWLAYOUT_HPP
