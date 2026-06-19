/*
 * Alternative display: SSD1306 OLED (0.96", I2C, address 0x3C).
 *
 * Same MAX17043 fuel gauge, but drawn on an OLED instead of a 16x2 LCD.
 * The OLED is natively 3.3 V, so no level shifting is needed with the ESP32.
 *
 * Arduino IDE libraries required:
 *   - SparkFun MAX1704x Fuel Gauge Arduino Library
 *   - Adafruit SSD1306
 *   - Adafruit GFX Library
 *
 * Wiring (shared I2C bus):
 *   ESP32 GPIO21 -> SDA (gauge + OLED)
 *   ESP32 GPIO22 -> SCL (gauge + OLED)
 *   3V3 -> VCC, GND -> GND on both
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <SparkFun_MAX1704x_Fuel_Gauge_Arduino_Library.h>

constexpr uint8_t I2C_SDA_PIN = 21;
constexpr uint8_t I2C_SCL_PIN = 22;

constexpr uint8_t  OLED_ADDRESS = 0x3C;
constexpr uint8_t  OLED_WIDTH   = 128;
constexpr uint8_t  OLED_HEIGHT  = 64;

Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);
SFE_MAX1704X     fuelGauge(MAX1704X_MAX17043);

void setup() {
  Serial.begin(115200);
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println(F("SSD1306 not found"));
    while (true) delay(1000);
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print(F("Battery monitor"));
  display.display();

  if (!fuelGauge.begin()) {
    Serial.println(F("MAX17043 not found - connect a cell!"));
    while (true) delay(1000);
  }
  fuelGauge.quickStart();
  fuelGauge.setThreshold(15);
}

void loop() {
  const float voltage = fuelGauge.getVoltage();
  float soc = fuelGauge.getSOC();
  if (soc > 100.0f) soc = 100.0f;
  if (soc < 0.0f)   soc = 0.0f;

  display.clearDisplay();

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(F("Battery"));

  display.setTextSize(2);
  display.setCursor(0, 16);
  display.printf("%4.2f V", voltage);

  display.setTextSize(3);
  display.setCursor(0, 38);
  display.printf("%3d%%", static_cast<int>(soc + 0.5f));

  display.display();

  Serial.printf("V = %.3f V | SOC = %.1f %%\n", voltage, soc);
  delay(1000);
}
