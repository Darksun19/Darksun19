// ESP32 battery monitor (Arduino IDE version)
// ------------------------------------------------------------
// Same program as src/main.cpp, packaged for the Arduino IDE.
//
// In the Arduino IDE:
//   1. Install ESP32 boards (Boards Manager -> "esp32" by Espressif).
//   2. Library Manager -> install:
//        - "SparkFun MAX1704x Fuel Gauge Arduino Library"
//        - "LiquidCrystal I2C" by Frank de Brabander / Marco Schwartz
//   3. Select your ESP32 board, then Upload.
//
// Wiring (see README.md): both devices share one I2C bus.
//   ESP32 GPIO21 (SDA) -> MAX17043 SDA + LCD SDA
//   ESP32 GPIO22 (SCL) -> MAX17043 SCL + LCD SCL
//   3V3 -> VCC of both,  GND -> GND of both.

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <SparkFun_MAX1704x_Fuel_Gauge_Arduino_Library.h>

static const uint8_t LCD_ADDRESS = 0x27;  // try 0x3F if the LCD is blank
static const uint8_t LCD_COLUMNS = 16;
static const uint8_t LCD_ROWS = 2;

static const int I2C_SDA_PIN = 21;
static const int I2C_SCL_PIN = 22;

LiquidCrystal_I2C lcd(LCD_ADDRESS, LCD_COLUMNS, LCD_ROWS);
SFE_MAX1704X lipo(MAX1704X_MAX17043);

void setup() {
  Serial.begin(115200);
  delay(100);

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Battery monitor");

  if (!lipo.begin()) {
    Serial.println("MAX17043 not found. Check wiring/address (0x36).");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("MAX17043 not");
    lcd.setCursor(0, 1);
    lcd.print("found - wiring?");
    while (true) {
      delay(1000);
    }
  }

  lipo.quickStart();
  delay(1000);
  lcd.clear();
}

void loop() {
  float voltage = lipo.getVoltage();
  float soc = lipo.getSOC();

  if (soc > 100.0f) soc = 100.0f;
  if (soc < 0.0f) soc = 0.0f;

  Serial.printf("Voltage: %.2f V  |  Charge: %.0f %%\n", voltage, soc);

  lcd.setCursor(0, 0);
  lcd.printf("Batt: %5.2f V   ", voltage);
  lcd.setCursor(0, 1);
  lcd.printf("Charge: %3.0f %%   ", soc);

  delay(2000);
}
