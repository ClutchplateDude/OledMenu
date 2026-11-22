// OledMenu simulator: run the real menu stack (parser, navigator, item
// types) and the real OLEDDisplay drawing core on the PC, rendering the
// 128x64 framebuffer as in-place terminal text-art.
//
// Usage:
//   program.exe [menufile]                      interactive
//   program.exe --script=SEQ [--dump=file] [menufile]
//     SEQ: u/d pulses, s press-select, x release-select, '.' ~100ms, q quit
//
// Interactive keys: u/d navigate, j hold SELECT, k release, s/Enter short
// click, r reload the menu file, q quit. The terminal needs >= 130 columns
// and >= 33 rows for the in-place frame.
#include <stdio.h>
#include <string.h>

#include "Arduino.h"

#include "SimDisplay.hpp"
#include "SimInput.hpp"
#include "SimRenderer.hpp"
#include "Menu/MenuNavigator.hpp"
#include "Menu/MenuParser.hpp"

// Fallback menu if no definition file is given/found.
static const char FALLBACK_DEF[] =
    "Menu, 1, \"Main Menu\"\n"
    "  Action, 2, \"Action one\"\n"
    "  Submenu, 3, \"Settings\"\n"
    "    Toggle, 4, \"A toggle\"\n"
    "    Integer, 5, \"An integer\"\n"
    "    Float, 6, \"A float\", 2\n"
    "    Select, 7, \"A choice\"\n"
    "      Option, \"One\"\n"
    "      Option, \"Two\"\n"
    "    Text, 8, \"A text\"\n"
    "  Action, 9, \"Exit\"\n";

static SimRenderer renderer;

static void onFrame(const uint8_t* buffer, uint16_t width, uint16_t height)
{
    renderer.frame(buffer, width, height);
}

static void onMenuActivity(const char* payload)
{
    Serial.println(String("activity: ") + payload);
}

// Builds a navigator from a definition. The builder and menu tree are
// intentionally never freed: reloading simply builds a new one, and the
// simulator process is short-lived.
static MenuNavigator* buildNavigator(const char* def, InputDevice* input, SimDisplay* display)
{
    DefaultMenuBuilder* builder = new DefaultMenuBuilder();
    if (!MenuParser::parse(def, builder) || builder->hadError() || builder->getRootMenu() == nullptr)
    {
        Serial.println("menu parse failed");
        return nullptr;
    }
    builder->getRootMenu()->setOnMenuActivity(onMenuActivity);
    MenuNavigator* nav = new MenuNavigator(builder->getRootMenu(), input, display);
    nav->setActive(true);
    return nav;
}

static bool readFile(const char* path, char* out, size_t outSize)
{
    FILE* f = fopen(path, "rb");
    if (f == nullptr)
    {
        return false;
    }
    size_t n = fread(out, 1, outSize - 1, f);
    fclose(f);
    out[n] = '\0';
    return n > 0;
}

int main(int argc, char** argv)
{
    const char* script = nullptr;
    const char* dump   = nullptr;
    const char* menuFile = "menu.txt";
    bool ascii = false;  // --ascii: readable '#'/'.' dump instead of half blocks
    char def[8192];

    for (int i = 1; i < argc; i++)
    {
        if (strncmp(argv[i], "--script=", 9) == 0)      script   = argv[i] + 9;
        else if (strncmp(argv[i], "--dump=", 7) == 0)   dump     = argv[i] + 7;
        else if (strcmp(argv[i], "--ascii") == 0)       ascii    = true;
        else                                            menuFile = argv[i];
    }

    if (!readFile(menuFile, def, sizeof(def)))
    {
        Serial.println(String("no menu file (") + menuFile + "), using fallback");
        strcpy(def, FALLBACK_DEF);
    }

    SimOLED oled(onFrame);
    SimDisplay display(&oled);
    display.init();

    if (script == nullptr)
    {
        if (!SimRenderer::enableAnsi())
        {
            printf("This terminal does not support in-place updates.\n");
        }

        KeyboardInput input;
        MenuNavigator* nav = buildNavigator(def, &input, &display);
        bool running = (nav != nullptr);
        while (running)
        {
            input.realTimeUpdate();
            if (input.wantsQuit())
            {
                running = false;
            }
            if (input.wantsReload())
            {
                MenuNavigator* fresh = buildNavigator(def, &input, &display);
                if (fresh != nullptr)
                {
                    nav = fresh;
                    Serial.println("menu reloaded");
                }
            }
            if (nav != nullptr && nav->update())
            {
                display.clear();
                nav->render();
                display.display();
            }
            if (renderer.hasFrame())
            {
                String footer = Serial.lastLine();
                footer += " | u/d nav  j hold  k release  s click  r reload  q quit";
                renderer.paintInteractive(footer.c_str());
            }
            delay(10);
        }
        printf("\nbye\n");
    }
    else
    {
        ScriptedInput input(script);
        MenuNavigator* nav = buildNavigator(def, &input, &display);
        if (nav == nullptr)
        {
            printf("menu parse failed\n");
            return 1;
        }
        while (!input.done() && !input.wantsQuit())
        {
            input.realTimeUpdate();
            if (nav->update())
            {
                display.clear();
                nav->render();
                display.display();
            }
            delay(10);
        }
        // Let the final state settle, then render one last frame.
        const uint32_t settleStart = millis();
        while (millis() - settleStart < 300)
        {
            if (nav->update())
            {
                display.clear();
                nav->render();
                display.display();
            }
            delay(10);
        }
        FILE* f = dump != nullptr ? fopen(dump, "wb") : stdout;
        if (f != nullptr)
        {
            if (ascii)
            {
                renderer.paintAscii(f, Serial.lastLine().c_str());
            }
            else
            {
                renderer.paintPlain(f, Serial.lastLine().c_str());
            }
            if (dump != nullptr)
            {
                fclose(f);
                printf("frame written to %s\n", dump);
            }
        }
    }
    return 0;
}
