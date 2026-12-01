// MOON - Heart rate simulation
// ESP32-C3 + potentiometer (simulates the MAX30102) + 2 LEDs
// Wokwi has no MAX30102, so the potentiometer sets the heart rate.
// Green LED blinks with each heartbeat, red LED turns on if the values are out of range.
// No external library needed.
// E.E.S.T. N°7 TRQ "IMPA" - 7°1 Avionica Comision C - 2026

#define PIN_PULSE     1   // potentiometer = simulated MAX30102
#define PIN_LED_BEAT  5   // green: heartbeat
#define PIN_LED_ALARM 4   // red: alarm

// Vital sign limits
#define BPM_LOW   50
#define BPM_HIGH  120
#define SPO2_LOW  92

int bpm = 0;
int spo2 = 0;
unsigned long lastBeat = 0;
unsigned long lastPrint = 0;
bool lastAlarm = false;

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED_BEAT, OUTPUT);
  pinMode(PIN_LED_ALARM, OUTPUT);
  analogReadResolution(12);
  Serial.println("MOON - simulacion de pulso iniciada");
}

void loop() {
  // Simulated MAX30102: pot 0..4095 -> 40..160 BPM
  int raw = analogRead(PIN_PULSE);
  bpm = map(raw, 0, 4095, 40, 160);

  // Simple simulated SpO2: drops when the heart rate is out of range
  if (bpm < BPM_LOW || bpm > BPM_HIGH) spo2 = 90;
  else spo2 = 97;

  // Green LED: short flash on every beat
  unsigned long beatInterval = 60000UL / bpm;
  if (millis() - lastBeat >= beatInterval) {
    lastBeat = millis();
  }
  digitalWrite(PIN_LED_BEAT, millis() - lastBeat < 100 ? HIGH : LOW);

  // Red LED: alarm when values are out of range
  bool outOfRange = (bpm < BPM_LOW || bpm > BPM_HIGH || spo2 < SPO2_LOW);
  digitalWrite(PIN_LED_ALARM, outOfRange ? HIGH : LOW);
  if (outOfRange && !lastAlarm) {
    Serial.println(">>> ALERTA: SIGNOS FUERA DE RANGO");
  }
  if (!outOfRange && lastAlarm) {
    Serial.println("Signos normales otra vez");
  }
  lastAlarm = outOfRange;

  // Same data the real device sends to the web page
  if (millis() - lastPrint > 1000) {
    lastPrint = millis();
    Serial.print("{\"bpm\":");
    Serial.print(bpm);
    Serial.print(",\"spo2\":");
    Serial.print(spo2);
    Serial.print(",\"alerta\":");
    Serial.print(outOfRange ? "true" : "false");
    Serial.println("}");
  }

  delay(10);
}
