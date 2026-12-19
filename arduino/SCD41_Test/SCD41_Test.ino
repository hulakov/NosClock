// SCD41 CO2 sensor (U11, or a module on J2) test for NosClock v3.
//
// I2C: SDA = GPIO8 (R2 4.7K pull-up), SCL = GPIO9 (R3 4.7K pull-up)
// The SCD41 module is soldered to the back of the board (U11) or plugged into J2.
// It runs from +3V3. Expected I2C address: 0x62.
//
// Arduino IDE settings (ESP32 core):
//   Board: "ESP32C3 Dev Module", USB CDC On Boot: "Enabled"
// No extra library: the sensor is driven with plain Wire commands.
//
// Serial monitor (115200), commands:
//   i - rescan I2C bus
//   t - run the sensor self-test (takes 10 s)
//   p - pause / resume the measurements
//
// The first reading comes about 5 s after start. CO2 settles within a few
// minutes; outdoor air is about 420 ppm.

#include <Wire.h>

constexpr int SDA_PIN = 8;
constexpr int SCL_PIN = 9;
constexpr uint8_t SCD41_ADDR = 0x62;
constexpr uint8_t DS3231_ADDR = 0x68;
constexpr uint8_t AW9523_ADDR = 0x5B;

constexpr uint16_t CMD_START_PERIODIC = 0x21B1;
constexpr uint16_t CMD_READ_MEASUREMENT = 0xEC05;
constexpr uint16_t CMD_STOP_PERIODIC = 0x3F86;
constexpr uint16_t CMD_GET_DATA_READY = 0xE4B8;
constexpr uint16_t CMD_GET_SERIAL = 0x3682;
constexpr uint16_t CMD_SELF_TEST = 0x3639;

bool measuring = false;

uint8_t crc8(const uint8_t* data, int len)
{
    uint8_t crc = 0xFF;
    for (int i = 0; i < len; ++i)
    {
        crc ^= data[i];
        for (int b = 0; b < 8; ++b)
            crc = (crc & 0x80) ? (crc << 1) ^ 0x31 : crc << 1;
    }
    return crc;
}

bool send_command(uint16_t cmd)
{
    Wire.beginTransmission(SCD41_ADDR);
    Wire.write(cmd >> 8);
    Wire.write(cmd & 0xFF);
    return Wire.endTransmission() == 0;
}

// Sends a command, waits, and reads `count` words, checking each CRC.
bool read_words(uint16_t cmd, uint16_t* words, int count, uint32_t delay_ms)
{
    if (!send_command(cmd))
        return false;
    delay(delay_ms);
    const int len = count * 3;
    if (Wire.requestFrom(SCD41_ADDR, (uint8_t)len) != len)
        return false;
    for (int i = 0; i < count; ++i)
    {
        uint8_t buf[3];
        for (uint8_t& b : buf)
            b = Wire.read();
        if (crc8(buf, 2) != buf[2])
        {
            Serial.printf("  CRC error in word %d\n", i);
            return false;
        }
        words[i] = (buf[0] << 8) | buf[1];
    }
    return true;
}

void scan_i2c()
{
    Serial.println("I2C scan:");
    int found = 0;
    for (uint8_t addr = 1; addr < 127; ++addr)
    {
        Wire.beginTransmission(addr);
        if (Wire.endTransmission() == 0)
        {
            const char* name = addr == SCD41_ADDR    ? "SCD41 (U11)"
                             : addr == DS3231_ADDR  ? "DS3231MZ (U1)"
                             : addr == AW9523_ADDR  ? "AW9523B (U3)"
                                                    : "unknown";
            Serial.printf("  0x%02X  %s\n", addr, name);
            ++found;
        }
    }
    if (found == 0)
        Serial.println("  nothing found: check SDA/SCL soldering, R2/R3 pull-ups, 3V3 on U11 pin VCC");
}

void stop_measuring()
{
    // Commands other than read/data-ready are refused while measuring.
    send_command(CMD_STOP_PERIODIC);
    delay(500);
    measuring = false;
}

void start_measuring()
{
    if (send_command(CMD_START_PERIODIC))
    {
        measuring = true;
        Serial.println("Periodic measurement started (a new value every 5 s)");
    }
    else
        Serial.println("Start failed: SCD41 does not answer at 0x62");
}

void print_serial()
{
    uint16_t sn[3];
    if (read_words(CMD_GET_SERIAL, sn, 3, 1))
        Serial.printf("SCD41 serial: %04X%04X%04X\n", sn[0], sn[1], sn[2]);
    else
        Serial.println("SCD41 does not answer at 0x62: check that the module is soldered or plugged into J2");
}

void self_test()
{
    stop_measuring();
    Serial.println("Self-test, 10 s...");
    uint16_t result;
    if (!read_words(CMD_SELF_TEST, &result, 1, 10000))
        Serial.println("  self-test: no answer");
    else if (result == 0)
        Serial.println("  self-test: OK");
    else
        Serial.printf("  self-test: FAILED (0x%04X)\n", result);
    start_measuring();
}

void read_measurement()
{
    uint16_t ready;
    if (!read_words(CMD_GET_DATA_READY, &ready, 1, 1))
    {
        Serial.println("Data-ready read failed");
        return;
    }
    if ((ready & 0x07FF) == 0)
        return;

    uint16_t m[3];
    if (!read_words(CMD_READ_MEASUREMENT, m, 3, 1))
    {
        Serial.println("Measurement read failed");
        return;
    }
    const float temp = -45.0f + 175.0f * m[1] / 65535.0f;
    const float hum = 100.0f * m[2] / 65535.0f;
    Serial.printf("CO2 %4u ppm   %.1f C   %.1f %%RH\n", m[0], temp, hum);
}

void setup()
{
    Serial.begin(115200);
    delay(1500);
    Serial.println("\nNosClock SCD41 test");

    Wire.begin(SDA_PIN, SCL_PIN, 100000);
    delay(1000); // SCD41 needs up to 1 s after power-up

    scan_i2c();
    stop_measuring(); // in case it is still measuring after an ESP32 reset
    print_serial();
    start_measuring();
}

void loop()
{
    if (Serial.available())
    {
        const char c = Serial.read();
        if (c == 'i')
            scan_i2c();
        else if (c == 't')
            self_test();
        else if (c == 'p')
        {
            if (measuring)
            {
                stop_measuring();
                Serial.println("Paused");
            }
            else
                start_measuring();
        }
    }

    static uint32_t last = 0;
    if (measuring && millis() - last >= 1000)
    {
        last = millis();
        read_measurement();
    }
}
