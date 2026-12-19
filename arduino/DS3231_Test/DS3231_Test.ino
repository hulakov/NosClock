// DS3231MZ (U103) test for NosClock v2.
//
// I2C: SDA = GPIO8 (R102 4.7K pull-up), SCL = GPIO9 (R103 4.7K pull-up)
// Backup battery: BT101 -> VBAT
// Expected I2C devices: 0x68 DS3231MZ, 0x58 AW9523B (U701, AD0 = AD1 = GND)
//
// Arduino IDE settings (ESP32 core):
//   Board: "ESP32C3 Dev Module", USB CDC On Boot: "Enabled"
// Library: "RTClib" by Adafruit
//
// Serial monitor (115200), commands:
//   c                    - set RTC to the sketch compile time
//   s YYYY-MM-DD HH:MM:SS - set RTC to the given time
//   i                    - rescan I2C bus
//   p                    - pause / resume printing the time every second
//   d                    - drift: RTC seconds vs ESP32 millis() since the last 'd'

#include <Wire.h>
#include <RTClib.h>

constexpr int SDA_PIN = 8;
constexpr int SCL_PIN = 9;
constexpr uint8_t DS3231_ADDR = 0x68;
constexpr uint8_t AW9523_ADDR = 0x58;

RTC_DS3231 rtc;
bool rtc_ok = false;
bool printing = true;

uint32_t drift_millis = 0;
uint32_t drift_unixtime = 0;

void scan_i2c()
{
    Serial.println("I2C scan:");
    int found = 0;
    for (uint8_t addr = 1; addr < 127; ++addr)
    {
        Wire.beginTransmission(addr);
        if (Wire.endTransmission() == 0)
        {
            const char* name = addr == DS3231_ADDR ? "DS3231MZ (U103)"
                             : addr == AW9523_ADDR ? "AW9523B (U701)"
                                                   : "unknown";
            Serial.printf("  0x%02X  %s\n", addr, name);
            ++found;
        }
    }
    if (found == 0)
        Serial.println("  nothing found: check SDA/SCL soldering, R102/R103 pull-ups, 3V3 on U103 pin 2");
}

void print_status()
{
    DateTime now = rtc.now();
    Serial.printf("%04d-%02d-%02d %02d:%02d:%02d  temp %.2f C\n",
                  now.year(), now.month(), now.day(),
                  now.hour(), now.minute(), now.second(),
                  rtc.getTemperature());
}

void set_time(const DateTime& dt)
{
    rtc.adjust(dt);  // also clears the OSF (oscillator stop) flag
    Serial.printf("RTC set to %s\n", dt.timestamp().c_str());
}

void handle_command(String cmd)
{
    cmd.trim();
    if (cmd.isEmpty())
        return;

    if (cmd == "i")
    {
        scan_i2c();
        return;
    }
    if (!rtc_ok)
    {
        Serial.println("RTC not found, only 'i' is available");
        return;
    }

    if (cmd == "c")
    {
        set_time(DateTime(F(__DATE__), F(__TIME__)));
    }
    else if (cmd.startsWith("s "))
    {
        int y, mo, d, h, mi, s;
        if (sscanf(cmd.c_str() + 2, "%d-%d-%d %d:%d:%d", &y, &mo, &d, &h, &mi, &s) == 6)
            set_time(DateTime(y, mo, d, h, mi, s));
        else
            Serial.println("Format: s YYYY-MM-DD HH:MM:SS");
    }
    else if (cmd == "p")
    {
        printing = !printing;
        Serial.printf("Printing %s\n", printing ? "on" : "off");
    }
    else if (cmd == "d")
    {
        uint32_t ms = millis();
        uint32_t ut = rtc.now().unixtime();
        if (drift_millis != 0)
        {
            float esp_s = (ms - drift_millis) / 1000.0f;
            long rtc_s = (long)(ut - drift_unixtime);
            Serial.printf("ESP32: %.1f s, RTC: %ld s, diff %.1f s "
                          "(+-1 s is resolution, ESP32 clock itself is only ~+-50 ppm)\n",
                          esp_s, rtc_s, rtc_s - esp_s);
        }
        else
        {
            Serial.println("Drift reference saved, send 'd' again in a few minutes");
        }
        drift_millis = ms;
        drift_unixtime = ut;
    }
    else
    {
        Serial.printf("Unknown command: %s\n", cmd.c_str());
    }
}

void setup()
{
    Serial.begin(115200);
    delay(1500);
    Serial.println("NosClock v2 DS3231MZ test");

    Wire.begin(SDA_PIN, SCL_PIN);
    scan_i2c();

    rtc_ok = rtc.begin(&Wire);
    if (!rtc_ok)
    {
        Serial.println("ERROR: DS3231 not responding at 0x68");
        return;
    }

    if (rtc.lostPower())
    {
        // OSF flag: the oscillator stopped (first power-up, or VCC was lost with no/dead battery).
        Serial.println("WARNING: OSF flag set - RTC lost power. Battery missing/flat or first start.");
        Serial.println("         Send 'c' to set the compile time, or 's YYYY-MM-DD HH:MM:SS'.");
    }
    else
    {
        Serial.println("OSF flag clear - time was kept (battery backup OK)");
    }

    rtc.disable32K();
    print_status();
    Serial.println("Commands: c | s YYYY-MM-DD HH:MM:SS | i | p | d");
}

void loop()
{
    static String line;
    while (Serial.available())
    {
        char ch = Serial.read();
        if (ch == '\n' || ch == '\r')
        {
            handle_command(line);
            line = "";
        }
        else
        {
            line += ch;
        }
    }

    static uint32_t last = 0;
    if (rtc_ok && printing && millis() - last >= 1000)
    {
        last = millis();
        print_status();
    }
}
