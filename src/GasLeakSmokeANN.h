#pragma once

/*
  Small feed-forward ANN inference model for ESP32.

  IMPORTANT: This file contains a placeholder, untrained model. Its output is
  not a gas safety measurement and must not be used as a life-safety alarm.
  Replace weights/biases with parameters exported from a model trained and
  validated on representative sensor data before relying on ANN predictions.

  Inputs (normalized to [0, 1]):
    MQ-2, MQ-5, temperature, humidity,
    MQ-2 rate, MQ-5 rate, temperature rate, humidity rate,
    MQ-2/MQ-5 disagreement
  Output: 0..1 risk score (untrained placeholder).
*/

#include <math.h>

namespace GasLeakANN {
constexpr int INPUTS = 9;
constexpr int HIDDEN = 8;

inline float sigmoid(float x) {
  if (x > 15.0f) return 0.9999997f;
  if (x < -15.0f) return 0.0000003f;
  return 1.0f / (1.0f + expf(-x));
}

// Placeholder weights only. Train/export a real model before enabling ANN-led
// safety decisions. Zero weights yield an uninformative 0.5 score.
inline float predict(const float input[INPUTS]) {
  static const float w1[HIDDEN][INPUTS] = {{0}};
  static const float b1[HIDDEN] = {0};
  static const float w2[HIDDEN] = {0};
  static const float b2 = 0;

  float hidden[HIDDEN];
  for (int h = 0; h < HIDDEN; ++h) {
    float sum = b1[h];
    for (int i = 0; i < INPUTS; ++i) sum += w1[h][i] * input[i];
    hidden[h] = sigmoid(sum);
  }
  float output = b2;
  for (int h = 0; h < HIDDEN; ++h) output += w2[h] * hidden[h];
  return sigmoid(output);
}
}  // namespace GasLeakANN
