// SK6812MINI backlight test for NosClock v2 (D501-D506, D601-D606).
//
// Chain: GPIO20 -> U402 (SN74LV1T34, 3.3V->5V) -> R401 -> D501..D506 -> D601..D606
//
// Arduino IDE settings (ESP32 core):
//   Board: "ESP32C3 Dev Module"
//   USB CDC On Boot: "Enabled"   <- required: GPIO20 is U0RXD, must not be used by Serial
//
// Serial monitor (115200), commands:
//   a        - auto test in a loop (default): one LED runs D501..D606 in red, then green, then blue
//   r g b w  - all LEDs red / green / blue / white
//   0        - all off
//   1..12    - light only one LED (1 = D501 ... 6 = D506, 7 = D601 ... 12 = D606)
//   + / -    - brightness up / down

#include <FastLED.h>

constexpr int DATA_PIN = 20;
constexpr int NUM_LEDS = 12;

// Keep it low: when powered from USB, 12 LEDs at full white draw ~700 mA.
uint8_t brightness = 40;

CRGB leds[NUM_LEDS];

const char* const LED_NAMES[NUM_LEDS] = {
    "D501", "D502", "D503", "D504", "D505", "D506",
    "D601", "D602", "D603", "D604", "D605", "D606",
};

bool auto_mode = true;

void fill(CRGB color)
{
    fill_solid(leds, NUM_LEDS, color);
    FastLED.show();
}

void show_single(int index, CRGB color)
{
    fill_solid(leds, NUM_LEDS, CRGB::Black);
    leds[index] = color;
    FastLED.show();
    Serial.printf("LED %d = %s\n", index + 1, LED_NAMES[index]);
}

// Waits while still reacting to serial input; returns false if auto mode was stopped.
bool wait_ms(uint32_t ms);

bool auto_test()
{
    struct
    {
        CRGB color;
        const char* name;
    } colors[] = {
        {CRGB::Red, "RED"},
        {CRGB::Green, "GREEN"},
        {CRGB::Blue, "BLUE"},
    };

    for (auto& c : colors)
    {
        Serial.printf("Running %s\n", c.name);
        for (int i = 0; i < NUM_LEDS; ++i)
        {
            show_single(i, c.color);
            if (!wait_ms(400))
                return false;
        }
    }
    return true;
}

void handle_command(const String& cmd)
{
    if (cmd.isEmpty())
        return;

    if (cmd == "a")
    {
        auto_mode = true;
        Serial.println("Auto test");
        return;
    }

    auto_mode = false;

    if (cmd == "r")
        fill(CRGB::Red);
    else if (cmd == "g")
        fill(CRGB::Green);
    else if (cmd == "b")
        fill(CRGB::Blue);
    else if (cmd == "w")
        fill(CRGB::White);
    else if (cmd == "0")
        fill(CRGB::Black);
    else if (cmd == "+" || cmd == "-")
    {
        int value = brightness + (cmd == "+" ? 20 : -20);
        brightness = constrain(value, 5, 255);
        FastLED.setBrightness(brightness);
        FastLED.show();
        Serial.printf("Brightness %d\n", brightness);
        return;
    }
    else
    {
        int n = cmd.toInt();
        if (n >= 1 && n <= NUM_LEDS)
        {
            show_single(n - 1, CRGB::White);
            return;
        }
        Serial.printf("Unknown command: %s\n", cmd.c_str());
        return;
    }
    Serial.printf("OK: %s\n", cmd.c_str());
}

bool poll_serial()
{
    static String line;
    while (Serial.available())
    {
        char ch = Serial.read();
        if (ch == '\n' || ch == '\r')
        {
            line.trim();
            handle_command(line);
            line = "";
        }
        else
        {
            line += ch;
        }
    }
    return auto_mode;
}

bool wait_ms(uint32_t ms)
{
    uint32_t start = millis();
    while (millis() - start < ms)
    {
        if (!poll_serial())
            return false;
        delay(5);
    }
    return true;
}

void setup()
{
    Serial.begin(115200);
    delay(1000);

    FastLED.addLeds<WS2812, DATA_PIN, GRB>(leds, NUM_LEDS);
    FastLED.setBrightness(brightness);
    fill(CRGB::Black);

    Serial.println("NosClock v2 SK6812 test");
    Serial.println("Commands: a | r g b w | 0 | 1..12 | + -");
}

void loop()
{
    if (auto_mode)
        auto_test();
    else
        poll_serial();
}
