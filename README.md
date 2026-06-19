# Darksun19 — ESP32 + MAX17043 + LCD battery monitor

A tiny, complete starter project that reads your LiPo battery's **charge level
(%) and voltage** with a **MAX17043** fuel gauge and shows it on a **16x2 I2C
LCD**, driven by an **ESP32**.

## What is each part?

| Part | What it does |
| --- | --- |
| **ESP32** | The microcontroller / brain. Reads the gauge and updates the display. Has Wi‑Fi + Bluetooth if you want to send the data somewhere later. |
| **MAX17043** | A "fuel gauge" chip for single‑cell LiPo/Li‑ion batteries. It estimates the battery's **state of charge (0–100%)** and reports the **cell voltage** over I2C. Address `0x36`. |
| **16x2 LCD (I2C)** | Cheap character display with a PCF8574 "backpack" so it talks over I2C. Address usually `0x27` (sometimes `0x3F`). |

## What can you build with it?

- A **battery percentage display** for any LiPo‑powered project (this repo).
- A **low‑battery warning** — blink the backlight or buzz a buzzer under, say, 15%.
- A **Wi‑Fi battery reporter** — the ESP32 can publish the % to MQTT / a web page / Home Assistant.
- A **runtime logger** — log voltage vs. time to see how fast your project drains a pack.
- A **USB power‑bank style gauge** for a portable build.

The MAX17043 only handles **measuring**. It does **not** charge the battery — use
a TP4056 (or similar) charger module for that.

## How to wire it

Everything (the MAX17043 **and** the LCD) sits on the **same I2C bus**, so they
share just two signal wires plus power and ground.

```
                +----------------------+
   Battery + ---| BAT+   MAX17043   SDA|---------+------------------+
   Battery - ---| BAT-              SCL|-------+ |                  |
                |                  VCC |--+    | |                  |
                |                  GND |--|--+ | |                  |
                +----------------------+  |  | | |                  |
                                          |  | | |                  |
   ESP32                                  |  | | |    16x2 I2C LCD  |
   +-------------------+                  |  | | |   +-----------+  |
   | 3V3            GND|------------------+--+-+-|---| GND   VCC |--+   (VCC -> 3V3)
   | GPIO21 (SDA)      |---------------------------+-| SDA       |
   | GPIO22 (SCL)      |-------------------------+---| SCL       |
   +-------------------+                             +-----------+
```

Connection table:

| Signal | ESP32 | MAX17043 | LCD (I2C) |
| --- | --- | --- | --- |
| Power | `3V3` | `VCC` | `VCC` |
| Ground | `GND` | `GND` | `GND` |
| I2C data | `GPIO21` (SDA) | `SDA` | `SDA` |
| I2C clock | `GPIO22` (SCL) | `SCL` | `SCL` |
| Battery | — | `BAT+` / `BAT-` to the LiPo cell | — |

Notes / tips:

- **Power the LCD from `3V3`, not `5V`.** The ESP32's I2C pins are 3.3 V logic.
  Many 16x2 backpacks run fine on 3.3 V (backlight is dimmer). If yours needs 5 V
  to display, power the LCD from `VIN/5V` but add a 3.3 V↔5 V **level shifter** on
  SDA/SCL so you don't feed 5 V into the ESP32.
- The two devices have **different I2C addresses** (`0x36` and `0x27`), so they
  don't clash on the shared bus.
- The SparkFun "LiPo Fuel Gauge" / "Battery Babysitter" breakout already has the
  needed I2C pull‑up resistors. If you use a bare chip, add `4.7kΩ` pull‑ups from
  SDA and SCL to `3V3`.
- If the LCD is blank, change `LCD_ADDRESS` in the code from `0x27` to `0x3F`.

## Flash it

### Option A — PlatformIO (recommended)

```bash
pio run            # compile
pio run -t upload  # flash the ESP32
pio device monitor # watch the serial output (115200 baud)
```

Libraries are installed automatically from `platformio.ini`.

### Option B — Arduino IDE

1. Install the **ESP32** boards (Boards Manager → search "esp32" by Espressif).
2. In Library Manager install:
   - **SparkFun MAX1704x Fuel Gauge Arduino Library**
   - **LiquidCrystal I2C**
3. Open `arduino/battery_monitor/battery_monitor.ino`, pick your ESP32 board, and Upload.

## Project layout

```
platformio.ini                         PlatformIO config + libraries
src/main.cpp                           Main firmware (PlatformIO)
arduino/battery_monitor/               Same firmware for the Arduino IDE
```

## How the code works

1. Start the I2C bus on `GPIO21`/`GPIO22`.
2. Initialize the LCD and the MAX17043.
3. Every 2 seconds, read `getVoltage()` and `getSOC()` (state of charge), then
   print them to the LCD and the serial monitor.
