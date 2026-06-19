// MAX17043 LiPo fuel gauge + I2C 16x2 LCD on ESP32
//
// Reads cell voltage and state-of-charge from a MAX17043 and shows them on a
// HD44780 16x2 LCD with a PCF8574 I2C backpack. MAX17043 and LCD share the
// same I2C bus (different addresses), so only two signal wires from the ESP32.
//
// Default ESP32 I2C pins: SDA = GPIO21, SCL = GPIO22.
//
// Required libraries (install via Arduino IDE Library Manager):
//   - "LiquidCrystal I2C" by Frank de Brabander (or compatible fork)
//
// MAX17043 datasheet registers used here:
//   VCELL   0x02  12-bit ADC, left-justified, 1.25 mV / LSB
//   SOC     0x04  high byte = integer percent, low byte = 1/256 %
//   MODE    0x06  write 0x4000 for "quick start"
//   VERSION 0x08
//   CONFIG  0x0C
//   COMMAND 0xFE  write 0x5400 to POR (soft reset)

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

static constexpr uint8_t MAX17043_ADDR = 0x36;
static constexpr uint8_t REG_VCELL     = 0x02;
static constexpr uint8_t REG_SOC       = 0x04;
static constexpr uint8_t REG_MODE      = 0x06;
static constexpr uint8_t REG_VERSION   = 0x08;
static constexpr uint8_t REG_CONFIG    = 0x0C;
static constexpr uint8_t REG_COMMAND   = 0xFE;

// Most generic I2C LCD backpacks live at 0x27. Some clones use 0x3F.
// Run an I2C scanner once if unsure.
LiquidCrystal_I2C lcd(0x27, 16, 2);

static uint16_t readReg16(uint8_t reg) {
  Wire.beginTransmission(MAX17043_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return 0xFFFF;
  if (Wire.requestFrom((int)MAX17043_ADDR, 2) != 2) return 0xFFFF;
  uint16_t hi = Wire.read();
  uint16_t lo = Wire.read();
  return (hi << 8) | lo;
}

static void writeReg16(uint8_t reg, uint16_t value) {
  Wire.beginTransmission(MAX17043_ADDR);
  Wire.write(reg);
  Wire.write(value >> 8);
  Wire.write(value & 0xFF);
  Wire.endTransmission();
}

static float readVoltage() {
  uint16_t raw = readReg16(REG_VCELL) >> 4;
  return raw * 0.00125f;
}

static float readSOC() {
  uint16_t raw = readReg16(REG_SOC);
  return raw / 256.0f;
}

static void quickStart() {
  writeReg16(REG_MODE, 0x4000);
}

void setup() {
  Serial.begin(115200);
  delay(100);

  Wire.begin();           // ESP32: SDA=21, SCL=22 by default
  Wire.setClock(100000);  // 100 kHz is safe for everything on the bus

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("MAX17043 + ESP32");
  lcd.setCursor(0, 1);
  lcd.print("Battery monitor");

  uint16_t ver = readReg16(REG_VERSION);
  Serial.printf("MAX17043 VERSION = 0x%04X\n", ver);

  quickStart();
  delay(500);
}

void loop() {
  float v = readVoltage();
  float soc = readSOC();
  if (soc > 100.0f) soc = 100.0f;
  if (soc < 0.0f)   soc = 0.0f;

  Serial.printf("V=%.3f V  SOC=%.1f %%\n", v, soc);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Batt: ");
  lcd.print(v, 3);
  lcd.print(" V");
  lcd.setCursor(0, 1);
  lcd.print("SOC : ");
  lcd.print(soc, 1);
  lcd.print(" %");

  delay(2000);
}
