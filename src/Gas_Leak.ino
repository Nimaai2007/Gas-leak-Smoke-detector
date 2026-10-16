/*
  ESP32 gas/smoke monitoring starter firmware.

  Install the "DHT sensor library" by Adafruit and its Adafruit Unified Sensor
  dependency. Detection uses configured sensor thresholds and persistence rules.

  WARNING: This is an educational prototype, not a certified life-safety device.
  This is an educational prototype, not a certified life-safety device. Set
  thresholds for your actual modules and verify them under controlled conditions.
*/

#include <DHT.h>
#include <WiFi.h>
#include <WebServer.h>
#include <math.h>

constexpr uint8_t PIN_MQ2 = 34;
constexpr uint8_t PIN_MQ5 = 35;
constexpr uint8_t PIN_DHT = 18;
constexpr uint8_t PIN_LED_GREEN = 26;
constexpr uint8_t PIN_LED_YELLOW = 27;
constexpr uint8_t PIN_LED_RED = 14;
constexpr uint8_t PIN_BUZZER = 25;
// Active-low module polarity based on buzzer sounding during state=0 warm-up.
constexpr uint8_t BUZZER_ON = LOW;
constexpr uint8_t BUZZER_OFF = HIGH;

// ESP32 access point for direct phone/laptop access. Optional router credentials
// can be added below; the device AP remains available either way.
constexpr char AP_SSID[] = "ANN-IOT-01";
constexpr char AP_PASSWORD[] = "GasMonitor26";  // Change this before deployment.
constexpr char WIFI_SSID[] = "";                 // Set to join a router network.
constexpr char WIFI_PASSWORD[] = "";
constexpr char DEVICE_NAME[] = "ANN-IOT-01";
WebServer server(80);

#define DHT_TYPE DHT11
DHT dht(PIN_DHT, DHT_TYPE);

// Sampling/configuration. Calibrate these values against the actual sensors.
constexpr uint32_t SAMPLE_INTERVAL_MS = 1000;
constexpr uint32_t WARMUP_MS = 300000;  // 5 min startup stabilization; verify for your modules.
constexpr uint8_t BASELINE_SAMPLE_COUNT = 30;
constexpr uint32_t CONFIRM_MS = 3000;
constexpr uint32_t WARNING_CONFIRM_MS = 2000;
constexpr uint32_t SENSOR_STALE_MS = 5000;
// Relative changes from each sensor's clean-air startup baseline.
// Dataset cutoffs: MQ-2 (758-710)/758 = 6.33%; MQ-5 (421-383)/421 = 9.03%.
// The source dataset used different hardware, so treat these as starting points.
constexpr float MQ2_WARNING_CHANGE = 0.0633f;
constexpr float MQ5_WARNING_CHANGE = 0.0903f;
constexpr float MQ2_ALARM_FRACTION = 0.50f;
constexpr float MQ5_ALARM_FRACTION = 0.70f;
constexpr float TEMP_MIN_C = -10.0f;
constexpr float TEMP_MAX_C = 60.0f;
constexpr float HUM_MIN = 0.0f;
constexpr float HUM_MAX = 100.0f;

// Smoothed rates are telemetry only; detection is threshold-based.
constexpr float RATE_EMA_ALPHA = 0.25f;

float baselineMq2 = 0.0f;
float baselineMq5 = 0.0f;
float previousMq2 = 0.0f;
float previousMq5 = 0.0f;
float smoothMq2Rate = 0.0f;
float smoothMq5Rate = 0.0f;
uint32_t lastGoodDhtMs = 0;
uint32_t lastSampleMs = 0;
uint32_t previousSampleMs = 0;
uint32_t alarmCandidateSince = 0;
uint32_t warningCandidateSince = 0;
uint32_t bootMs = 0;
bool havePrevious = false;
bool dhtEverRead = false;
bool alarmLatched = false;
bool baselineReady = false;
uint8_t baselineSamplesCollected = 0;
float baselineMq2Sum = 0.0f;
float baselineMq5Sum = 0.0f;
bool telemetryReady = false;
int mq2Adc = 0;
int mq5Adc = 0;
float currentTemperature = NAN;
float currentHumidity = NAN;
float currentMq2Rate = 0.0f;
const char *currentPrediction = "WARMUP";

enum DeviceState : uint8_t { STATE_WARMUP, STATE_NORMAL, STATE_WARNING, STATE_ALARM, STATE_SENSOR_FAULT };
DeviceState state = STATE_WARMUP;

float clamp01(float value) {
  return value < 0.0f ? 0.0f : (value > 1.0f ? 1.0f : value);
}

void setOutputs(bool green, bool yellow, bool red, bool buzzer) {
  digitalWrite(PIN_LED_GREEN, green ? HIGH : LOW);
  digitalWrite(PIN_LED_YELLOW, yellow ? HIGH : LOW);
  digitalWrite(PIN_LED_RED, red ? HIGH : LOW);
  digitalWrite(PIN_BUZZER, buzzer ? BUZZER_ON : BUZZER_OFF);
}

