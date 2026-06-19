// ESP32 battery monitor
// ------------------------------------------------------------
// Reads battery state of charge (%) and voltage from a MAX17043
// LiPo fuel gauge over I2C, and shows it on an I2C 16x2 LCD.
//
// Both the MAX17043 and the LCD live on the SAME I2C bus, so they
// share just two signal wires (SDA + SCL) plus power and ground.
//
// Default ESP32 I2C pins:
//   SDA -> GPIO21
//   SCL -> GPIO22
//
// I2C addresses (no conflict, so they coexist on one bus):
//   MAX17043 fuel gauge -> 0x36
//   16x2 LCD backpack   -> 0x27 (some modules use 0x3F)
//
// If the LCD stays blank, try changing LCD_ADDRESS to 0x3F.

#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <SparkFun_MAX1704x_Fuel_Gauge_Arduino_Library.h>

static const uint8_t LCD_ADDRESS = 0x27;
static const uint8_t LCD_COLUMNS = 16;
static const uint8_t LCD_ROWS = 2;

// Change these if you wired the I2C bus to different pins.
static const int I2C_SDA_PIN = 21;
static const int I2C_SCL_PIN = 22;

LiquidCrystal_I2C lcd(LCD_ADDRESS, LCD_COLUMNS, LCD_ROWS);
SFE_MAX1704X lipo(MAX1704X_MAX17043);

static void showFatal(const char *line1, const char *line2) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(line1);
  lcd.setCursor(0, 1);
  lcd.print(line2);
}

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
    showFatal("MAX17043 not", "found - wiring?");
    while (true) {
      delay(1000);
    }
  }

  // Restart fuel-gauge calculations from the current voltage.
  lipo.quickStart();
  delay(1000);
  lcd.clear();
}

void loop() {
  float voltage = lipo.getVoltage();  // battery voltage (V)
  float soc = lipo.getSOC();          // state of charge (%)

  if (soc > 100.0f) {
    soc = 100.0f;
  }
  if (soc < 0.0f) {
    soc = 0.0f;
  }

  Serial.printf("Voltage: %.2f V  |  Charge: %.0f %%\n", voltage, soc);

  lcd.setCursor(0, 0);
  lcd.printf("Batt: %5.2f V   ", voltage);
  lcd.setCursor(0, 1);
  lcd.printf("Charge: %3.0f %%   ", soc);

  delay(2000);
}
