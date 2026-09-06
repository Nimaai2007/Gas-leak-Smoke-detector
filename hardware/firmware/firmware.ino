#include <Arduino.h>
#include <DHT.h>
#include <math.h>

// ESP32 pin map
const int PIN_MQ2 = 34;
const int PIN_MQ6 = 35;
const int PIN_DHT = 4;
const int PIN_LED_GREEN = 26;
const int PIN_LED_YELLOW = 27;
const int PIN_LED_RED = 14;
const int PIN_BUZZER = 25;

#define DHT_TYPE DHT11
DHT dht(PIN_DHT, DHT_TYPE);

unsigned long lastSample = 0;
unsigned long lastDht = 0;
float temperatureC = NAN;
float humidity = NAN;
int previousMq2 = -1;

enum SafetyClass { SAFE = 0, WARNING = 1, LEAK = 2 };

float clamp01(float x) {
  return x < 0 ? 0 : (x > 1 ? 1 : x);
}

// Academic prototype classifier placeholder.
// Replace this rule-based edge policy with an exported trained model or
// a TFLite Micro implementation when deploying the trained ANN on-device.
int classifyPrototype(int mq2, int mq6, float temp, float hum, float mq2Rate) {
  float gas = 0.65f * mq2 + 0.35f * mq6;
  if (gas > 2800 || mq2Rate > 220) return LEAK;
  if (gas > 1400 || mq2Rate > 90) return WARNING;
  return SAFE;
}

void applyAlert(int cls) {
  digitalWrite(PIN_LED_GREEN, cls == SAFE);
  digitalWrite(PIN_LED_YELLOW, cls == WARNING);
  digitalWrite(PIN_LED_RED, cls == LEAK);
  digitalWrite(PIN_BUZZER, cls == LEAK);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_YELLOW, OUTPUT);
  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_MQ2, INPUT);
  pinMode(PIN_MQ6, INPUT);
  analogReadResolution(12);
  dht.begin();
  applyAlert(SAFE);
}

void loop() {
  const unsigned long now = millis();
  if (now - lastSample < 1000) return;
  lastSample = now;

  const int mq2 = analogRead(PIN_MQ2);
  const int mq6 = analogRead(PIN_MQ6);

  if (now - lastDht >= 2000) {
    lastDht = now;
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (!isnan(t)) temperatureC = t;
    if (!isnan(h)) humidity = h;
  }

  float mq2Rate = previousMq2 < 0 ? 0 : (float)(mq2 - previousMq2);
  previousMq2 = mq2;

  int cls = classifyPrototype(mq2, mq6, temperatureC, humidity, mq2Rate);
  applyAlert(cls);

  Serial.print("mq2="); Serial.print(mq2);
  Serial.print(" mq6="); Serial.print(mq6);
  Serial.print(" tempC="); Serial.print(temperatureC, 2);
  Serial.print(" humidity="); Serial.print(humidity, 2);
  Serial.print(" mq2_rate="); Serial.print(mq2Rate, 2);
  Serial.print(" class=");
  Serial.println(cls == SAFE ? "SAFE" : (cls == WARNING ? "WARNING" : "LEAK"));
}
