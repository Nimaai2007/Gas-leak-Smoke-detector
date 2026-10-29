# 🔥 IoT-Based ANN Gas Leak & Smoke Detection System

> An IoT-enabled gas leak and smoke detection prototype using **ESP32, MQ-2, MQ-6, DHT11, and Artificial Neural Networks (ANN)**.

![ESP32](https://img.shields.io/badge/Hardware-ESP32-blue)
![Python](https://img.shields.io/badge/Python-3.10%2B-yellow)
![ML](https://img.shields.io/badge/AI-ANN-orange)
![Models](https://img.shields.io/badge/Models-MLP%20%7C%20DNN-purple)
![Status](https://img.shields.io/badge/Status-Academic%20Prototype-green)

---

## 📌 Overview

This project develops an intelligent gas and smoke detection system that combines **multiple sensor measurements** with ANN-based classification.

Instead of depending only on a fixed gas threshold, the system analyzes:

```text
MQ-2 + MQ-6 + Temperature + Humidity + MQ-2 Rate of Change
```

The system classifies the environment into:

- 🟢 **SAFE**
- 🟡 **WARNING**
- 🔴 **LEAK**

Two ANN architectures are implemented and compared:

**MLP (Multilayer Perceptron)** and **DNN (Deep Neural Network)**.

---

## 🏗️ System Architecture

```text
MQ-2 ─┐
MQ-6 ─┼──> ESP32 ──> Feature Extraction ──> ANN
DHT11 ┘                                      │
                                             ▼
                                  ┌────────────────────┐
                                  │ SAFE / WARNING /   │
                                  │       LEAK         │
                                  └─────────┬──────────┘
                                            ▼
                                    LED / Buzzer / Relay
```

### Input Features

| Feature | Description |
|---|---|
| `mq2` | MQ-2 gas/smoke reading |
| `mq6` | MQ-6 LPG/gas reading |
| `temperature_c` | Temperature (°C) |
| `humidity_pct` | Humidity (%) |
| `mq2_rate` | Rate of change of MQ-2 |

---

## 🔌 Hardware

| Component | Purpose |
|---|---|
| **ESP32** | Main controller |
| **MQ-2** | Gas & smoke sensing |
| **MQ-6** | LPG/gas sensing |
| **DHT11** | Temperature & humidity |
| **Buzzer** | Audible alert |
| **LED** | Visual indication |
| **Relay** | Optional safety control |

Circuit:

```text
hardware/circuit_diagram.svg
```

Firmware:

```text
hardware/firmware/firmware.ino
```

---

## 🧠 Machine Learning

The five sensor features are standardized using **StandardScaler** before training.

### MLP

```text
Input → 6 → 4 → Output
```

- Hidden layers: `(6, 4)`
- Activation: ReLU
- Solver: Adam
- Maximum iterations: 500

### DNN

```text
Input → 16 → 12 → 8 → Output
```

- Hidden layers: `(16, 12, 8)`
- Activation: ReLU
- Solver: Adam
- Maximum iterations: 500

Both models use the **same dataset, features, preprocessing, classes, and evaluation procedure**.

---

## 📊 Results

Current demonstration results using the included dataset:

| Model | Accuracy | Precision | Recall | F1 |
|---|---:|---:|---:|---:|
| **MLP** | 98.33% | 98.41% | 98.33% | 98.33% |
| **DNN** | **100%** | **100%** | **100%** | **100%** |

> ⚠️ The dataset is **synthetic/demo data**. These results do **not** represent validated real-world detection performance.

For real-world evaluation, the system should be tested using physical sensor data and metrics such as false-alarm rate, missed-detection rate, inference time, memory usage, and robustness.

---

## 📁 Project Structure

```text
.
├── README.md
├── architecture.txt
│
├── docs/
│   ├── architecture.md
│   ├── setup.md
│   └── wiring.md
│
├── hardware/
│   ├── README.md
│   ├── circuit_diagram.svg
│   └── firmware/
│       └── firmware.ino
│
├── model/
│   ├── dataset/
│   │   └── sample_sensor_data.csv
│   ├── train.py
│   ├── evaluate.py
│   ├── predict.py
│   ├── requirements.txt
│   ├── mlp/
│   └── dnn/
│
├── research/
│   └── paper_abstract.md
│
└── results/
    ├── metrics.csv
    ├── feature_definition.csv
    ├── mlp_confusion_matrix.csv
    └── dnn_confusion_matrix.csv
```

---

## ⚙️ Setup

### Install Python Dependencies

Python **3.10+** is recommended.

```bash
python -m pip install -r model/requirements.txt
```

Main libraries:

```text
NumPy
Pandas
Scikit-learn
H5Py
```

### Train Models

```bash
python model/train.py
```

### Evaluate Models

```bash
python model/evaluate.py
```

Generates accuracy, precision, recall, F1-score and confusion matrices.

### Run Prediction

```bash
python model/predict.py --mq2 700 --mq6 500 --temperature 28 --humidity 55 --mq2-rate 10 --model dnn
```

Available models:

```text
mlp
dnn
```

---

## 📡 ESP32 Setup

1. Install Arduino IDE.
2. Add ESP32 board support.
3. Open:

```text
hardware/firmware/firmware.ino
```

4. Select the ESP32 board and serial port.
5. Install the required DHT library.
6. Upload the firmware.
7. Open Serial Monitor at **115200 baud**.

---

## 🔬 Research Focus

The project investigates whether **multi-sensor ANN classification** can provide a more intelligent detection approach than single-sensor threshold methods.

Key research areas:

- Multi-sensor data fusion
- MQ-2 signal trend analysis
- ANN-based classification
- MLP vs DNN comparison
- Embedded IoT integration
- Real-time safety alerts

---

## 🚀 Future Work

- Collect real-world sensor datasets
- Sensor calibration and noise filtering
- Real-time ANN inference on ESP32
- TensorFlow Lite Micro deployment
- Model quantization and optimization
- IoT/cloud monitoring dashboard
- Mobile alert notifications
- Sensor-failure detection
- Cross-validation and hyperparameter tuning
- Controlled LPG/smoke experiments
- Long-duration environmental testing

---

## ⚠️ Limitations & Safety

This is an **academic research prototype**, not a certified safety device.

MQ-series sensors require calibration and can be affected by temperature, humidity, aging, and environmental conditions. The current ML results are based on synthetic data.

Do **not** rely on this project as the sole protection against LPG leakage, fire, smoke, or other hazardous conditions. Real-world deployment requires certified safety equipment and professional validation.

---

## 👨‍💻 Author

**Nimaai**  
Academic / Student Research Project

### Status

🟢 **Academic Prototype / Research Implementation**

**ESP32 → Sensors → Feature Extraction → ANN → Classification → Safety Alert**
