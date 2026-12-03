#pragma once
#include <Arduino.h>
#include <WString.h>
#include "OLEDDisplay.h"
#include "fonts128x64.h"
#include "Icons.hpp"

// Decodes UTF-8 degree sign (0xC2 0xB0) and raw code 128 (0x80) to glyph 128
// in Bitmap5x7, while keeping standard ASCII and Latin-1 sequences intact.
inline uint8_t oledMenuDecodeFontChar(uint8_t ch, uint8_t& lastChar)
{
    if (ch < 128)
    {
        lastChar = 0;
        return ch;
    }
    const uint8_t prev = lastChar;
    lastChar = ch;
    if (prev == 0xC2 && ch == 0xB0)
    {
        lastChar = 0;
        return 0x80;
    }
    if (prev == 0 && ch == 0x80)
    {
        lastChar = 0;
        return 0x80;
    }
    if (prev == 0xC2)
    {
        lastChar = 0;
        return ch;
    }
    if (prev == 0xC3)
    {
        lastChar = 0;
        return static_cast<uint8_t>(ch | 0xC0);
    }
    return 0;
}

inline char oledMenuFontTableLookup(const uint8_t ch)
{
    static uint8_t lastChar = 0;
    return static_cast<char>(oledMenuDecodeFontChar(ch, lastChar));
}

// Drawing surface for the menu system: a thin, menu-facing wrapper around an
// OLEDDisplay (esp8266-oled-ssd1306 driver). The menu (MenuItem::render /
// MenuNavigator::render) only ever calls the primitives below, so
// applications subclass this to attach a real display and are free to add
// richer renderers on top (console mode, status screens, ...).
class InfoDisplayRender
{
  protected:
    OLEDDisplay *_display;
    uint8_t* currentFont;

  public:
    InfoDisplayRender()
    {
        currentFont = nullptr;
    };

    virtual void setCurrentFont(const uint8_t* font)
    {
        currentFont = (uint8_t*)font;
        _display->setFont(currentFont);
        _display->setFontTableLookupFunction(oledMenuFontTableLookup);
    };

    const uint8_t* getCurrentFont()
    {
        return currentFont;
    }

    virtual void init()
    {
        _display->init();
        _display->setFontTableLookupFunction(oledMenuFontTableLookup);
        _display->clear();
        _display->displayOn();
    };

    OLEDDisplay *getDisplayDevice()
    {
        return _display;
    };

    // Display one 1-pixel high progress bar in the last line of the display
    virtual void drawProgressBar(int percentage)
    {
        _display->setColor(WHITE);
        int width = round(_display->getWidth() * percentage / 100.0f);
        if (width > _display->getWidth()) {
            width = _display->getWidth();
        }
        if (width < 0) {
            width = 0;
        }
        _display->fillRect(0, _display->getHeight() - 1, width, 1);
    }

    // Display a rectangle with the given label in it
    virtual void drawStateRect(String name, bool active, int xoff, int width, int yOff)
    {
        _display->setColor(WHITE);
        if (active)
        {
            _display->fillRect(xoff, yOff, width, 11);
        }
        else
        {
            _display->drawRect(xoff, yOff, width, 11);
        }
        _display->setColor(INVERSE);
        _display->drawString(xoff + 2, 2 + yOff, name);
    }

    virtual void drawIcon(int x, int y, IconType iconType)
    {
        IconTypeData iconData = getIconData(iconType);
        if (iconData.charFont)
        {
            const uint8_t* currentFont = getCurrentFont();
            setCurrentFont(iconData.charFont);
            _display->drawString(x, y, String(iconData.frameChars[0]));
            setCurrentFont(currentFont);
        }
    }

    virtual void drawMultiIcon(int x, int y, IconType iconType, int index)
    {
        IconTypeData iconData = getIconData(iconType);
        if (iconData.charFont)
        {
            const uint8_t* currentFont = getCurrentFont();
            setCurrentFont(iconData.charFont);
            if (index < (int) strlen(iconData.frameChars))
            {
                _display->drawString(x, y, String(iconData.frameChars[index]));
            }
            setCurrentFont(currentFont);
        }
    }

    /**
     * Draw text with inverse video (black text on white background)
     * Used for menu highlighting
     *
     * @param x X coordinate (pixels, left edge)
     * @param y Y coordinate (pixels, top edge)
     * @param text Null-terminated string to draw
     */
    void drawStringInverse(uint8_t x, uint8_t y, const char* text, int width)
    {
        uint8_t height = 9; // Bitmap5x7 font height
        setCurrentFont(Bitmap5x7);
        _display->setTextAlignment(TEXT_ALIGN_LEFT);

        // Draw white background rectangle
        _display->setColor(WHITE);
        _display->fillRect(x, y, width, height);

        // Draw inverse text (black on white)
        _display->setColor(INVERSE);
        _display->drawString(x+1, y+1, text);

        // Restore normal color
        _display->setColor(WHITE);
    }

    /**
     * Clear display buffer
     */
    void clear()
    {
        _display->clear();
    }

    /**
     * Push display buffer to screen
     */
    void display()
    {
        _display->display();
    }

    /**
     * Draw string at position
     */
    void drawString(uint8_t x, uint8_t y, const char* text)
    {
        setCurrentFont(Bitmap5x7);
        _display->setTextAlignment(TEXT_ALIGN_LEFT);
        _display->drawString(x, y, text);
    }

    /**
     * Get width of text string in pixels
     */
    uint16_t getStringWidth(const char* text)
    {
        setCurrentFont(Bitmap5x7);
        if (text == nullptr || currentFont == nullptr)
        {
            return 0;
        }
        const uint8_t firstChar = pgm_read_byte(currentFont + 2);
        const uint8_t numChars  = pgm_read_byte(currentFont + 3);
        uint16_t stringWidth = 0;
        uint16_t maxWidth = 0;
        uint8_t lastChar = 0;
        for (const uint8_t* p = reinterpret_cast<const uint8_t*>(text); *p != 0; ++p)
        {
            const uint8_t code = oledMenuDecodeFontChar(*p, lastChar);
            if (code == 0)
            {
                continue;
            }
            if (code == '\n')
            {
                if (stringWidth > maxWidth) maxWidth = stringWidth;
                stringWidth = 0;
                continue;
            }
            if (code >= firstChar && static_cast<uint16_t>(code - firstChar) < numChars)
            {
                stringWidth += pgm_read_byte(currentFont + 4 + (code - firstChar) * 4 + 3);
            }
        }
        return (stringWidth > maxWidth) ? stringWidth : maxWidth;
    }

    /**
     * Draw a horizontal line (used for the menu title separator)
     */
    void drawHorizontalLine(int x, int y, int width)
    {
        _display->drawHorizontalLine(x, y, width);
    }
};
