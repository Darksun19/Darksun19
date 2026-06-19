# Darksun19 — ESP32 + MAX17043 battery monitor

A small starter project for reading a single-cell **LiPo/Li-Ion battery** with a
**MAX17043** fuel gauge on an **ESP32**, and displaying the voltage and
state-of-charge (%) on an I²C **LCD** (or OLED).

## What you can build

- **Battery gauge display** — live voltage + charge % on a 16×2 LCD (the firmware in `src/main.cpp`).
- **Low-battery alert** — the MAX17043 `ALRT` pin trips below a configurable % (default 15%).
- **Wi-Fi telemetry** — extend it to publish battery % over MQTT/HTTP from the ESP32.

## Hardware

| Part | Address | Notes |
| --- | --- | --- |
| ESP32 dev board | — | 3.3 V logic, I²C on GPIO21/22 by default |
| MAX17043 fuel gauge | `0x36` | needs a battery connected to read anything |
| 16×2 I²C LCD (PCF8574) | `0x27` / `0x3F` | or use the SSD1306 OLED example |

All devices share one I²C bus (different addresses). **Full hookup guide → [`docs/wiring.md`](docs/wiring.md).**

Quick version:

```
ESP32 3V3  -> MAX17043 VCC, LCD VCC*    (*see 5V warning in docs/wiring.md)
ESP32 GND  -> MAX17043 GND, LCD GND
ESP32 G21  -> MAX17043 SDA, LCD SDA     (I2C data)
ESP32 G22  -> MAX17043 SCL, LCD SCL     (I2C clock)
ESP32 G4   -> MAX17043 ALRT             (optional low-battery interrupt)
LiPo cell  -> MAX17043 CELL/BAT (JST)   (the cell being measured)
```

## Build & flash (PlatformIO)

```bash
pio run                 # compile
pio run -t upload       # flash
pio device monitor      # serial @115200
```

Prefer the Arduino IDE? Install the **SparkFun MAX1704x Fuel Gauge** and
**LiquidCrystal_I2C** libraries, then build `src/main.cpp` (or the OLED sketch
in `examples/oled_ssd1306/`).

## Layout

```
platformio.ini                 # board + library deps
src/main.cpp                   # MAX17043 -> 16x2 I2C LCD firmware
examples/oled_ssd1306/         # same, but on an SSD1306 OLED
docs/wiring.md                 # detailed wiring + power notes + I2C scanner
```

## Tips

- Nothing on the LCD? Try address `0x3F`, and adjust the contrast trimpot.
- MAX17043 won't init? Make sure a **battery is connected** to its CELL input and you share a common GND.
- Wrong I²C pins for your board (S2/S3/C3)? Change them at the top of `src/main.cpp`.
