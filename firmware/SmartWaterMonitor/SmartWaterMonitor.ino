/*
  Smart Water Tank Level Monitoring System
  Arduino Uno + HC-SR04 + SSD1306 OLED + two green LEDs + one red LED

  D2: green HIGH (steady); D3: green MEDIUM (slow blink);
  D4: red LOW (fast blink).
  500 mL is nominal container capacity; mL is an approximate height-based estimate.
*/

#include <Wire.h>
#include <EEPROM.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

constexpr uint8_t OLED_WIDTH = 128;
constexpr uint8_t OLED_HEIGHT = 64;
constexpr uint8_t OLED_ADDR = 0x3C;
Adafruit_SSD1306 oled(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);

constexpr uint8_t TRIG_PIN = 9;
constexpr uint8_t ECHO_PIN = 10;
constexpr uint8_t GREEN_HIGH_PIN = 2;
constexpr uint8_t GREEN_MID_PIN = 3;
constexpr uint8_t RED_LOW_PIN = 4;

constexpr uint16_t CAPACITY_ML = 500;

// Test values only. Calibrate with the Serial Monitor before measuring your mug.
float emptyDistanceCm = 18.0f;
float fullDistanceCm = 4.0f;

struct Calibration {
  uint16_t magic;
  float emptyCm;
  float fullCm;
};
constexpr uint16_t CALIBRATION_MAGIC = 0x51A7;

float distanceCm = 0.0f;
float smoothedDistanceCm = 0.0f;
uint8_t waterPercent = 0;
uint16_t estimatedMl = 0;
bool sensorOK = false;
bool firstMeasurement = true;
bool calibrationSaved = false;
bool emptyCaptured = false;
uint8_t invalidReadings = 0;

// 0=LOW, 1=MEDIUM, 2=HIGH
uint8_t level = 0;
unsigned long lastSensorMs = 0;
unsigned long lastFrameMs = 0;
unsigned long frameCount = 0;

void loadCalibration() {
  Calibration saved;
  EEPROM.get(0, saved);
  if (saved.magic == CALIBRATION_MAGIC &&
      saved.emptyCm > saved.fullCm + 2.0f &&
      saved.emptyCm <= 100.0f &&
      saved.fullCm >= 2.5f) {
    emptyDistanceCm = saved.emptyCm;
    fullDistanceCm = saved.fullCm;
    calibrationSaved = true;
  }
}

void processSerialCommands() {
  if (!Serial.available()) return;
  char command = Serial.read();

  if (command == 'E' || command == 'e') {
    if (!sensorOK || distanceCm < 5.0f || distanceCm > 100.0f) {
      Serial.println(F("EMPTY ERROR: check the sensor and mug position"));
      return;
    }
    emptyDistanceCm = distanceCm;
    emptyCaptured = true;
    calibrationSaved = false;
    Serial.print(F("EMPTY captured: "));
    Serial.print(emptyDistanceCm, 1);
    Serial.println(F(" cm. Fill mug and send F."));
  }

  if (command == 'F' || command == 'f') {
    if (!emptyCaptured) {
      Serial.println(F("FIRST capture the EMPTY mug using E"));
      return;
    }
    if (!sensorOK || distanceCm < 2.5f ||
        distanceCm >= emptyDistanceCm - 2.0f) {
      Serial.println(F("FULL ERROR: water must be >2 cm closer to sensor"));
      return;
    }
    fullDistanceCm = distanceCm;
    Calibration saved = {CALIBRATION_MAGIC, emptyDistanceCm, fullDistanceCm};
    EEPROM.put(0, saved);
    calibrationSaved = true;
    emptyCaptured = false;
    firstMeasurement = true;
    Serial.println(F("CALIBRATION SAVED to EEPROM"));
  }
}

float measureDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long durationUs = pulseIn(ECHO_PIN, HIGH, 25000UL);
  if (durationUs == 0) return -1.0f;

  float cm = durationUs * 0.0343f / 2.0f;
  if (cm < 2.5f || cm > 100.0f) return -1.0f;
  return cm;
}

void updateLevel() {
  // Hysteresis prevents rapid switching near 30% and 60%.
  if (level == 2) {
    if (waterPercent < 57) level = 1;
  } else if (level == 1) {
    if (waterPercent >= 63) level = 2;
    else if (waterPercent < 27) level = 0;
  } else {
    if (waterPercent >= 63) level = 2;
    else if (waterPercent >= 33) level = 1;
  }
}

void updateLeds() {
  if (!sensorOK) {
    bool blink = (millis() / 500UL) % 2 == 0;
    digitalWrite(GREEN_HIGH_PIN, blink);
    digitalWrite(GREEN_MID_PIN, blink);
    digitalWrite(RED_LOW_PIN, blink);
    return;
  }
  digitalWrite(GREEN_HIGH_PIN, level == 2 ? HIGH : LOW);
  digitalWrite(GREEN_MID_PIN,
               level == 1 && (millis() / 500UL) % 2 == 0 ? HIGH : LOW);
  digitalWrite(RED_LOW_PIN,
               level == 0 && (millis() / 180UL) % 2 == 0 ? HIGH : LOW);
}

