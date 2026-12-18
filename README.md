# ESP32 IoT Weather Station

A college team project that combines environmental sensing, local display and IoT telemetry to monitor weather and air quality.

## Features
- DHT11: temperature (°C) and relative humidity (%).
- BMP280: atmospheric pressure (hPa); pressure trends provide an experimental indication of possible rain.
- Rain sensor: detects water on the sensing surface.
- MQ135: monitors changes in air quality using a relative gas-sensor reading.
- LCD: local live measurements.
- ThingSpeak: remote measurements and historical charts over Wi-Fi.

## Architecture
```mermaid
flowchart LR
    A[DHT11] --> E[ESP32]
    B[BMP280] --> E
    C[Rain sensor] --> E
    D[MQ135] --> E
    E --> F[LCD display]
    E --> G[Wi-Fi / ThingSpeak]
```

## Hardware and wiring
The following pin assignments are configurable in the firmware and are an example for an ESP32 DevKit.

| Component | ESP32 connection |
| --- | --- |
| DHT11 data | GPIO 4 |
| BMP280 and I2C LCD SDA/SCL | GPIO 21 / 22 |
| Rain sensor digital output | GPIO 27 |
| MQ135 analogue output | GPIO 34 (ADC1) |
| Ground | Common GND |

Use a 3.3 V-compatible BMP280 breakout. Ensure every signal entering the ESP32 stays within its permitted voltage range: a 5 V LCD backpack may require an I2C level shifter, and 5 V rain/MQ135 modules can require output level conversion or a voltage divider. Power the MQ135 heater from an appropriate supply rather than a GPIO. Follow the actual module pinout.

## Software setup
1. Install Arduino IDE and the ESP32 board package.
2. Install Adafruit DHT sensor library, Adafruit Unified Sensor, Adafruit BMP280, LiquidCrystal_I2C and ThingSpeak.
3. Open `firmware/weather_station/weather_station.ino`.
4. Copy `secrets.example.h` to `secrets.h` in the sketch folder. Enter your Wi-Fi credentials, numeric ThingSpeak channel ID and write API key. Never commit the real file.
5. Configure ThingSpeak fields: 1 temperature, 2 humidity, 3 pressure, 4 rain detected, 5 MQ135 ADC, 6 falling-pressure indication.
6. Choose the ESP32 board and serial port, upload, and open Serial Monitor at 115200 baud.

## Measurement limitations
A pressure decrease is a simple experimental heuristic, not a validated weather forecast. Warm-up, calibration and environmental compensation matter for MQ135; a raw ADC value is **not an official AQI**. The LCD address, sensor polarity, and pressure threshold may require adjustment. Firmware configuration and hardware performance must be verified on the actual hardware.

## Project attribution
College team project. Published as a portfolio record with team-project attribution.
