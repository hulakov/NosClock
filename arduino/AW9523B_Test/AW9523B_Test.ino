// AW9523B (U701) + RGB LEDs D701-D704 test for NosClock v2.
//
// I2C: SDA = GPIO8, SCL = GPIO9, address 0x5B (AD0 = AD1 = VCC)
// LEDs: common anode on +5V, cathodes driven by AW9523B constant-current sinks (LED mode)
//
//         R      G      B
//   D701  P0_2   P0_3   P0_4
//   D702  P0_5   P0_6   P0_7
//   D703  P1_4   P1_0   P1_1
//   D704  P1_5   P1_6   P1_7
//
// Same register mapping as esphome/components/nosclock/aw9523.cpp.
//
// Arduino IDE settings (ESP32 core):
//   Board: "ESP32C3 Dev Module", USB CDC On Boot: "Enabled"
//
// Board v3+: the common anode goes through a PWM switch (Q1/Q2) driven by GPIO0.
// GPIO0 low = LEDs off. The sketch starts with 100 % duty (switch always on).
// With JP1 (PWM_BYPASS) bridged the anodes are on +5V directly and GPIO0 does nothing.
//
// Auto test: one LED at a time runs D701..D704 in red, then green, then blue.
// Serial monitor (115200):
//   0..100   AW9523B brightness in percent
//   p0..p100 anode PWM duty in percent, decimals allowed (e.g. p2.5), 5 kHz

#include <Wire.h>

constexpr int SDA_PIN = 8;
constexpr int SCL_PIN = 9;
constexpr int RSTN_PIN = 3;  // AW9523B RSTN, board v3.0+
constexpr int PWM_PIN = 0;  // anode PWM switch, board v3+
constexpr uint32_t PWM_FREQ = 5000;
constexpr uint8_t PWM_BITS = 13;  // 5 kHz x 2^13 fits the 80 MHz LEDC clock
constexpr uint8_t AW9523_ADDR = 0x5B;  // AD0 = AD1 = VCC: outputs come up high / Hi-Z, LEDs off

constexpr uint8_t REG_ID = 0x10;        // reads 0x23
constexpr uint8_t REG_GCR = 0x11;       // bits 1:0 = max current: 0 = Imax (~37 mA), 1 = 3/4, 2 = 1/2, 3 = 1/4
constexpr uint8_t REG_LED_MODE_P0 = 0x12;  // 0 = LED mode, 1 = GPIO (reset default)
constexpr uint8_t REG_LED_MODE_P1 = 0x13;

// Same as the ESPHome driver: 1/4 of Imax (~9 mA per channel)
constexpr uint8_t GCR_VALUE = 0x03;

constexpr int NUM_LEDS = 4;
const char* const LED_NAMES[NUM_LEDS] = {"D701", "D702", "D703", "D704"};

// Dimming registers (0x20..0x2F) per LED and color
const uint8_t REG_R[NUM_LEDS] = {0x26, 0x29, 0x2C, 0x2D};
const uint8_t REG_G[NUM_LEDS] = {0x27, 0x2A, 0x20, 0x2E};
const uint8_t REG_B[NUM_LEDS] = {0x28, 0x2B, 0x21, 0x2F};

constexpr uint32_t STEP_MS = 400;

int brightness_percent = 100;
float pwm_percent = 100.0f;
bool aw_ok = false;

bool write_reg(uint8_t reg, uint8_t value)
{
    Wire.beginTransmission(AW9523_ADDR);
    Wire.write(reg);
    Wire.write(value);
    return Wire.endTransmission() == 0;
}

int read_reg(uint8_t reg)
{
    Wire.beginTransmission(AW9523_ADDR);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0)
        return -1;
    if (Wire.requestFrom(AW9523_ADDR, (uint8_t)1) != 1)
        return -1;
    return Wire.read();
}

void all_off()
{
    for (int i = 0; i < NUM_LEDS; ++i)
    {
        write_reg(REG_R[i], 0);
        write_reg(REG_G[i], 0);
        write_reg(REG_B[i], 0);
    }
}

void set_led(int index, uint8_t r, uint8_t g, uint8_t b)
{
    write_reg(REG_R[index], r);
    write_reg(REG_G[index], g);
    write_reg(REG_B[index], b);
}

