# Darksun19 — ESP32 + MAX17043 + LCD

A starter project for the parts you have on the bench:

- **ESP32** dev board (DevKitC, WROOM-32, etc.)
- **MAX17043** LiPo fuel-gauge breakout (e.g. SparkFun / generic clones)
- An **LCD** — the example here targets a 16×2 HD44780 with a PCF8574 I²C backpack.
  Notes on SSD1306 OLED and SPI TFTs are at the bottom.
- A single-cell **3.7 V LiPo** battery (the thing you actually want to measure)

The firmware lives in [`firmware/battery_monitor/`](firmware/battery_monitor/).

---

## What you can build with these parts

All of these reuse the same wiring; only the firmware changes.

1. **Battery monitor / fuel gauge display** *(this repo's example)*
   Show live cell voltage and state-of-charge (%) on the LCD. Add a low-battery
   warning that blinks the backlight under, say, 15 %.
2. **Portable Wi-Fi gadget with a battery bar**
   Anything you already run on the ESP32 (web dashboard, MQTT sensor, BLE
   beacon, clock, weather station) gets a battery indicator on the LCD for
   free. The MAX17043 lets you show a real % instead of a dumb voltage bar.
3. **Data logger with battery-aware shutdown**
   Log sensor data to SD / SPIFFS / a server. When SoC drops below a threshold,
   flush buffers and go into deep sleep. The MAX17043 holds its state across
   ESP32 deep sleeps because it's powered straight from the cell.
4. **Power-bank style readout**
   Wire the MAX17043 across the cell of a DIY power bank and use the LCD as
   the front panel readout (V, %, and you can estimate mA from ΔSoC/Δt).
5. **Low-power BLE battery service**
   Expose the MAX17043 reading as a standard BLE Battery Service. The LCD
   becomes an on-device debug screen.

---

## Wiring

The MAX17043 and the I²C LCD share one I²C bus. Only two ESP32 GPIOs are used
for the bus, plus power.

```
                                +---------------------+
                                |     ESP32 board     |
                                |                     |
       +-- 5V (USB / VIN) ------|  5V  / VIN          |
       |                        |                     |
       |   +-- 3V3 -------------|  3V3                |
       |   |                    |                     |
       |   |   +-- GND ---------|  GND                |
       |   |   |                |                     |
       |   |   |     SDA -------|  GPIO21  (SDA)      |
       |   |   |     SCL -------|  GPIO22  (SCL)      |
       |   |   |      |   |     +---------------------+
       |   |   |      |   |
       |   |   |      |   |          MAX17043 breakout
       |   |   |      |   |       +-------------------+
       |   |   +------|---|------>| GND               |
       |   |          |   |       |                   |
       |   |          +---|------>| SDA               |
       |   |              +------>| SCL               |
       |   |                      |                   |
       |   |       Battery + ---->| BAT+  / VDD       |
       |   |       Battery - ---->| BAT-  / GND       |
       |   |                      +-------------------+
       |   |
       |   |                       I2C 16x2 LCD (PCF8574 backpack)
       |   |                      +-------------------+
       +---|--------------------->| VCC   (5V *)      |
           +--------------------->| GND               |
                  SDA ----------->| SDA               |
                  SCL ----------->| SCL               |
                                  +-------------------+
```

`*` Most blue 16×2 modules want 5 V for the LCD glass to be readable. The
PCF8574 backpack itself is happy from 3.3 V, but the LCD contrast often dies
below ~4.5 V. If you only have 3.3 V available (battery-only build), use an
**SSD1306 OLED** instead — see below.

### Pin summary

| Signal | ESP32 pin    | MAX17043 pin | LCD backpack pin |
| ------ | ------------ | ------------ | ---------------- |
| 3V3    | 3V3          | —            | —                |
| 5V     | 5V / VIN     | —            | VCC              |
| GND    | GND          | GND          | GND              |
| SDA    | GPIO21       | SDA          | SDA              |
| SCL    | GPIO22       | SCL          | SCL              |
| VBAT+  | (don't tie)  | BAT+ / VDD   | —                |
| VBAT−  | GND          | BAT− / GND   | —                |

### I²C addresses

- MAX17043 → **0x36** (fixed)
- LCD backpack → **0x27** (most common) or **0x3F** (some clones)

They don't collide, so it's safe to put both on the same bus. If your LCD lives
at 0x3F, change this line in `battery_monitor.ino`:

```cpp
LiquidCrystal_I2C lcd(0x27, 16, 2);
```

### Pull-ups and voltage levels — read this

The MAX17043 is **powered from the cell it monitors**, so its `VDD` is whatever
the battery is sitting at (3.0 V – 4.2 V for a normal LiPo). Most breakouts
include 10 kΩ I²C pull-ups tied to that `VDD`. With a fully charged cell, the
idle level on SDA/SCL can therefore sit around 4.2 V, which is above the
ESP32's 3.6 V absolute-maximum on GPIOs.

In practice many people get away with it because I²C is open-drain and the
ESP32 has clamp diodes, but the clean fix is one of:

- **Remove the on-board pull-ups** on the MAX17043 breakout (cut the jumper or
  desolder the resistors) and add a single pair of 4.7 kΩ pull-ups from
  SDA/SCL to the ESP32's **3.3 V** rail.
- Use a tiny I²C level shifter (BSS138 / TXS0108E module) between the ESP32
  and the MAX17043.

If your LCD backpack is 5 V powered, it also has 5 V pull-ups. Same fix
applies: prefer one shared pair of 3.3 V pull-ups for the whole bus.

For bench / hobby use with a single 3.7 V cell, the most common pragmatic path
is "leave it alone, it works", but you've been warned.

### Powering everything

- ESP32 from USB while developing.
- MAX17043 from the LiPo. **Don't** feed it from 3V3 — it can't measure a cell
  it isn't connected to.
- When you go portable: feed the LiPo into a TP4056 charger + protection
  board, take the protected battery output to both the MAX17043 and to a
  3.3 V boost/LDO that feeds the ESP32. The MAX17043 itself draws only a few
  µA so it doesn't matter for runtime.

---

## Firmware

The sketch is intentionally library-light: it talks to the MAX17043 directly
over `Wire` (no vendor library needed) and uses `LiquidCrystal_I2C` only for
the LCD.

Open [`firmware/battery_monitor/battery_monitor.ino`](firmware/battery_monitor/battery_monitor.ino)
in the Arduino IDE, or open the `firmware/battery_monitor/` folder in
PlatformIO. The PlatformIO config targets `esp32dev`.

What it does:

1. Brings up I²C on GPIO21/22 at 100 kHz.
2. Initialises the LCD, shows a splash.
3. Sends a `Quick Start` command to the MAX17043 so SoC settles fast on first
   power-up.
4. Every 2 seconds reads `VCELL` (12-bit, 1.25 mV/LSB) and `SOC` (8.8 fixed
   point %) and prints them to the LCD and the serial monitor at 115200 baud.

Expected output on the LCD:

```
Batt: 3.872 V
SOC : 74.3 %
```

### Quick troubleshooting

- **LCD shows nothing / only blocks** → turn the contrast pot on the backpack
  until faint blocks are barely visible, then `lcd.init()` will paint text.
- **LCD address wrong** → run an I²C scanner sketch; change `0x27` to
  whatever shows up.
- **Voltage reads as 0.000 V or 5.000 V** → MAX17043 isn't actually powered
  from the battery, or SDA/SCL are swapped.
- **SoC stuck or wildly wrong right after connecting the battery** → that's
  normal for the first minute; the `quickStart()` call cuts that down. After
  one full charge/discharge it self-calibrates.

---

## Variants

### SSD1306 OLED instead of HD44780

If you'd rather run from a single 3.3 V rail (cleaner battery build), swap the
16×2 module for a 0.96" SSD1306 OLED (also I²C, address `0x3C`). Wiring is
identical — VCC to 3V3, GND, SDA, SCL — and you'd swap `LiquidCrystal_I2C` for
`Adafruit_SSD1306` + `Adafruit_GFX` in the sketch.

### SPI TFT (ST7735 / ILI9341)

These don't share the I²C bus, they use SPI. Free wiring sketch:

| TFT pin | ESP32 pin |
| ------- | --------- |
| VCC     | 3V3       |
| GND     | GND       |
| SCK     | GPIO18    |
| MOSI    | GPIO23    |
| MISO    | GPIO19 (optional) |
| CS      | GPIO5     |
| DC      | GPIO2     |
| RST     | GPIO4     |
| BL      | 3V3 (or a PWM-capable GPIO) |

The MAX17043 stays on I²C (GPIO21/22) as above. Use TFT_eSPI or Adafruit's
GFX + ST7735/ILI9341 driver.
