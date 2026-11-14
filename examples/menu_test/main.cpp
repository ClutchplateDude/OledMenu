// Standalone OledMenu example: a text-defined menu rendered to a 128x64
// SSD1306 OLED, driven from the serial monitor.
//
//   u = UP, d = DOWN, s = SELECT (short)
//
// Menu activity ("id|value") is printed to serial. Long-press confirm inside
// edit modes needs a real input device (see RotaryEncoderInput).
#include <Arduino.h>
#include <SSD1306Wire.h>

#include "Display/InfoDisplayRender.hpp"
#include "Menu/MenuNavigator.hpp"
#include "Menu/MenuParser.hpp"
#include "Menu/MockInputDevice.hpp"

// Concrete renderer: attach the menu's drawing surface to a real display.
class ExampleDisplay : public InfoDisplayRender
{
  public:
    ExampleDisplay() : InfoDisplayRender()
    {
        _display = new SSD1306Wire(0x3c, SDA, SCL, GEOMETRY_128_64);
    }
};

// Declarative menu definition - grammar in docs/menu-format.md
static const char MENU_DEF[] =
    "Menu, 1, \"Main Menu\"\n"
    "  Submenu, 20, \"Edit values\"\n"
    "    Toggle, 10, \"A toggle\"\n"
    "    Integer, 11, \"An integer\"\n"
    "    Float, 12, \"A float\", 2\n"
    "    Select, 13, \"A choice\"\n"
    "      Option, \"One\"\n"
    "      Option, \"Two\"\n"
    "    Text, 14, \"A text\"\n"
    "  Action, 23, \"Exit\"\n";

static ExampleDisplay display;
static MockInputDevice input;
static DefaultMenuBuilder builder;
static MenuNavigator* navigator = nullptr;

static void onMenuActivity(const char* payload)
{
    Serial.print("menu activity: ");
    Serial.println(payload);
}

void setup()
{
    Serial.begin(115200);
    display.init();

    if (!MenuParser::parse(MENU_DEF, &builder) || builder.hadError())
    {
        Serial.println("menu parse failed");
        return;
    }
    Menu* root = builder.getRootMenu();
    root->setOnMenuActivity(onMenuActivity);

    navigator = new MenuNavigator(root, &input, &display);
    navigator->setActive(true);

    Serial.println("Menu ready: u = UP, d = DOWN, s = SELECT");
}

void loop()
{
    if (navigator == nullptr)
    {
        return;
    }

    while (Serial.available() > 0)
    {
        char cmd = Serial.read();
        if (cmd == 'u')
        {
            input.simulateUp(true);
        }
        else if (cmd == 'd')
        {
            input.simulateDown(true);
        }
        else if (cmd == 's')
        {
            input.simulateSelect(true);
        }
    }

    input.update();
    if (navigator->update())
    {
        display.clear();
        navigator->render();
        display.display();
    }

    delay(10);
}
