// MOON - Fall detection simulation
// ESP32-C3 + MPU6050 + LED
// MPU6050 read directly with Wire (no external library needed)
// E.E.S.T. N°7 TRQ "IMPA" - 7°1 Avionica Comision C - 2026

#include <Wire.h>

#define PIN_SDA 8
#define PIN_SCL 9
#define PIN_LED 4

#define MPU_ADDR    0x68
#define ACCEL_LSB_G 4096.0  // +-8g range

// Fall detection thresholds (in g)
#define FREE_FALL_G   0.4   // almost no acceleration = falling
#define IMPACT_G      1.5   // hit after the fall (low so it works with the Wokwi slider)
#define IMPACT_WINDOW 3000  // ms to wait for the impact (long so it can be tested with the Wokwi sliders)
#define ALARM_TIME    5000  // ms the LED keeps blinking after a fall

bool freeFall = false;
unsigned long freeFallTime = 0;
unsigned long alarmTime = 0;
bool alarmActive = false;
unsigned long lastPrint = 0;

void mpuWrite(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(value);
  Wire.endTransmission();
}

bool mpuBegin() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x75);                 // WHO_AM_I
  if (Wire.endTransmission(false) != 0) return false;
  Wire.requestFrom(MPU_ADDR, 1);
  if (!Wire.available() || Wire.read() != 0x68) return false;
  mpuWrite(0x6B, 0x00);             // wake up
  mpuWrite(0x1C, 0x10);             // accel range +-8g
  return true;
}

float mpuReadTotalG() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);                 // ACCEL_XOUT_H
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 6);
  int16_t rx = (Wire.read() << 8) | Wire.read();
  int16_t ry = (Wire.read() << 8) | Wire.read();
  int16_t rz = (Wire.read() << 8) | Wire.read();
  float ax = rx / ACCEL_LSB_G;
  float ay = ry / ACCEL_LSB_G;
  float az = rz / ACCEL_LSB_G;
  return sqrt(ax * ax + ay * ay + az * az);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);

  Wire.begin(PIN_SDA, PIN_SCL);
  if (!mpuBegin()) {
    Serial.println("ERROR: MPU6050 not found");
    while (true) {
      digitalWrite(PIN_LED, !digitalRead(PIN_LED));
      delay(200);
    }
  }
  Serial.println("MOON - deteccion de caida iniciada");
}

void loop() {
  float total = mpuReadTotalG();

  // Step 1: free fall (almost 0 g)
  if (!freeFall && total < FREE_FALL_G) {
    freeFall = true;
    freeFallTime = millis();
    Serial.println("Caida libre detectada... esperando golpe");
  }

  // Step 2: impact after the free fall
  if (freeFall) {
    if (total > IMPACT_G) {
      freeFall = false;
      alarmActive = true;
      alarmTime = millis();
      Serial.println(">>> ALERTA: CAIDA DETECTADA");
    } else if (millis() - freeFallTime > IMPACT_WINDOW) {
      freeFall = false;
      Serial.println("No hubo golpe, no es caida");
    }
  }

  // LED blinks for a few seconds after a fall
  if (alarmActive && millis() - alarmTime > ALARM_TIME) {
    alarmActive = false;
  }
  digitalWrite(PIN_LED, alarmActive ? (millis() / 250) % 2 : LOW);

  if (millis() - lastPrint > 1000) {
    lastPrint = millis();
    Serial.print("Acel total: ");
    Serial.print(total, 2);
    Serial.println(" g");
  }

  delay(20);
}
