// OledMenu simulator: run the real menu stack (parser, navigator, item
// types) and the real OLEDDisplay drawing core on the PC, rendering the
// 128x64 framebuffer as in-place terminal text-art.
//
// Usage:
//   program.exe [menufile]                      interactive
//   program.exe --script=SEQ [--dump=file] [--ascii] [menufile]
//     SEQ: u/d pulses, s press-select, x release-select, '.' ~100ms,
//          R reload the menu file, q quit
//   program.exe --tree [menufile]               print the parsed menu tree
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

// The failure message for a parse error: the line number matters because a
// tab in the indentation is invisible in an editor.
static String parseErrorText(const MenuParser::Error& error)
{
    if (error.line == 0)
    {
        return String("menu parse failed");
    }
    return String("menu parse failed at line ") + error.line + ": " + error.reason;
}

// Builds a navigator from a definition. The builder and menu tree are
// intentionally never freed: reloading simply builds a new one, and the
// simulator process is short-lived. On failure the reason goes to the
// status line only (stdout would scroll the interactive frame) and to
// *error when the caller wants to print it itself.
static MenuNavigator* buildNavigator(const char* def, InputDevice* input, SimDisplay* display,
                                     MenuParser::Error* error = nullptr)
{
    DefaultMenuBuilder* builder = new DefaultMenuBuilder();
    MenuParser::Error parseError;
    if (!MenuParser::parse(def, builder, &parseError) || builder->hadError() || builder->getRootMenu() == nullptr)
    {
        if (error != nullptr)
        {
            *error = parseError;
        }
        Serial.println(parseErrorText(parseError));
        return nullptr;
    }
    builder->getRootMenu()->setOnMenuActivity(onMenuActivity);
    MenuNavigator* nav = new MenuNavigator(builder->getRootMenu(), input, display);
    nav->setActive(true);
    return nav;
}

// Prints the parsed menu tree as text (--tree): the quickest way to see
// where the parser actually put each item.
static void printTree(Menu* menu, int depth)
{
    for (uint8_t i = 0; i < menu->getItemCount(); i++)
    {
        MenuItem* item = menu->getItem(i);
        if (item == nullptr)
        {
            continue;
        }
        char value[64] = {0};
        item->getValueString(value, sizeof(value));
        printf("%*s%s  (id %u)%s%s\n", depth * 2, "", item->getName(), item->getId(),
               value[0] ? " = " : "", value[0] ? value : "");
        if (item->getChildMenu() != nullptr)
        {
            printTree(item->getChildMenu(), depth + 1);
        }
    }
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

// Re-reads the menu file and rebuilds the navigator from what is on disk
// now, then renders once. On any failure (unreadable file, parse error)
// the previous navigator is kept.
static MenuNavigator* reloadNavigator(MenuNavigator* current, char* def, size_t defSize,
                                      const char* menuFile, InputDevice* input, SimDisplay* display)
{
    if (!readFile(menuFile, def, defSize))
    {
        Serial.println(String("reload failed: cannot read ") + menuFile);
        return current;
    }
    MenuNavigator* fresh = buildNavigator(def, input, display);
    if (fresh == nullptr)
    {
        Serial.println("reload failed: parse error, keeping the previous menu");
        return current;
    }
    Serial.println("menu reloaded");
    display->clear();
    fresh->render();
    display->display();
    return fresh;
}

int main(int argc, char** argv)
{
    const char* script = nullptr;
    const char* dump   = nullptr;
    const char* menuFile = "menu.txt";
    bool ascii = false;  // --ascii: readable '#'/'.' dump instead of half blocks
    bool tree  = false;  // --tree: print the parsed menu tree and exit
    char def[8192];

    for (int i = 1; i < argc; i++)
    {
        if (strncmp(argv[i], "--script=", 9) == 0)      script   = argv[i] + 9;
        else if (strncmp(argv[i], "--dump=", 7) == 0)   dump     = argv[i] + 7;
        else if (strcmp(argv[i], "--ascii") == 0)       ascii    = true;
        else if (strcmp(argv[i], "--tree") == 0)        tree     = true;
        else                                            menuFile = argv[i];
    }

    if (!readFile(menuFile, def, sizeof(def)))
    {
        Serial.println(String("no menu file (") + menuFile + "), using fallback");
        strcpy(def, FALLBACK_DEF);
    }

    if (tree)
    {
        DefaultMenuBuilder builder;
        MenuParser::Error error;
        if (!MenuParser::parse(def, &builder, &error) || builder.hadError() || builder.getRootMenu() == nullptr)
        {
            printf("%s\n", parseErrorText(error).c_str());
            return 1;
        }
        printTree(builder.getRootMenu(), 0);
        return 0;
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
                nav = reloadNavigator(nav, def, sizeof(def), menuFile, &input, &display);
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
        MenuParser::Error error;
        MenuNavigator* nav = buildNavigator(def, &input, &display, &error);
        if (nav == nullptr)
        {
            printf("%s\n", parseErrorText(error).c_str());
            return 1;
        }
        while (!input.done() && !input.wantsQuit())
        {
            input.realTimeUpdate();
            if (input.wantsReload())
            {
                nav = reloadNavigator(nav, def, sizeof(def), menuFile, &input, &display);
            }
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