void showState(DeviceState next) {
  state = next;
  switch (state) {
    case STATE_WARMUP:      setOutputs(false, false, false, false); break;
    case STATE_NORMAL:      setOutputs(true, false, false, false); break;
    case STATE_WARNING:     setOutputs(false, true, false, false); break;
    case STATE_ALARM:       setOutputs(false, false, true, true); break;
    case STATE_SENSOR_FAULT:setOutputs(false, true, false, false); break;
  }
}

void enterAlarm() {
  alarmLatched = true;
  showState(STATE_ALARM);
  Serial.println("ALARM: confirmed high gas/smoke sensor reading. Investigate safely.");
}

void handleRoot() {
  const char html[] = "<!doctype html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'>"
                      "<title>ANN-IOT-01</title></head><body><h1>ANN-IOT-01</h1>"
                      "<p>Device is online. Open your dashboard and connect to http://192.168.4.1</p>"
                      "<p>Telemetry: <a href='/api/telemetry'>/api/telemetry</a></p></body></html>";
  server.send(200, "text/html", html);
}

void handleTelemetry() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Cache-Control", "no-store");
  if (!telemetryReady) {
    server.send(503, "application/json", "{\"status\":\"warming_up\"}");
    return;
  }
  char payload[640];
  const int classId = state == STATE_ALARM ? 2 : (state == STATE_WARNING ? 1 : 0);
  snprintf(payload, sizeof(payload),
           "{\"device\":\"%s\",\"timestamp\":%lu,\"status\":\"%s\","
           "\"sensors\":{\"mq2\":%d,\"mq5\":%d,\"mq6\":%d,\"temperature\":%.1f,\"humidity\":%.1f,\"mq2Rate\":%.4f,\"mq5Rate\":%.4f},"
           "\"prediction\":{\"label\":\"%s\",\"class\":%d}}",
           DEVICE_NAME, static_cast<unsigned long>(millis()), currentPrediction,
           mq2Adc, mq5Adc, mq5Adc,
           isnan(currentTemperature) ? -1.0f : currentTemperature,
           isnan(currentHumidity) ? -1.0f : currentHumidity,
           currentMq2Rate, smoothMq5Rate, currentPrediction, classId);
  server.send(200, "application/json", payload);
}

void startNetwork() {
  WiFi.mode(WIFI_AP_STA);
  if (WiFi.softAP(AP_SSID, AP_PASSWORD)) {
    Serial.print("Device Wi-Fi: connect to ");
    Serial.print(AP_SSID);
    Serial.print("; dashboard endpoint http://");
    Serial.println(WiFi.softAPIP());
  } else {
    Serial.println("Could not start device Wi-Fi access point.");
  }
  if (WIFI_SSID[0] != '\0') {
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.print("Joining configured router Wi-Fi");
    const uint32_t start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
      delay(250);
      Serial.print('.');
    }
    Serial.println();
    if (WiFi.status() == WL_CONNECTED) {
      Serial.print("Router dashboard endpoint http://");
      Serial.println(WiFi.localIP());
    } else {
      Serial.println("Router connection unavailable; device access point remains active.");
    }
  }
  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/telemetry", HTTP_GET, handleTelemetry);
  server.onNotFound([]() {
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.send(404, "application/json", "{\"error\":\"not_found\"}");
  });
  server.begin();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_YELLOW, OUTPUT);
  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, BUZZER_OFF);
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_MQ2, ADC_11db);
  analogSetPinAttenuation(PIN_MQ5, ADC_11db);
  dht.begin();
  bootMs = millis();
  showState(STATE_WARMUP);
  Serial.println("Gas/smoke monitor starting. MQ warm-up/calibration required.");
  startNetwork();
}

