# Project Architecture

```text
Sensors
  ├── MQ-2 ─────────────┐
  ├── MQ-6 ─────────────┤
  └── DHT11 ────────────┤
                         v
                    ESP32 / Data Layer
                         │
                         ├── five-feature vector
                         │    [MQ2, MQ6, temperature, humidity, d(MQ2)/dt]
                         v
                  ANN Classification Layer
                   ┌───────────────┐
                   │ MLP candidate │
                   └───────────────┘
                   ┌───────────────┐
                   │ DNN candidate │
                   └───────────────┘
                         │
                         v
                  Safe / Warning / Leak
                         │
             ┌───────────┴───────────┐
             v                       v
       Local safety path       Optional reporting
       buzzer / LED / relay      dashboard / network
```

Both ANN candidates must receive identical features, class definitions, preprocessing and test data for a controlled comparison.
