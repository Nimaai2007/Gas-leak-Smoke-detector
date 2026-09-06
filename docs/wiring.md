# Wiring Reference

| Component | ESP32 connection |
|---|---|
| MQ-2 AOUT | GPIO 34 |
| MQ-6 AOUT | GPIO 35 |
| DHT11 DATA | GPIO 4 |
| Green LED | GPIO 26 |
| Yellow LED | GPIO 27 |
| Red LED | GPIO 14 |
| Buzzer | GPIO 25 |

Use appropriate resistors, common ground, and a suitable power arrangement for your actual modules. MQ-series modules should be interfaced within the ESP32 ADC voltage limits.