void loop() {
  server.handleClient();
  const uint32_t now = millis();
  if (now - lastSampleMs < SAMPLE_INTERVAL_MS) return;
  const float dt = havePrevious ? (now - previousSampleMs) / 1000.0f : 1.0f;
  lastSampleMs = now;
  previousSampleMs = now;

  // Average several ADC conversions to reduce noise.
  uint32_t sum2 = 0, sum5 = 0;
  for (int i = 0; i < 8; ++i) {
    sum2 += analogRead(PIN_MQ2);
    sum5 += analogRead(PIN_MQ5);
    delay(2);
  }
  const float mq2Raw = (sum2 / 8.0f) / 4095.0f;
  const float mq5Raw = (sum5 / 8.0f) / 4095.0f;
  mq2Adc = static_cast<int>(sum2 / 8);
  mq5Adc = static_cast<int>(sum5 / 8);

  const float tempC = dht.readTemperature();
  const float humidity = dht.readHumidity();
  const bool dhtValid = !isnan(tempC) && !isnan(humidity) &&
                        tempC >= TEMP_MIN_C && tempC <= TEMP_MAX_C &&
                        humidity >= HUM_MIN && humidity <= HUM_MAX;
  if (dhtValid) {
    lastGoodDhtMs = now;
    dhtEverRead = true;
  }

  // Stabilize first, then average 30 seconds of clean-air readings. Keep this
  // baseline fixed after calibration; never adapt it during a suspected event.
  const bool warmedUp = now - bootMs >= WARMUP_MS;
  if (warmedUp && !baselineReady) {
    baselineMq2Sum += mq2Raw;
    baselineMq5Sum += mq5Raw;
    ++baselineSamplesCollected;
    if (baselineSamplesCollected >= BASELINE_SAMPLE_COUNT) {
      baselineMq2 = baselineMq2Sum / BASELINE_SAMPLE_COUNT;
      baselineMq5 = baselineMq5Sum / BASELINE_SAMPLE_COUNT;
      baselineReady = true;
      Serial.printf("Clean-air baseline ready: MQ2=%.3f MQ5=%.3f\n", baselineMq2, baselineMq5);
    }
  }
  const float mq2Norm = clamp01((mq2Raw - baselineMq2) / (1.0f - baselineMq2 + 0.001f));
  const float mq5Norm = clamp01((mq5Raw - baselineMq5) / (1.0f - baselineMq5 + 0.001f));

  if (havePrevious && dt > 0.0f) {
    const float r2 = (mq2Norm - previousMq2) / dt;
    const float r5 = (mq5Norm - previousMq5) / dt;
    smoothMq2Rate += RATE_EMA_ALPHA * (r2 - smoothMq2Rate);
    smoothMq5Rate += RATE_EMA_ALPHA * (r5 - smoothMq5Rate);
  }

  const bool dhtFresh = dhtEverRead && (now - lastGoodDhtMs <= SENSOR_STALE_MS);
  if (!warmedUp) {
    showState(STATE_WARMUP);
  } else if (!dhtFresh) {
    // Sensor faults are visible as yellow; gas alarm still operates from MQ sensors.
    showState(STATE_SENSOR_FAULT);
  }

  // Warning and alarm are based only on sensor thresholds, with persistence to
  // reject brief noise spikes. Gas/smoke logic does not depend on the DHT11.
  const float mq2Deviation = baselineReady && baselineMq2 > 0.001f
                                 ? fabsf(mq2Raw - baselineMq2) / baselineMq2
                                 : 0.0f;
  const float mq5Deviation = baselineReady && baselineMq5 > 0.001f
                                 ? fabsf(mq5Raw - baselineMq5) / baselineMq5
                                 : 0.0f;
  const bool warningGas = mq2Deviation >= MQ2_WARNING_CHANGE ||
                          mq5Deviation >= MQ5_WARNING_CHANGE;
  const bool highGas = mq2Raw >= MQ2_ALARM_FRACTION || mq5Raw >= MQ5_ALARM_FRACTION;
  if (warmedUp && warningGas) {
    if (warningCandidateSince == 0) warningCandidateSince = now;
  } else {
    warningCandidateSince = 0;
  }
  if (baselineReady && highGas) {
    if (alarmCandidateSince == 0) alarmCandidateSince = now;
    if (now - alarmCandidateSince >= CONFIRM_MS) enterAlarm();
  } else {
    alarmCandidateSince = 0;
  }

  currentMq2Rate = smoothMq2Rate;
  if (alarmLatched) {
    currentPrediction = "LEAK";
    showState(STATE_ALARM);
  } else if (!baselineReady) {
    currentPrediction = "WARMUP";
    showState(STATE_WARMUP);
  } else if (warningCandidateSince != 0 && now - warningCandidateSince >= WARNING_CONFIRM_MS) {
    currentPrediction = "WARNING";
    showState(STATE_WARNING);
  } else if (!dhtFresh) {
    // DHT fault is reported on dashboard; gas detection continues from MQ sensors.
    currentPrediction = "SENSOR_FAULT";
    showState(STATE_SENSOR_FAULT);
  } else {
    currentPrediction = "SAFE";
    showState(STATE_NORMAL);
  }

  Serial.printf("MQ2=%.3f MQ5=%.3f T=%.1fC RH=%.1f%% rates=(%.4f,%.4f) status=%s state=%u\n",
                mq2Raw, mq5Raw, dhtValid ? tempC : -1.0f,
                dhtValid ? humidity : -1.0f, smoothMq2Rate, smoothMq5Rate,
                currentPrediction, static_cast<unsigned>(state));

  currentTemperature = dhtValid ? tempC : NAN;
  currentHumidity = dhtValid ? humidity : NAN;
  currentMq2Rate = smoothMq2Rate;
  telemetryReady = true;

  previousMq2 = mq2Norm;
  previousMq5 = mq5Norm;
  havePrevious = true;
}
