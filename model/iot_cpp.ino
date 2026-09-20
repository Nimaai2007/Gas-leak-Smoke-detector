#include <Arduino.h>
#include <DHT.h>
#include <math.h>
#include "ann_model.h"

// ============================================================
// ESP32 + MQ-2 + MQ-6 + DHT11 + LEDs + Buzzer
// TRAINED DNN MODEL
//
// DNN architecture:
// 5 -> 16 -> 12 -> 8 -> 3
//
// Input order:
// 1. MQ-2
// 2. MQ-6
// 3. Temperature
// 4. Humidity
// 5. MQ-2 rate of change
//
// Model classes:
// 0 = LEAK
// 1 = SAFE
// 2 = WARNING
// ============================================================

// ============================================================
// PIN DEFINITIONS
// ============================================================

const int PIN_MQ2 = 34;
const int PIN_MQ6 = 35;

const int PIN_DHT = 4;

const int PIN_LED_GREEN = 26;
const int PIN_LED_YELLOW = 27;
const int PIN_LED_RED = 14;

const int PIN_BUZZER = 25;

// ============================================================
// DHT11
// ============================================================

#define DHT_TYPE DHT11

DHT dht(PIN_DHT, DHT_TYPE);

// ============================================================
// MODEL CLASSES
// IMPORTANT: These MUST match the trained model
// ============================================================

enum ModelClass
{
  MODEL_LEAK = 0,
  MODEL_SAFE = 1,
  MODEL_WARNING = 2
};

// ============================================================
// VARIABLES
// ============================================================

unsigned long lastSample = 0;
unsigned long lastDht = 0;

double temperatureC = NAN;
double humidityPct = NAN;

int previousMq2 = -1;

// ============================================================
// ALERT CONTROL
// ============================================================
//
// Your buzzer is ACTIVE LOW:
//
// HIGH = OFF
// LOW  = ON
//
// SAFE:
//   Green LED ON
//   Buzzer OFF
//
// WARNING:
//   Yellow LED ON
//   Buzzer OFF
//
// LEAK:
//   Red LED ON
//   Buzzer ON
// ============================================================

void applyAlert(int cls)
{

  // Green LED
  digitalWrite(
      PIN_LED_GREEN,
      cls == MODEL_SAFE ? HIGH : LOW);

  // Yellow LED
  digitalWrite(
      PIN_LED_YELLOW,
      cls == MODEL_WARNING ? HIGH : LOW);

  // Red LED
  digitalWrite(
      PIN_LED_RED,
      cls == MODEL_LEAK ? HIGH : LOW);

  // ACTIVE-LOW BUZZER
  if (cls == MODEL_LEAK)
  {
    digitalWrite(PIN_BUZZER, LOW); // ON
  }
  else
  {
    digitalWrite(PIN_BUZZER, HIGH); // OFF
  }
}

// ============================================================
// PRINT ANN PREDICTION
// ============================================================

void printPrediction(
    double mq2,
    double mq6,
    double temperature,
    double humidity,
    double mq2Rate)
{

  int cls = ann_predict(
      mq2,
      mq6,
      temperature,
      humidity,
      mq2Rate);

  Serial.print("MQ2=");
  Serial.print(mq2, 2);

  Serial.print(" | MQ6=");
  Serial.print(mq6, 2);

  Serial.print(" | Temp=");
  Serial.print(temperature, 2);

  Serial.print(" C | Humidity=");
  Serial.print(humidity, 2);

  Serial.print(" % | MQ2_Rate=");
  Serial.print(mq2Rate, 2);

  Serial.print(" | ANN=");

  Serial.println(ann_class_name(cls));

  applyAlert(cls);
}

// ============================================================
// ANN SELF TEST
// ============================================================
//
// These are known test vectors from the supplied model.
// Expected:
//
// SAFE
// WARNING
// LEAK
// ============================================================

void runAnnSelfTest()
{

  Serial.println();
  Serial.println("========================================");
  Serial.println("       DNN EMBEDDED SELF-TEST");
  Serial.println("========================================");
  Serial.println();

  // ----------------------------------------------------------
  // TEST 1 - SAFE
  // ----------------------------------------------------------

  Serial.println("Test 1 - Expected SAFE");

  printPrediction(
      753.0714315613761,
      463.3270638512314,
      30.30317503893659,
      62.89472116237455,
      -11.703792823932266);

  delay(1000);

  // ----------------------------------------------------------
  // TEST 2 - WARNING
  // ----------------------------------------------------------

  Serial.println("Test 2 - Expected WARNING");

  printPrediction(
      1636.7056884822202,
      1497.762598051337,
      34.89480076213268,
      57.66348163323946,
      67.2302626214626);

  delay(1000);

  // ----------------------------------------------------------
  // TEST 3 - LEAK
  // ----------------------------------------------------------

  Serial.println("Test 3 - Expected LEAK");

  printPrediction(
      1924.1262130803104,
      2462.350287226679,
      25.45157108645879,
      38.377969058666665,
      228.0707032575525);

  delay(1000);

  // Return hardware to SAFE state
  applyAlert(MODEL_SAFE);

  Serial.println();
  Serial.println("========================================");
  Serial.println("       SELF-TEST COMPLETE");
  Serial.println("========================================");
  Serial.println();
}

