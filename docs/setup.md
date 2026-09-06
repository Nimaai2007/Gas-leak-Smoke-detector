# Setup

## ML environment
1. Install Python 3.10+.
2. Run `python -m pip install -r model/requirements.txt`.
3. Run `python model/train.py` from the repository root.

## ESP32 environment
1. Open `hardware/firmware/firmware.ino` in Arduino IDE.
2. Select an ESP32 development board and the correct serial port.
3. Install the DHT sensor library.
4. Upload and open Serial Monitor at 115200 baud.

The firmware is a standalone sensor/alert prototype; the Python model pipeline is kept separate for training and evaluation.
