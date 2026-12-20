# NosClock

[![Support the project — monobank jar](https://img.shields.io/badge/Support%20the%20project-monobank%20jar-000000?style=for-the-badge&logo=buymeacoffee&logoColor=white)](https://send.monobank.ua/jar/8Sp4xhmNX3)

**NosClock** is a smart 6-digit Nixie tube clock. It combines vintage **[IN-12 Nixie tubes](https://s.click.aliexpress.com/e/_c3cIzvbx)** with modern electronics: an **ESP32-C3** microcontroller, flicker-free high-voltage drivers, a battery-backed real-time clock, and addressable RGB backlighting. It runs on **[ESPHome](https://esphome.io/)**, so you can control it from **[Home Assistant](https://www.home-assistant.io/)** and use it in [automations](#automation-ideas) (air raid alerts, high CO2 warnings, night mode).

> [!CAUTION]
> **HIGH VOLTAGE WARNING**: This clock generates **170V DC** to power the Nixie tubes. It can cause a severe electric shock or injury. **Do not touch the PCB while it is powered.** Always unplug the power before touching, servicing, or modifying the hardware.

![NosClock Assembly](images/clock.jpg)

---

## ✨ Key Features

- **Flicker-Free High-Voltage Shift Register Driving**:
  Uses dedicated high-voltage shift register drivers (**[HV5222PJ](https://www.microchip.com/en-us/product/HV5222)**) instead of traditional tube multiplexing. This removes display flicker completely and allows very low tube brightness, perfect for an unobtrusive night mode.

- **Dual RGB LEDs per Digit & RGB Colons**:
  Each Nixie tube is lit from below by **two [SK6812 MINI](https://mouser.com/datasheet/2/737/SK6812MINI_REV02_EN-1501726.pdf) addressable RGB LEDs**, and every colon dot is an RGB LED (4 dots driven by the **[AW9523B](https://www.awinic.com/en/product-detail/AW9523B)** I2C driver). This enables [effects](#home-assistant) like *DigitSync*, *Scanner*, *ScannerDual*, and *ScannerSplit*.

- **Smart Home Integration (Home Assistant via ESPHome)**:
  Control tube brightness, backlight colors, effects, and display power from [Home Assistant](#home-assistant), and use the clock in [automations](#automation-ideas).

- **Dual Time Synchronization (NTP + Battery-Backed RTC)**:
  Time is synchronized via **[NTP](https://en.wikipedia.org/wiki/Network_Time_Protocol)** over Wi-Fi. When offline or after a power loss, the onboard Real-Time Clock (**[DS3231MZ](https://www.analog.com/media/en/technical-documentation/data-sheets/DS3231M.pdf)**) with a CR1220 backup battery keeps the time.

- **CO2 Sensor and Expandable I2C Interface**:
  A **[Sensirion SCD41](https://sensirion.com/media/documents/48C4B71E/66432D15/Sensirion_CO2_Sensors_SCD4x_Datasheet.pdf)** CO2, temperature, and humidity module can be soldered straight to the back of the board (`U5`). A 4-pin I2C connector (`J2`) lets you plug in other sensors instead.

---

## 🔧 Technical Specifications

NosClock uses a custom 2-layer PCB (144 × 60 mm) designed in **[KiCad](https://www.kicad.org/)**, with an enclosure designed in **[Autodesk Fusion 360](https://www.autodesk.com/products/fusion-360)**. The board has an onboard 170V DC boost converter, 32-channel high-voltage shift register drivers, and power regulation from a single 12V DC input.

![NosClock Custom PCB](images/pcb.jpg)

- **Microcontroller**: Espressif [ESP32-C3-MINI-1](https://www.espressif.com/sites/default/files/documentation/esp32-c3-mini-1_datasheet_en.pdf) module (RISC-V 32-bit single-core CPU, 2.4GHz Wi-Fi 4, Bluetooth 5 LE).
- **Nixie Display Tubes**: 6x **[IN-12B](https://s.click.aliexpress.com/e/_c3cIzvbx)** cold-cathode Nixie tubes.
- **High-Voltage Boost Supply**: Step-up converter built around the [UC3843](https://www.ti.com/lit/ds/symlink/uc3843.pdf) PWM controller and [FQD12N20L](https://www.onsemi.com/pdf/datasheet/fqd12n20l-d.pdf) 200V MOSFET, converting 12V DC to **170V DC** for the tube anodes.
- **Low-Voltage Power Supply**:
  - [MP2307](https://www.monolithicpower.com/en/documentview/productdocument/index/doc_url/%2Fm%2Fp%2Fmp2307_r1.9.pdf) 3A synchronous buck converter: 12V → 5V.
  - [AP7361-33](https://www.diodes.com/assets/Datasheets/AP7361.pdf) 1A LDO regulator: 5V → 3.3V for the ESP32-C3 and logic.
- **Display Driver & Logic**:
  - 2x Microchip [HV5222PJ](https://www.microchip.com/en-us/product/HV5222) 32-channel high-voltage shift registers in PLCC-44 sockets.
  - [CD4504](https://www.ti.com/lit/ds/symlink/cd4504b.pdf) CMOS hex level shifter and [SN74LV1T34](https://www.ti.com/lit/ds/symlink/sn74lv1t34.pdf) logic buffer.
- **Timekeeping**: [DS3231MZ](https://www.analog.com/media/en/technical-documentation/data-sheets/DS3231M.pdf) I2C Real-Time Clock with CR1220 battery backup and NTP synchronization.
- **Sensors**:
  - Sensirion [SCD4x / SCD41](https://sensirion.com/media/documents/48C4B71E/66432D15/Sensirion_CO2_Sensors_SCD4x_Datasheet.pdf) CO2, temperature, and humidity module (optional, `U5` on the back of the board, I2C address `0x62`).
- **RGB Backlight**: 12x [SK6812MINI](https://mouser.com/datasheet/2/737/SK6812MINI_REV02_EN-1501726.pdf) addressable RGB LEDs under the tubes (a variant with a [non-standard pinout](#sk6812mini-pinout)), plus 4x RGB colon LEDs driven by an [AW9523B](https://www.awinic.com/en/product-detail/AW9523B) I2C LED driver. A 5 kHz PWM switch on their common anode (GPIO0) dims them far below the AW9523B's lowest step.
- **Button**: `SW1` on GPIO1 turns the display on or off.
- **Status LED**: `D5` on GPIO4 (lights when the pin is low), shows that the ESP32 is running.
- **Power & Connectivity**:
  - 12V DC input via 2-pin JST-XH connector (`J3`), see [power adapter](#you-will-also-need).
  - 4-pin PicoBlade connector (`J1`: 5V, D+, D-, GND) for flashing the firmware over USB with a [cable you make yourself](#you-will-also-need). Its 5V pin goes straight to the +5V rail: it powers the board during the first assembly steps, and must stay unconnected once the board runs from 12V.
  - Solder jumpers `JP3`, `JP4` connect the power blocks one at a time during [assembly](#step-3--solder-the-board).

Schematics and PCB layout (KiCad): [`hardware/`](hardware/).

---

## 🛠️ How to Build Your Own NosClock

1. [Order the components](#step-1--order-the-components)
2. [Order the PCB](#step-2--order-the-pcb)
3. [Solder the board](#step-3--solder-the-board)
4. [3D-print the enclosure](#step-4--3d-print-the-enclosure)
5. [Flash the firmware](#step-5--flash-the-firmware)
6. [Use your clock](#step-6--use-your-clock)

---

### Step 1 — Order the components

Prices are in USD, checked on 2026-09-23. They are item prices only: shipping depends on your country and is not included.

- **Needed**: how many parts go on the board.
- **Order**: how many lots to buy × pieces per lot (sellers often sell only in packs of 2, 5, 10, etc.).
- **Total**: lot price × number of lots.

> **Note:** AliExpress prices change often, and listings can be removed or go out of stock. If a link is broken or a part is unavailable, please [open an issue](https://github.com/hulakov/NosClock/issues) so the list can be updated.

#### Nixie Tubes

| Part | Needed | Order | Lot Price | Total | Link |
|---|---|---|---|---|---|
| IN-12B (NOS) | 6 | 6 × 1 pc | $17.10 | **$102.60** | [buy](https://s.click.aliexpress.com/e/_c3cIzvbx) |

**Nixie tubes total: $102.60**

#### Components

| # | Part | Reference | Needed | Order | Lot Price | Total | Link |
|---|---|---|---|---|---|---|---|
| 1 | ESP32-C3-MINI-1 (N4) | U3 | 1 | 1 × 1 pc | $2.73 | $2.73 | [buy](https://s.click.aliexpress.com/e/_c3xMgjCH) |
| 2 | DS3231MZ SOIC-8 | U1 | 1 | 1 × 2 pcs | $5.22 | $5.22 | [buy](https://s.click.aliexpress.com/e/_c3K8PI7B) |
| 3 | AP7361-33ER-13 SOT-223 | U7 | 1 | 1 × 10 pcs | $6.95 | $6.95 | [buy](https://s.click.aliexpress.com/e/_c3g1RG4p) |
| 4 | MP2307DN-LF-Z SOIC-8 | U8 | 1 | 1 × 5 pcs | $2.02 | $2.02 | [buy](https://s.click.aliexpress.com/e/_c3VXoHP7) |
| 5 | UC3843A SOIC-8 | U9 | 1 | 1 × 10 pcs | $1.62 | $1.62 | [buy](https://s.click.aliexpress.com/e/_c2Jymwnr) |
| 6 | CD4504BPWR TSSOP-16 | U4 | 1 | 1 × 5 pcs | $2.22 | $2.22 | [buy](https://s.click.aliexpress.com/e/_c3nhAJI1) |
| 7 | SN74LV1T34DBVR SOT-23-5 | U6 | 1 | 1 × 10 pcs | $2.27 | $2.27 | [buy](https://s.click.aliexpress.com/e/_c4NBrHu5) |
| 8 | HV5222PJ PLCC-44 | U10, U11 | 2 | 2 × 1 pc | $3.68 | $7.36 | [buy](https://s.click.aliexpress.com/e/_c4b2e8wd) |
| 9 | PLCC-44 SMD socket | U10, U11 | 2 | 1 × 5 pcs | $1.42 | $1.42 | [buy](https://s.click.aliexpress.com/e/_c301jgO5) |
| 10 | AW9523BTQR QFN-24 | U2 | 1 | 1 × 5 pcs | $1.54 | $1.54 | [buy](https://s.click.aliexpress.com/e/_c37MUf2v) |
| 11 | FQD12N20L TO-252 | Q3 | 1 | 1 × 10 pcs | $2.14 | $2.14 | [buy](https://s.click.aliexpress.com/e/_c3Ir5ABP) |
| 12 | MMBTA92 SOT-23 (PNP), colon PWM switch | Q1 | 1 | — | — | — | — |
| 13 | MMBTA42 SOT-23 (NPN), colon PWM switch | Q2 | 1 | — | — | — | — |
| 14 | ES1J SMA | D6 | 1 | 1 × 50 pcs | $0.38 | $0.38 | [buy](https://s.click.aliexpress.com/e/_c4tBW6Tn) |
| 15 | SK6812MINI 3535 ("BL" variant), [see the pinout note](#sk6812mini-pinout) | D7–D18 | 12 | 1 × 50 pcs | $5.63 | $5.63 | [buy](https://s.click.aliexpress.com/e/_c4mkH7AZ) |
| 16 | RGB LED 5 mm, 4-pin, common anode (Diffused A) | D1–D4 | 4 | 1 × 20 pcs | $1.36 | $1.36 | [buy](https://s.click.aliexpress.com/e/_c4UarZrj) |
| 17 | LED 0805, any color (status) | D5 | 1 | — | — | — | — |
| 18 | Inductor 10 µH, 0630 | L1 | 1 | 1 × 10 pcs | $1.53 | $1.53 | [buy](https://s.click.aliexpress.com/e/_c2QJm98H) |
| 19 | Inductor 100 µH, 1040 (10×10×4 mm) | L2 | 1 | 1 × 5 pcs | $0.98 | $0.98 | [buy](https://s.click.aliexpress.com/e/_c3tJ6fpJ) |
| 20 | PicoBlade 1.25 mm 4-pin, vertical THT (Molex 53047-0410) | J1, J2 | 2 | — | — | — | — |
| 21 | Tactile push button 6×6 mm, 9.5 mm tall | SW1 | 1 | — | — | — | — |
| 22 | JST XH 2.54 2-pin (12 V input) | J3 | 1 | 1 × 10 sets | $0.94 | $0.94 | [buy](https://s.click.aliexpress.com/e/_c4mU6YRR) |
| 23 | CR1220 SMD battery holder | BT1 | 1 | 1 × 10 pcs | $1.49 | $1.49 | [buy](https://s.click.aliexpress.com/e/_c4tPLXGV) |
| 24 | Resistor kit 0603 (80 values × 50 pcs): 10R, 330R, 1K ×4, 4.7K ×4, 6.8K, 7.5K, 10K ×6, 30K, 47K, 100K, 150K | R1–R16, R18–R20, R22, R23, R25 | 22 | 1 kit | $5.62 | $5.62 | [buy](https://s.click.aliexpress.com/e/_c2JDtiGD) |
| 25 | Resistor 1206 20K | R27–R32 | 6 | 1 × 100 pcs | $2.25 | $2.25 | [buy](https://s.click.aliexpress.com/e/_c3f9k8vb) |
| 26 | Resistor 1206 340K 1% | R17, R21 | 2 | — | — | — | — |
| 27 | Resistor 2512 0.25R (R250) | R24, R26 | 2 | 1 × 20 pcs | $0.55 | $0.55 | [buy](https://s.click.aliexpress.com/e/_c42NNZqh) |
| 28 | Capacitor 0603 100nF 50V | 24 positions | 24 | 1 × 200 pcs | $2.10 | $2.10 | [buy](https://s.click.aliexpress.com/e/_c3ccEhY9) |
| 29 | Capacitor kit 0603 (16 values × 20 pcs): 1nF ×3, 10nF, 100pF | C7, C10, C21, C25, C26 | 5 | 1 kit | $2.35 | $2.35 | [buy](https://s.click.aliexpress.com/e/_c3myvgN3) |
| 30 | Capacitor 0603 3.9nF 50V | C19 | 1 | 1 × 100 pcs | $1.50 | $1.50 | [buy](https://s.click.aliexpress.com/e/_c4WOeHQD) |
| 31 | Capacitor 0805 10uF, **10V or more** (on 5V and 3.3V) | C3, C4, C13 | 3 | 1 × 100 pcs | $1.22 | $1.22 | [buy](https://s.click.aliexpress.com/e/_c34ZUVWt) |
| 32 | Capacitor 0805 10uF, **25V or more**, X5R/X7R (on 12V) | C14, C15 | 2 | — | — | — | — |
| 33 | Capacitor 0805 22uF, **10V or more** | C16, C17 | 2 | 1 × 100 pcs | $1.75 | $1.75 | [buy](https://s.click.aliexpress.com/e/_c3dSRT0z) |
| 34 | Capacitor 0805 1uF | C1 | 1 | 1 × 100 pcs | $1.03 | $1.03 | [buy](https://s.click.aliexpress.com/e/_c2I0ySdj) |
| 35 | Electrolytic capacitor 4.7uF 400V (D10 mm, P5 mm) | C22 | 1 | 1 × 20 pcs | $0.88 | $0.88 | [buy](https://s.click.aliexpress.com/e/_c3bL90ut) |
| 36 | Electrolytic capacitor 220uF 35V (D6.3 mm, P2.5 mm) | C23 | 1 | 1 × 20 pcs | $3.79 | $3.79 | [buy](https://s.click.aliexpress.com/e/_c3tpnO1T) |

**Components total: $70.84**

Rows marked "—" have no link yet and are not included in the total.

Ceramic capacitors lose much of their capacitance at DC voltage (DC bias), and the closer to their rating, the more they lose. A 10uF 0805 rated 25V keeps only about 3uF at 12V. Never use 10V parts for `C14` and `C15`: they sit on the 12V input.

The solder jumpers `JP1`–`JP4` are bare pads on the PCB: you only need solder for them.

#### SK6812MINI pinout

> [!WARNING]
> The backlight LEDs `D7`–`D18` sold in the [linked listing](https://s.click.aliexpress.com/e/_c4mkH7AZ) do **not** use the pin order from the official [SK6812MINI datasheet](https://mouser.com/datasheet/2/737/SK6812MINI_REV02_EN-1501726.pdf). The seller gives no datasheet for them. The pin order below was found on real LEDs from the listing, and the PCB is made for it:
>
> | Pin | Linked listing (PCB) | Official datasheet |
> |---|---|---|
> | 1 | VDD | DOUT |
> | 2 | DOUT | VSS (GND) |
> | 3 | VSS (GND) | DIN |
> | 4 | DIN | VDD |
>
> The pins are in the same order around the LED, just shifted by one. A part that follows the official datasheet is the same LED turned by 90°.
>
> - The marked (cut) corner of each LED footprint on the PCB is **pad 3, GND**.
> - Buy the LEDs from the linked listing. LEDs from another seller may follow the official datasheet: then they must be soldered turned by 90°.
> - Solder `D7` first (it is the first LED in the chain) and test it with [`SK6812_Test`](arduino/SK6812_Test/SK6812_Test.ino) before you solder the other eleven.


#### Grand Total

| | Total |
|---|---|
| Nixie tubes | $102.60 |
| Components | $70.84 |
| **Grand total (excluding shipping)** | **$173.44** |

#### You will also need

- A **12 V DC power adapter** (at least 1 A). Connect it to the JST XH connector from [row 20](#components).
- A **CR1220 coin cell battery** for the [clock backup](#-technical-specifications) (keeps the time when the power is off).
- A **USB flashing cable** with a 4-pin PicoBlade 1.25 mm plug for `J1`. Make it from a USB data cable (a charge-only cable has no data wires and will not work) and a PicoBlade pigtail. The pin names are printed on the board next to `J1`:

  | `J1` pin | Signal | Usual USB wire color |
  |---|---|---|
  | 1 | 5V | red |
  | 2 | D+ | green |
  | 3 | D- | white |
  | 4 | GND | black |

  Make the 5V wire easy to disconnect (for example, leave its contact loose in the plug housing): it is only used until [step 3.6](#36-switch-to-12v-power).
- *(Optional)* A **Sensirion SCD41** module (13.4 × 21.6 mm, pins GND, VCC, SCL, SDA) if you want CO2, temperature and humidity readings ([datasheet](https://sensirion.com/media/documents/48C4B71E/66432D15/Sensirion_CO2_Sensors_SCD4x_Datasheet.pdf)). It is soldered to the back of the board (`U5`) on bare pin headers, without the plastic spacer. You can also connect it to `J2` with a 4-pin PicoBlade cable instead.

---

### Step 2 — Order the PCB

The PCB is ordered as a bare board (no parts soldered). You solder the components from [Step 1](#step-1--order-the-components) yourself ([Step 3](#step-3--solder-the-board)).

1. Download the Gerber file: **[NosClock.zip](hardware/production/NosClock.zip)**. Do not unzip it.
2. Open [jlcpcb.com](https://jlcpcb.com/) and click **Add gerber file**. Upload `NosClock-gerber.zip`.
3. JLCPCB reads most settings from the file. Check that they look like this:

   | Setting | Value |
   |---|---|
   | Base Material | FR-4 |
   | Layers | 2 |
   | Dimensions | 144 × 60 mm (filled in automatically) |
   | PCB Qty | 5 (the minimum order) |
   | PCB Thickness | 1.6 mm |
   | PCB Color | any color you like |
   | Surface Finish | HASL (lead-free) or ENIG. ENIG is flatter and makes the small chips easier to solder |
   | PCB Assembly | **off** |

4. *(Optional, recommended)* Turn on **SMT Stencil**. A stencil makes it much easier to apply solder paste to the small chips.
5. Click **Save to Cart**, then check out and pick a shipping method.

---

### Step 3 — Solder the board

The [interactive BOM](hardware/bom/ibom.html) shows where each part goes on the board. Download the file and open it in your browser.

Solder the board **one block at a time** and test each block before moving on. A fault then shows up right away, and it cannot damage parts you have not soldered yet. The test sketches are in [`arduino/`](arduino/). Open them in the Arduino IDE with the ESP32 core installed, board **ESP32C3 Dev Module**, **USB CDC On Boot: Enabled**.

#### Solder jumpers

The board has four solder jumpers. All four come **open** from the factory.

| Jumper | Connects | During bring-up | Normal use |
|---|---|---|---|
| `JP1` PWM_BYPASS | colon LED anodes → +5V, bypassing the PWM switch `Q1` | only if the colon dots flicker | **open** |
| `JP2` BOOT | GPIO9 → GND (boot mode) | only if flashing fails, see 3.1 | **open** |
| `JP3` BUCK_5V | 5V buck (MP2307) output → +5V rail | soldered in 3.6 | soldered |
| `JP4` BOOST_12V | +12V → 170V boost (UC3843) | soldered in 3.5 | soldered |

To close a jumper, bridge its two pads with solder. To open it again, remove the solder with desoldering braid and check with a multimeter that the pads are no longer connected.

> [!WARNING]
> The 5V pin of `J1` is wired straight to the +5V rail. Once `JP3` is soldered, never connect the 5V wire of the flashing cable: the USB port and the 5V buck would then drive the same rail, and USB power would leak back through the buck into the 12V side. Connect only D+, D- and GND.

Measure voltages against one of the `GND` test points.

#### 3.1 ESP32 and USB

Solder: `J1` (PicoBlade), `U7` with `C11`, `C12`, `C13`, `U3` (ESP32-C3) with `C5`, `C4`, `R1`, `C1`, `R2`, `R3`, `R5`, the status LED `D5` with `R12`, and the button `SW1`. Leave `JP2` open.

Test:
1. Plug in the [flashing cable](#you-will-also-need) with all four wires. The board takes 5V from USB through `J1`. Check about 5V on test point `5V` and 3.3V on `3V3`.
2. Flash [`StatusLED_Test`](arduino/StatusLED_Test/StatusLED_Test.ino). The status LED blinks once a second, and the serial monitor prints the chip info and `alive`.
3. Press the button: the serial monitor shows it, and the LED blinks fast while the button is held.

If the board does not show up as a USB port, bridge `JP2` (BOOT) with tweezers while you plug in USB, flash, then release it.

#### 3.2 Real-time clock

Solder: `U1` (DS3231MZ), `C6`, the battery holder `BT1`. Insert a CR1220 battery.

Test: flash [`DS3231_Test`](arduino/DS3231_Test/DS3231_Test.ino). It must find `0x68` on the I2C bus. Send `c` to set the time, unplug USB for a minute, plug it back in: the time must still be correct.

#### 3.3 Colon LEDs

Solder: `U2` (AW9523B), `C2`, `C3`, `R4`, the anode PWM switch `Q1` (MMBTA92), `Q2` (MMBTA42), `R6`–`R9`, `C7`, the RGB LEDs `D1`–`D4`. Leave `JP1` open.

Test: flash [`AW9523B_Test`](arduino/AW9523B_Test/AW9523B_Test.ino). Each colon LED lights red, then green, then blue. Send `p10`, then `p3`: the dots must get dimmer without visible flicker. `p100` turns the switch fully on again.

If the dots flicker at low brightness, set `dots_pwm_min: 100%` in the [ESPHome config](esphome/nosclock.yaml) to turn the PWM off, or bridge `JP1`. The AW9523B alone then dims the dots, like on v2.

#### 3.4 Tube backlight

Solder: `U6` (SN74LV1T34), `R11`, the SK6812MINI LEDs `D7`–`D18` with their capacitors `C28`–`C33` and `C35`–`C40`. Check the LED orientation first: see [SK6812MINI pinout](#sk6812mini-pinout). Solder `D7` first (it is the first LED in the chain), test it, then solder the rest.

Test: flash [`SK6812_Test`](arduino/SK6812_Test/SK6812_Test.ino). One LED at a time runs through all twelve in red, green and blue. Keep the brightness low: at full white the LEDs draw more than a USB port can give.

#### 3.5 Power supplies

Unplug USB before soldering. The rest of the tests in this step only need a multimeter.

Solder:
- 12V input: `J3`.
- 5V buck: `U8` (MP2307), `L1`, `C10`, `C14`–`C19`, `R13`–`R16`.
- 170V boost: `U9` (UC3843), `Q3`, `L2`, `D6`, `C20`–`C26`, `R17`–`R26`.

Test:
1. Connect the 12V adapter (USB unplugged). Check 12V on test point `12V`, and about 5V on the `JP3` pad on the MP2307 side. The rest of the board stays off, because `JP3` is open.
2. Disconnect 12V and bridge `JP4`.
3. Connect 12V again and check about 170V on test point `170V`. **High voltage: touch the board only with the probe.**
4. Disconnect 12V and wait until test point `170V` drops below 30V (a few seconds) before you touch the board.

#### 3.6 Switch to 12V power

1. Unplug USB and disconnect the 5V wire of the flashing cable (see the warning in [Solder jumpers](#solder-jumpers)).
2. Bridge `JP3`.
3. Connect only the 12V adapter. Check 5V and 3.3V on the test points. Flash `StatusLED_Test` again over USB (D+, D-, GND only): the status LED must blink.

From now on the board always runs from 12V. You can still connect USB to flash it or read logs, but never with the 5V wire.

#### 3.7 Nixie tubes

Unplug 12V and wait for the 170V to discharge.

Solder: the level shifter `U4` (CD4504) with `C8`, `C9`, the pull-down `R10`, the HV5222 sockets `U10`, `U11` with `C27`, `C34`, the anode resistors `R27`–`R32`, and the tubes `NX1`–`NX6`. Insert the HV5222 chips into the sockets, with the bevelled corner matching the socket.

Test: connect 12V and USB, flash [`IN12_Test`](arduino/IN12_Test/IN12_Test.ino). All six tubes show the same digit, stepping 1…9. Check that every digit of every tube lights fully. Send a number 0–100 in the serial monitor to change the brightness.

#### 3.8 CO2 sensor (optional)

Unplug 12V and wait for the 170V to discharge.

Solder the SCD41 module `U5` to the **back** of the board on bare pin headers, with the sensor facing away from the board. Match the pin names printed on the module with the ones on the footprint (GND, VCC, SCL, SDA). Or plug the module into `J2` with a PicoBlade cable instead.

Test: connect 12V and USB, flash [`SCD41_Test`](arduino/SCD41_Test/SCD41_Test.ino). It must find `0x62` on the I2C bus and print CO2, temperature and humidity every 5 seconds. Breathe on the sensor: CO2 must rise. Send `t` to run the sensor self-test.

The board is done. Flash the real firmware in [Step 5](#step-5--flash-the-firmware).

---

### Step 4 — 3D-print the enclosure

1. Download the STL files from the [`enclosure/`](enclosure/) folder ([online preview](https://a360.co/4aOHyom)).
2. Print them with **PLA** or **PETG**. A 0.2 mm layer height works well.
3. Put the soldered board with the tubes into the enclosure.

---

### Step 5 — Flash the firmware

The clock runs on **[ESPHome](https://esphome.io/)**. The easiest way to flash it is with the **[ESPHome Device Builder](https://esphome.io/guides/getting_started_hassio/)** add-on in [Home Assistant](https://www.home-assistant.io/). You only need a USB cable for the first flash. After that, updates install over Wi-Fi.

#### 5.1 Install ESPHome Device Builder

1. [Open the ESPHome Device Builder add-on in your Home Assistant](https://my.home-assistant.io/redirect/supervisor_addon/?addon=5c53de3b_esphome&repository_url=https%3A%2F%2Fgithub.com%2Fesphome%2Fhome-assistant-addon) (or go to **Settings → Add-ons → Add-on Store** and find **ESPHome Device Builder**).
2. Click **Install**, then **Start**, then **Open Web UI**.

#### 5.2 Add the NosClock configuration

1. In ESPHome Device Builder, click **Secrets** (top-right corner) and add these lines with your own values:
   ```yaml
   wifi_ssid: "Your_WiFi_Name"
   wifi_password: "Your_WiFi_Password"
   nosclock_ap_password: "Any_Password_For_Fallback_Hotspot"
   nosclock_api_key: "Your_API_Encryption_Key"
   nosclock_ota_password: "Any_Password_For_Updates"
   ```
   To get `nosclock_api_key`, open the [ESPHome API page](https://esphome.io/components/api.html#configuration-variables). It generates a random key for you. Copy the key and save it somewhere, because you will need it again in [step 5.4](#54-add-the-clock-to-home-assistant).
2. Click **+ New Device** → **Continue** → enter the name `nosclock` → choose **ESP32-C3** → **Skip**.
3. On the new `nosclock` card, click **Edit**. Delete everything in the file and paste the contents of [`esphome/nosclock.yaml`](esphome/nosclock.yaml). Click **Save**.
4. *(Optional)* In the file, change `timezone: "Europe/Kiev"` to [your time zone](https://en.wikipedia.org/wiki/List_of_tz_database_time_zones) and `altitude_compensation: 180m` to your altitude.

#### 5.3 Flash over USB (first time only)

1. On the `nosclock` card, click **⋮ → Install → Manual download**. Wait for the build to finish (the first build takes a few minutes), then choose **Factory format** to download the `.bin` file.
2. Connect the clock to your computer with the [flashing cable](#you-will-also-need) (D+, D-, GND only, if the clock is powered from 12V).
3. Open [web.esphome.io](https://web.esphome.io) in **Chrome** or **Edge**. Click **Connect** and select the clock's serial port.
4. Click **Install**, select the downloaded `.bin` file, and wait until it finishes.

#### 5.4 Add the clock to Home Assistant

1. Unplug the USB cable and power the clock from the [12 V adapter](#you-will-also-need). It connects to your Wi-Fi.
2. In Home Assistant, go to **[Settings → Devices & services](https://my.home-assistant.io/redirect/integrations/)**. You will see **NosClock** as a discovered device. Click **Configure**.
3. When it asks for the encryption key, paste your `nosclock_api_key` from [step 5.2](#52-add-the-nosclock-configuration).

To install future updates, click **⋮ → Install → Wirelessly** on the `nosclock` card. You do not need the USB cable anymore.

> [!TIP]
> If the clock cannot connect to your Wi-Fi (for example, the password is wrong), it creates its own Wi-Fi network called **NosClock Fallback Hotspot**. Connect to it with your `nosclock_ap_password`. A page opens where you can choose your Wi-Fi network.

<details>
<summary>Advanced: flash with the ESPHome command line instead</summary>

1. [Install ESPHome](https://esphome.io/guides/installing_esphome/): `pip install esphome`
2. Clone [this repository](https://github.com/hulakov/NosClock) and create `esphome/secrets.yaml` with the same lines as in [step 5.2](#52-add-the-nosclock-configuration).
3. Connect the clock via the flashing cable and run:
   ```bash
   esphome run esphome/nosclock.yaml
   ```
</details>

---

### Step 6 — Use your clock

The clock gets the time from the internet over Wi-Fi. When there is no internet, it keeps time with its built-in battery-backed clock.

#### Button

- **`SW1`**: turns the tubes and the backlight on or off. It also shows up in Home Assistant as **Button**, so you can use it in your automations.

#### Home Assistant

Go to **[Settings → Devices & services](https://my.home-assistant.io/redirect/integrations/) → ESPHome → NosClock** to control the clock:

- **Tubes** (light): turn the tubes on or off and set their brightness.
- **Backlight** (light): the color and brightness of the RGB lights under the tubes.
- **Dots** (light): the color and brightness of the colon dots.
- **Display Effect** (select): the backlight effect. The options are `Solid`, `Static`, `DigitSync`, `Scanner`, `ScannerDual`, `ScannerSplit`, and `Cycle`.
- **Sensors**: with the [optional SCD41 module](#you-will-also-need) you get CO2, Ambient Temperature, Ambient Humidity, and **High CO2 Alert** (turns on above 1500 ppm).

You can also open the clock's web page at [http://nosclock.local](http://nosclock.local).

![Home Assistant Integration](images/home-assistant.jpg)

![ESPHome Controls](images/esphome.jpg)

#### Automation ideas

- **Air raid alerts (Повітряна тривога)**: install the [NosAlert](https://github.com/hulakov/NosAlert) integration and [create an automation](https://www.home-assistant.io/docs/automation/basics/) that changes the backlight color or effect when an alert starts in your region.
- **Night mode**: lower the tube brightness at night and turn it back up in the morning.
- **High CO2 warning**: flash the backlight red when **High CO2 Alert** turns on.

---

## 💛 Support the Project

If you like NosClock, you can support its development:

[![Support the project — monobank jar](https://img.shields.io/badge/Support%20the%20project-monobank%20jar-000000?style=for-the-badge&logo=buymeacoffee&logoColor=white)](https://send.monobank.ua/jar/8Sp4xhmNX3)

---

## 📄 License

This project is licensed under open-source terms. See project files for details.
