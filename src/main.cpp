/*
 * ESP32 battery monitor
 * --------------------------------------------------------------------------
 * Reads a single-cell LiPo / Li-Ion battery using a MAX17043 fuel gauge and
 * shows the cell voltage + state-of-charge (%) on a 16x2 I2C character LCD.
 *
 * All three devices live on the SAME I2C bus (they have different addresses):
 *   - ESP32         : SDA = GPIO21, SCL = GPIO22 (default for most dev kits)
 *   - MAX17043      : address 0x36
 *   - 16x2 LCD (PCF8574 backpack) : address 0x27 (some boards use 0x3F)
 *
 * The MAX17043 ALRT pin (optional) is wired to GPIO4 so we can detect the
 * low-battery interrupt without polling.
 *
 * See docs/wiring.md for the full hookup guide.
 */

#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <SparkFun_MAX1704x_Fuel_Gauge_Arduino_Library.h>

// ---------------------------------------------------------------------------
// User configuration
// ---------------------------------------------------------------------------
constexpr uint8_t I2C_SDA_PIN = 21;
constexpr uint8_t I2C_SCL_PIN = 22;

constexpr uint8_t LCD_ADDRESS = 0x27; // try 0x3F if the screen stays blank
constexpr uint8_t LCD_COLUMNS = 16;
constexpr uint8_t LCD_ROWS    = 2;

constexpr uint8_t ALERT_PIN          = 4;  // MAX17043 ALRT (active LOW). Set to 255 to disable.
constexpr uint8_t LOW_BATTERY_PCT    = 15; // raise the alert below this %

constexpr uint32_t REFRESH_INTERVAL_MS = 1000;

// ---------------------------------------------------------------------------
// Globals
// ---------------------------------------------------------------------------
LiquidCrystal_I2C lcd(LCD_ADDRESS, LCD_COLUMNS, LCD_ROWS);
SFE_MAX1704X      fuelGauge(MAX1704X_MAX17043);

uint32_t lastRefresh = 0;

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println(F("\nESP32 + MAX17043 battery monitor"));

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

  // --- LCD ---
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("Battery monitor"));

  // --- Fuel gauge ---
  if (!fuelGauge.begin()) {
    Serial.println(F("MAX17043 not found - check wiring & that a cell is connected!"));
    lcd.setCursor(0, 1);
    lcd.print(F("MAX17043 missing"));
    while (true) {
      delay(1000);
    }
  }

  // Resets the gauge's internal model so SOC re-converges to the real cell.
  fuelGauge.quickStart();

  // Sets the low-battery alert threshold (1..32 %).
  fuelGauge.setThreshold(LOW_BATTERY_PCT);

  if (ALERT_PIN != 255) {
    pinMode(ALERT_PIN, INPUT_PULLUP); // ALRT is open-drain, active LOW
  }

  delay(500);
  lcd.clear();
}

void loop() {
  const uint32_t now = millis();
  if (now - lastRefresh < REFRESH_INTERVAL_MS) {
    return;
  }
  lastRefresh = now;

  const float voltage = fuelGauge.getVoltage();    // volts
  float soc           = fuelGauge.getSOC();        // percent
  if (soc > 100.0f) soc = 100.0f;
  if (soc < 0.0f)   soc = 0.0f;

  const bool alertActive =
      fuelGauge.getAlert() || (ALERT_PIN != 255 && digitalRead(ALERT_PIN) == LOW);

  // --- Serial ---
  Serial.printf("V = %.3f V | SOC = %.1f %% | %s\n",
                voltage, soc, alertActive ? "LOW!" : "ok");

  // --- LCD ---
  char line0[17];
  char line1[17];
  snprintf(line0, sizeof(line0), "Volt: %5.3f V", voltage);
  snprintf(line1, sizeof(line1), "Chg : %3d%% %s",
           static_cast<int>(soc + 0.5f), alertActive ? "LOW" : "   ");

  lcd.setCursor(0, 0);
  lcd.print(line0);
  lcd.setCursor(0, 1);
  lcd.print(line1);

  if (alertActive) {
    // Clear the latched alert so it can fire again next time it drops low.
    fuelGauge.clearAlert();
  }
}
