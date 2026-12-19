// IN-12 tubes test for NosClock v2 (NX501-NX503, NX601-NX603).
//
// All six tubes show the same digit, stepping 1, 2, ... 9 and repeating.
//
// Drive chain: ESP32-C3 -> U401 (CD4504 level shifter) -> U501, U601 (HV5222, chained)
//   GPIO5  = LAMPS_CLK
//   GPIO6  = LAMPS_EN (PWM = brightness, low = tubes off)
//   GPIO7  = LAMPS_DATAIN
//   GPIO10 = LAMPS_STR (latch strobe)
// Pin map of the v3 board; v2 boards use CLK = GPIO6, EN = GPIO10 and have STR tied to +12V.
// Bit mapping and shift order are the same as esphome/components/nosclock/nos_tubes.cpp.
//
// Needs 12 V on J104 (the 170 V boost runs from +12V, not from USB).
//
// Arduino IDE settings (ESP32 core):
//   Board: "ESP32C3 Dev Module", USB CDC On Boot: "Enabled"
//
// Serial monitor (115200): send a number 0..100 to set brightness in percent.

constexpr int PIN_CLK = 5;
constexpr int PIN_DATA = 7;
constexpr int PIN_EN = 6;
constexpr int PIN_STR = 10;

constexpr int FIRST_DIGIT = 1;
constexpr int LAST_DIGIT = 9;
constexpr uint32_t STEP_MS = 1000;

int brightness_percent = 100;

// Bit of `num` (0..9) for tube `pos` (0..2) inside one HV5222 (32 outputs).
uint32_t digit_bit(int num, int pos)
{
    if (num == 0)
    {
        static const uint8_t zero_bits[3] = {9, 19, 31};
        return 1UL << zero_bits[pos];
    }
    static const uint8_t base[3] = {0, 10, 22};
    return 1UL << (num - 1 + base[pos]);
}

uint32_t three_digits(int d1, int d2, int d3)
{
    return digit_bit(d1, 0) | digit_bit(d2, 1) | digit_bit(d3, 2);
}

void shift_out_32(uint32_t data)
{
    for (int i = 31; i >= 0; --i)
    {
        digitalWrite(PIN_DATA, (data >> i) & 1);
        digitalWrite(PIN_CLK, HIGH);
        delayMicroseconds(1);
        digitalWrite(PIN_CLK, LOW);
    }
}

void apply_brightness()
{
    analogWrite(PIN_EN, map(brightness_percent, 0, 100, 0, 255));
}

// digits[0..5] = tube 1..6 from left to right
void show(const int digits[6])
{
    analogWrite(PIN_EN, 0);  // blank while shifting to avoid ghosting
    shift_out_32(three_digits(digits[3], digits[4], digits[5]));
    shift_out_32(three_digits(digits[0], digits[1], digits[2]));
    digitalWrite(PIN_STR, HIGH);  // latch the shifted data
    delayMicroseconds(1);
    digitalWrite(PIN_STR, LOW);
    apply_brightness();
}

void poll_serial()
{
    static String line;
    while (Serial.available())
    {
        char ch = Serial.read();
        if (ch != '\n' && ch != '\r')
        {
            line += ch;
            continue;
        }
        line.trim();
        if (line.length() > 0)
        {
            int value = line.toInt();
            if (value >= 0 && value <= 100 && (value != 0 || line == "0"))
            {
                brightness_percent = value;
                apply_brightness();
                Serial.printf("Brightness %d%%\n", brightness_percent);
            }
            else
            {
                Serial.printf("Expected brightness 0..100, got: %s\n", line.c_str());
            }
        }
        line = "";
    }
}

void setup()
{
    Serial.begin(115200);

    pinMode(PIN_CLK, OUTPUT);
    pinMode(PIN_DATA, OUTPUT);
    pinMode(PIN_EN, OUTPUT);
    pinMode(PIN_STR, OUTPUT);
    digitalWrite(PIN_STR, LOW);
    digitalWrite(PIN_CLK, LOW);
    digitalWrite(PIN_DATA, LOW);
    analogWrite(PIN_EN, 0);

    delay(1000);
    Serial.println("NosClock v2 tubes test");
    Serial.println("Send 0..100 to set brightness (%)");
}

void loop()
{
    static int digit = FIRST_DIGIT;
    static uint32_t last_step = 0;

    poll_serial();

    if (last_step == 0 || millis() - last_step >= STEP_MS)
    {
        last_step = millis();
        int digits[6] = {digit, digit, digit, digit, digit, digit};
        show(digits);
        Serial.printf("Digit %d\n", digit);
        digit = digit >= LAST_DIGIT ? FIRST_DIGIT : digit + 1;
    }
}
