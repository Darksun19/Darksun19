# Wiring: ESP32 + MAX17043 + LCD

## What each part does

| Part | Role |
| --- | --- |
| **ESP32** | The brain. 3.3 V logic, has hardware I²C and Wi-Fi/BLE. |
| **MAX17043** | Single-cell LiPo/Li-Ion **fuel gauge**. Reports cell **voltage** and **state-of-charge (%)** over I²C. Fixed address `0x36`. Has an `ALRT` interrupt pin for low-battery alerts. |
| **LCD** | Shows the readings. Two common types are covered below: a 16×2 character LCD (PCF8574 I²C backpack, `0x27`/`0x3F`) and an SSD1306 OLED (`0x3C`). |

## Project ideas (what you can do)

- **Battery monitor / fuel gauge display** – live voltage + % on the LCD. (This is the included firmware.)
- **Low-battery warning** – use the MAX17043 `ALRT` pin to flash the screen / sound a buzzer / put the ESP32 into deep sleep below a threshold.
- **Wi-Fi battery telemetry** – the ESP32 publishes battery % over MQTT / HTTP / a small web page (great for a solar or portable sensor node).
- **Runtime estimate** – log % over time and estimate remaining hours.

## The key idea: one shared I²C bus

The MAX17043 and (almost any) I²C LCD/OLED all talk I²C. Because they have **different addresses**, they share the **same two wires** (SDA + SCL). You do **not** need separate buses.

```
ESP32 GPIO21 (SDA) ──┬───────────────┬──────────────┐
                     │               │              │
ESP32 GPIO22 (SCL) ──┼──┬────────────┼──┬───────────┼──┬
                     │  │            │  │           │  │
                  MAX17043        I2C LCD         (OLED)
                  SDA SCL         SDA SCL          SDA SCL
                  0x36            0x27/0x3F         0x3C
```

## Connection table

### MAX17043 (e.g. SparkFun LiPo Fuel Gauge breakout)

| MAX17043 pin | Connect to | Notes |
| --- | --- | --- |
| `GND` | ESP32 `GND` | common ground |
| `VCC` | ESP32 `3V3` | powers the gauge IC and its I²C pull-ups |
| `SDA` | ESP32 `GPIO21` | I²C data |
| `SCL` | ESP32 `GPIO22` | I²C clock |
| `ALRT` | ESP32 `GPIO4` | optional low-battery interrupt (active LOW) |
| `CELL` / `BAT` (JST) | the LiPo cell `+` | the gauge measures **this** cell. **A battery must be connected or it reads nothing.** |
| `GND` (JST) | the LiPo cell `−` | |

> The breakout usually has a battery pass-through so the same cell can power your ESP32 (via a charger/boost or the dev board's battery input). The gauge only needs to *see* the cell on its `CELL` pin to measure it.

### 16×2 character LCD with PCF8574 I²C backpack

| LCD backpack pin | Connect to | Notes |
| --- | --- | --- |
| `GND` | ESP32 `GND` | |
| `VCC` | `5V` (`VIN`/USB) **or** `3V3` | The HD44780 panel is happiest at 5 V (brighter, better contrast). See the warning below. |
| `SDA` | ESP32 `GPIO21` | |
| `SCL` | ESP32 `GPIO22` | |

> ⚠️ **5 V I²C warning:** if you power the LCD backpack from 5 V, its on-board pull-up resistors pull SDA/SCL toward 5 V, and ESP32 GPIOs are **not 5 V tolerant**. Options:
> - Power the backpack from **3.3 V** (simplest; contrast may be a little dim — adjust the blue trimpot), **or**
> - Use a **bidirectional I²C level shifter** between the ESP32 and the 5 V backpack, **or**
> - Remove the backpack's pull-ups and rely on 3.3 V pull-ups elsewhere.

If `0x27` doesn't work, try `0x3F`. Run an I²C scanner sketch to confirm the address.

### SSD1306 OLED (recommended, native 3.3 V — see `examples/oled_ssd1306/`)

| OLED pin | Connect to |
| --- | --- |
| `GND` | ESP32 `GND` |
| `VCC` | ESP32 `3V3` |
| `SDA` | ESP32 `GPIO21` |
| `SCL` | ESP32 `GPIO22` |

The OLED runs at 3.3 V, so there is no level-shifting hassle — this is the easiest display to pair with an ESP32.

## Power notes

- Everything except the (optional) 5 V LCD runs at **3.3 V**.
- The MAX17043 should "see" the cell on its `CELL` input to report voltage/SOC. With **no battery connected it returns garbage / fails to init**.
- Add a shared `GND` between every device — this is the most common cause of "nothing works".
- The default ESP32 I²C pins are `GPIO21` (SDA) and `GPIO22` (SCL). Some boards (S2/S3/C3) differ — change them in `src/main.cpp` if needed.

## Find your I²C addresses

If a device doesn't show up, flash a quick scanner and watch the serial monitor:

```cpp
#include <Wire.h>
void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);           // SDA, SCL
  Serial.println("Scanning I2C...");
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      Serial.printf("Found device at 0x%02X\n", a);
    }
  }
}
void loop() {}
```

Expected results: `0x36` (MAX17043), `0x27` or `0x3F` (LCD), `0x3C` (OLED).