// Puts all pins into LED mode with zero current. Fails fast (NACK) while the chip is held in reset.
// No software reset here: it puts the pins back into GPIO mode, where the LEDs light up
// with no current limit. Zero the dimming registers first, then switch to LED mode.
bool configure_aw9523()
{
    if (!write_reg(REG_R[0], 0))
        return false;
    all_off();
    return write_reg(REG_GCR, GCR_VALUE)
        && write_reg(REG_LED_MODE_P0, 0x00)
        && write_reg(REG_LED_MODE_P1, 0x00);
}

// The chip leaves reset either when GPIO3 releases RSTN (board v3.0+) or, on the reworked v2 board,
// when the RC delay on RSTN (R701 100K + 4.7uF to GND) runs out ~0.5 s after power-up.
// Poll it and configure it the moment it answers, so the LEDs are on for ~1 ms at most.
bool wait_and_configure_aw9523(uint32_t timeout_ms)
{
    uint32_t start = millis();
    while (millis() - start < timeout_ms)
    {
        if (configure_aw9523())
            return true;
    }
    return false;
}

bool check_id()
{
    int id = read_reg(REG_ID);
    Serial.printf("ID register: 0x%02X (expected 0x23)\n", id);
    return id == 0x23;
}

void set_pwm(float percent)
{
    pwm_percent = percent;
    ledcWrite(PWM_PIN, (uint32_t)lroundf(percent / 100.0f * ((1u << PWM_BITS) - 1)));
}

uint8_t level()
{
    return map(brightness_percent, 0, 100, 0, 255);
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
        if (line.startsWith("p"))
        {
            float value = line.substring(1).toFloat();
            if (value >= 0.0f && value <= 100.0f)
            {
                set_pwm(value);
                Serial.printf("Anode PWM %.2f%%\n", pwm_percent);
            }
            else
            {
                Serial.printf("Expected PWM duty p0..p100, got: %s\n", line.c_str());
            }
        }
        else if (line.length() > 0)
        {
            int value = line.toInt();
            if (value >= 0 && value <= 100 && (value != 0 || line == "0"))
            {
                brightness_percent = value;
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
    // Init the AW9523B before anything else: once out of reset its pins are in GPIO mode
    // and the LEDs are on with no current limit.
    Serial.begin(115200);
    Wire.begin(SDA_PIN, SCL_PIN);

    // Board v3.0+: RSTN is driven by GPIO3 (R4 pulls it to GND) - release the reset.
    // On older boards GPIO3 is not connected and this does nothing.
    pinMode(RSTN_PIN, OUTPUT);
    digitalWrite(RSTN_PIN, HIGH);

    // Board v3+: anode PWM switch, 100 % = always on. Harmless on older boards.
    ledcAttach(PWM_PIN, PWM_FREQ, PWM_BITS);
    set_pwm(100.0f);

    uint32_t t0 = millis();
    aw_ok = wait_and_configure_aw9523(3000);
    uint32_t answered_at = millis();

    delay(1500);  // let the USB serial port come up before printing
    Serial.println("NosClock v2 AW9523B + RGB LEDs test");
    if (!aw_ok)
    {
        Serial.println("ERROR: no ACK at 0x5B within 3 s. Check U701 soldering (incl. thermal pad), "
                       "RSTN voltage (should reach 3.3 V), R701, C701");
        return;
    }
    Serial.printf("AW9523B answered %lu ms after setup() started (%lu ms after boot)\n",
                  (unsigned long)(answered_at - t0), (unsigned long)answered_at);
    if (!check_id())
    {
        Serial.println("ERROR: unexpected ID");
        aw_ok = false;
        return;
    }
    Serial.println("AW9523B OK. Send 0..100 to set brightness (%), p0..p100 for the anode PWM duty (%)");
}

void loop()
{
    static int color = 0;  // 0 = R, 1 = G, 2 = B
    static int led = 0;
    static uint32_t last_step = 0;

    if (!aw_ok)
    {
        delay(3000);
        aw_ok = wait_and_configure_aw9523(100) && check_id();
        if (aw_ok)
            Serial.println("AW9523B OK");
        return;
    }

    poll_serial();

    if (last_step != 0 && millis() - last_step < STEP_MS)
        return;
    last_step = millis();

    static const char* const COLOR_NAMES[3] = {"RED", "GREEN", "BLUE"};
    uint8_t v = level();

    all_off();
    set_led(led, color == 0 ? v : 0, color == 1 ? v : 0, color == 2 ? v : 0);
    Serial.printf("%s %s\n", LED_NAMES[led], COLOR_NAMES[color]);

    if (++led >= NUM_LEDS)
    {
        led = 0;
        color = (color + 1) % 3;
    }
}
