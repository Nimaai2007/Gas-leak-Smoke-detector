# Paper Abstract

**ANN-Based Early LPG Gas Leak / Smoke Detector for Kitchen Safety**

Liquefied Petroleum Gas (LPG) is widely used for cooking, but an unnoticed leakage can become dangerous when gas accumulates near a flame, heat source or electrical equipment. This project presents an IoT-enabled safety system that combines gas sensing, environmental sensing and Artificial Neural Network (ANN) based classification for early identification of abnormal conditions. MQ-2 and MQ-6 sensors are used for gas-related measurements, while a DHT11 sensor provides temperature and humidity information. An ESP32 acts as the central controller and prepares a five-feature input consisting of the two gas readings, temperature, humidity and the rate of change of the MQ-2 signal.

Two ANN approaches are considered for comparison: a conventional shallow Multilayer Perceptron (MLP) and a deeper feed-forward Deep Neural Network (DNN). Both models use the same input features and the same three output classes—Safe, Warning and Leak—so that the architectural comparison is controlled. Evaluation should use accuracy, precision, recall, F1-score, false-alarm rate, missed-detection rate, training time, inference time and model size.

## Source note

This abstract preserves the terminology and design described in the supplied academic report. The report explicitly says its current experiment values are mock/illustrative and must be replaced by actual experiment results before submission.