// ============================================================
// SETUP
// ============================================================

void setup()
{

  // ----------------------------------------------------------
  // Serial
  // ----------------------------------------------------------

  Serial.begin(115200);

  // ----------------------------------------------------------
  // Configure outputs
  // ----------------------------------------------------------

  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_YELLOW, OUTPUT);
  pinMode(PIN_LED_RED, OUTPUT);

  pinMode(PIN_BUZZER, OUTPUT);

  // ----------------------------------------------------------
  // IMPORTANT
  // Buzzer is active LOW
  // HIGH = OFF
  // ----------------------------------------------------------

  digitalWrite(PIN_BUZZER, HIGH);

  // Turn all LEDs OFF
  digitalWrite(PIN_LED_GREEN, LOW);
  digitalWrite(PIN_LED_YELLOW, LOW);
  digitalWrite(PIN_LED_RED, LOW);

  // ----------------------------------------------------------
  // Sensor inputs
  // ----------------------------------------------------------

  pinMode(PIN_MQ2, INPUT);
  pinMode(PIN_MQ6, INPUT);

  // ----------------------------------------------------------
  // ESP32 ADC
  // ----------------------------------------------------------

  analogReadResolution(12);

  // ----------------------------------------------------------
  // Start DHT11
  // ----------------------------------------------------------

  dht.begin();

  // ----------------------------------------------------------
  // Initial state = SAFE
  // ----------------------------------------------------------

  applyAlert(MODEL_SAFE);

  // Give ESP32 time to initialize
  delay(2000);

  // ----------------------------------------------------------
  // Startup message
  // ----------------------------------------------------------

  Serial.println();
  Serial.println("==============================================");
  Serial.println("       ESP32 DNN GAS MONITOR");
  Serial.println("==============================================");

  Serial.println();
  Serial.println("Hardware:");
  Serial.println("MQ-2       -> D34");
  Serial.println("MQ-6       -> D35");
  Serial.println("DHT11      -> D4");
  Serial.println("Green LED  -> D26");
  Serial.println("Yellow LED -> D27");
  Serial.println("Red LED    -> D14");
  Serial.println("Buzzer     -> D25");

  Serial.println();
  Serial.println("DNN:");
  Serial.println("5 -> 16 -> 12 -> 8 -> 3");

  Serial.println();
  Serial.println("Classes:");
  Serial.println("0 = LEAK");
  Serial.println("1 = SAFE");
  Serial.println("2 = WARNING");

  Serial.println();

  // ----------------------------------------------------------
  // Run ANN self-test
  // ----------------------------------------------------------

  runAnnSelfTest();
}

// ============================================================
// MAIN LOOP
// ============================================================

void loop()
{

  unsigned long now = millis();

  // ----------------------------------------------------------
  // Sample every 1 second
  // ----------------------------------------------------------

  if (now - lastSample < 1000)
  {
    return;
  }

  lastSample = now;

  // ----------------------------------------------------------
  // Read gas sensors
  // ----------------------------------------------------------

  int mq2 = analogRead(PIN_MQ2);
  int mq6 = analogRead(PIN_MQ6);

  // ----------------------------------------------------------
  // DHT11 update every 2 seconds
  // ----------------------------------------------------------

  if (now - lastDht >= 2000)
  {

    lastDht = now;

    float t = dht.readTemperature();
    float h = dht.readHumidity();

    if (!isnan(t))
    {
      temperatureC = t;
    }

    if (!isnan(h))
    {
      humidityPct = h;
    }
  }

  // ----------------------------------------------------------
  // Wait until DHT11 provides valid data
  // ----------------------------------------------------------

  if (isnan(temperatureC) || isnan(humidityPct))
  {

    Serial.println(
        "Waiting for valid DHT11 reading...");

    applyAlert(MODEL_SAFE);

    return;
  }

  // ----------------------------------------------------------
  // Calculate MQ-2 rate of change
  //
  // Same definition used by the trained model:
  //
  // mq2_rate = current MQ2 - previous MQ2
  // ----------------------------------------------------------

  double mq2Rate;

  if (previousMq2 < 0)
  {
    mq2Rate = 0.0;
  }
  else
  {
    mq2Rate = (double)(mq2 - previousMq2);
  }

  previousMq2 = mq2;

  // ----------------------------------------------------------
  // RUN THE TRAINED ANN
  // ----------------------------------------------------------

  int cls = ann_predict(
      (double)mq2,
      (double)mq6,
      temperatureC,
      humidityPct,
      mq2Rate);

  // ----------------------------------------------------------
  // CONTROL LEDs + BUZZER
  // ----------------------------------------------------------

  applyAlert(cls);

  // ----------------------------------------------------------
  // SERIAL OUTPUT
  // ----------------------------------------------------------

  Serial.print("MQ2=");
  Serial.print(mq2);

  Serial.print(" | MQ6=");
  Serial.print(mq6);

  Serial.print(" | Temp=");
  Serial.print(temperatureC, 2);

  Serial.print(" C | Humidity=");
  Serial.print(humidityPct, 2);

  Serial.print(" % | MQ2_Rate=");
  Serial.print(mq2Rate, 2);

  Serial.print(" | ANN=");

  Serial.println(ann_class_name(cls));
}