void drawTank() {
  const int16_t x = 4, y = 17, w = 35, h = 45;
  oled.drawRoundRect(x, y, w, h, 3, SSD1306_WHITE);
  int16_t fillHeight = map(waterPercent, 0, 100, 0, h - 4);
  if (fillHeight <= 0) return;
  int16_t top = y + h - 2 - fillHeight;
  oled.fillRect(x + 2, top, w - 4, fillHeight, SSD1306_WHITE);

  // Moving wave at the water surface
  for (int16_t i = 0; i < w - 4; i++) {
    int16_t wave = ((i + frameCount / 2) % 8 < 4) ? 0 : 1;
    int16_t py = top + wave;
    if (py < y + h - 2)
      oled.drawPixel(x + 2 + i, py, SSD1306_BLACK);
  }

  // Bubbles appear only when the liquid is deep enough
  if (fillHeight > 10) {
    int16_t travel = fillHeight - 4;
    int16_t bubbleY1 = y + h - 5 - (frameCount % travel);
    int16_t bubbleY2 = y + h - 5 - ((frameCount / 2) % travel);
    if (bubbleY1 > top + 2)
      oled.drawCircle(x + 11, bubbleY1, 1, SSD1306_BLACK);
    if (bubbleY2 > top + 2)
      oled.drawCircle(x + 25, bubbleY2, 1, SSD1306_BLACK);
  }
}

void drawDisplay() {
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);
  oled.setCursor(2, 2);
  oled.print(F("STORM WATER 500ML"));
  oled.drawLine(0, 13, 127, 13, SSD1306_WHITE);

  if (!sensorOK) {
    oled.setTextSize(2);
    oled.setCursor(24, 23);
    oled.print(F("SENSOR"));
    oled.setCursor(29, 42);
    oled.print(F("ERROR"));
    oled.display();
    return;
  }

  drawTank();
  oled.setTextSize(2);
  oled.setCursor(46, 18);
  oled.print(waterPercent);
  oled.print('%');

  oled.setTextSize(1);
  oled.setCursor(46, 38);
  oled.print(estimatedMl);
  oled.print(F("/500mL"));

  oled.setCursor(46, 49);
  oled.print(F("D:"));
  oled.print(distanceCm, 1);
  oled.print(F("cm"));

  oled.setCursor(46, 56);
  if (level == 2) oled.print(F("HIGH"));
  else if (level == 1) oled.print(F("MEDIUM"));
  else if ((millis() / 350UL) % 2 == 0) oled.print(F("LOW WATER"));
  oled.display();
}

void setup() {
  Serial.begin(9600);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(GREEN_HIGH_PIN, OUTPUT);
  pinMode(GREEN_MID_PIN, OUTPUT);
  pinMode(RED_LOW_PIN, OUTPUT);
  digitalWrite(TRIG_PIN, LOW);
  digitalWrite(GREEN_HIGH_PIN, LOW);
  digitalWrite(GREEN_MID_PIN, LOW);
  digitalWrite(RED_LOW_PIN, LOW);

  loadCalibration();
  if (!oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println(F("OLED INITIALIZATION FAILED"));
    while (true) { delay(1000); }
  }

  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);
  oled.setCursor(17, 14);
  oled.print(F("SMART WATER"));
  oled.setCursor(25, 31);
  oled.print(F("MONITOR"));
  oled.setCursor(39, 49);
  oled.print(F("READY"));
  oled.display();
  delay(850);

  Serial.println(F("Smart Water Monitor ready"));
  Serial.println(F("Calibrate: EMPTY cup + E, then FULL cup + F"));
  if (calibrationSaved) Serial.println(F("Using saved calibration"));
  else Serial.println(F("Using test values; calibration required"));
}

void loop() {
  unsigned long now = millis();

  if (now - lastSensorMs >= 300UL) {
    lastSensorMs = now;
    float reading = measureDistanceCm();
    if (reading > 0.0f) {
      invalidReadings = 0;
      sensorOK = true;
      if (firstMeasurement) {
        smoothedDistanceCm = reading;
        firstMeasurement = false;
      } else {
        smoothedDistanceCm = 0.7f * smoothedDistanceCm + 0.3f * reading;
      }
      distanceCm = smoothedDistanceCm;

      float range = emptyDistanceCm - fullDistanceCm;
      float rawPercent = (emptyDistanceCm - distanceCm) * 100.0f / range;
      if (rawPercent < 0.0f) rawPercent = 0.0f;
      if (rawPercent > 100.0f) rawPercent = 100.0f;
      waterPercent = (uint8_t)(rawPercent + 0.5f);
      estimatedMl = (uint16_t)(CAPACITY_ML * rawPercent / 100.0f + 0.5f);
      updateLevel();

      Serial.print(F("Distance: "));
      Serial.print(distanceCm, 1);
      Serial.print(F(" cm | Water: "));
      Serial.print(waterPercent);
      Serial.print(F("% | Approx: "));
      Serial.print(estimatedMl);
      Serial.println(F(" mL"));
    } else {
      // Tolerate two missed echoes before reporting an error
      if (invalidReadings < 3) invalidReadings++;
      if (invalidReadings >= 3) {
        sensorOK = false;
        firstMeasurement = true;
      }
    }
  }

  processSerialCommands();
  updateLeds();

  if (now - lastFrameMs >= 120UL) {
    lastFrameMs = now;
    frameCount++;
    drawDisplay();
  }
}
