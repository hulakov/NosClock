// First bring-up test for NosClock v3: the ESP32-C3 runs, the status LED blinks, the buttons work.
//
// Status LED: +3V3 -> R28 1K -> D18 -> GPIO4 (active LOW, GPIO4 also goes to test point TP_1)
// Buttons:    SW1 = GPIO1 (BUTTON1), SW2 = GPIO0 (BUTTON2), to GND, internal pull-ups
//
// Runs from USB alone: solder JP2 (USB_5V) and keep JP3 open, no 12V needed.
//
// Arduino IDE settings (ESP32 core):
//   Board: "ESP32C3 Dev Module", USB CDC On Boot: "Enabled"
//
// Serial monitor (115200): prints the chip info once, then "alive" every second and each button press.
// Holding a button makes the LED blink fast.

constexpr int LED_PIN = 4;
constexpr int BUTTON1_PIN = 1;
constexpr int BUTTON2_PIN = 0;

constexpr uint32_t SLOW_MS = 500;
constexpr uint32_t FAST_MS = 100;
constexpr uint32_t DEBOUNCE_MS = 20;

void set_led(bool on)
{
    digitalWrite(LED_PIN, on ? LOW : HIGH);  // active LOW
}

struct Button
{
    const char* name;
    int pin;
    bool pressed;
    uint32_t changed_at;
};

Button buttons[] = {
    {"SW1 (GPIO1)", BUTTON1_PIN, false, 0},
    {"SW2 (GPIO0)", BUTTON2_PIN, false, 0},
};

bool any_pressed()
{
    for (const Button& b : buttons)
    {
        if (b.pressed)
            return true;
    }
    return false;
}

void poll_buttons()
{
    const uint32_t now = millis();
    for (Button& b : buttons)
    {
        const bool down = digitalRead(b.pin) == LOW;
        if (down != b.pressed && now - b.changed_at >= DEBOUNCE_MS)
        {
            b.pressed = down;
            b.changed_at = now;
            Serial.printf("%s %s\n", b.name, down ? "pressed" : "released");
        }
    }
}

void setup()
{
    pinMode(LED_PIN, OUTPUT);
    set_led(false);
    for (const Button& b : buttons)
        pinMode(b.pin, INPUT_PULLUP);

    Serial.begin(115200);
    delay(1500);  // give the USB CDC port time to come up

    Serial.println();
    Serial.println("NosClock status LED test");
    Serial.printf("Chip: %s rev %d, %d core(s), %lu MHz\n", ESP.getChipModel(), ESP.getChipRevision(),
                  ESP.getChipCores(), (unsigned long)ESP.getCpuFreqMHz());
    Serial.printf("Flash: %lu KB, MAC: %012llX\n", (unsigned long)(ESP.getFlashChipSize() / 1024),
                  ESP.getEfuseMac());
}

void loop()
{
    static bool led_on = false;
    static uint32_t last_toggle = 0;
    static uint32_t last_alive = 0;

    poll_buttons();

    const uint32_t now = millis();
    const uint32_t period = any_pressed() ? FAST_MS : SLOW_MS;
    if (now - last_toggle >= period)
    {
        last_toggle = now;
        led_on = !led_on;
        set_led(led_on);
    }

    if (now - last_alive >= 1000)
    {
        last_alive = now;
        Serial.printf("alive %lu s\n", (unsigned long)(now / 1000));
    }
}
