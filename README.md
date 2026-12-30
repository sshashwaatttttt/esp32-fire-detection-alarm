# ESP32 Fire & Smoke Detection Alarm

![ESP32 Fire & Smoke Detection Alarm](assets/fire-alarm-visual.png)

A compact, deterministic gas and smoke detection alarm prototype built with an **ESP32**, an **MQ-135** analog sensor, an **NPN transistor driver**, and an **HYT-1203C** piezoelectric buzzer.

## Hardware Wiring
| Component | Connection |
| :--- | :--- |
| **MQ-135 Sensor** | `VCC` → `VIN (5V)`, `GND` → ESP32 `GND`, `A0` → `GPIO 34` |
| **Buzzer Driver** | `GPIO 25` → `1 kΩ` resistor → NPN Transistor Base (`B`) |
| **Transistor Emitter** | `E` → ESP32 `GND` (common ground) |
| **HYT-1203C Buzzer** | `(+)` → `3.3V` or `VIN (5V)`, `(-)` → NPN Transistor Collector (`C`) |
| **Status Indicator** | Built-in ESP32 LED on `GPIO 2` |

## Firmware Behavior (`fire_detection_alarm/fire_detection_alarm.ino`)
- **Clean-Air Baseline Calibration:** Runs 30 calibration steps on startup to establish the room's baseline reading and sets the dynamic threshold (`baseline + 350`).
- **ADC Smoothing:** Averages 10 analog samples per reading cycle on `GPIO 34` to dampen sensor noise.
- **False-Trigger Prevention:** Requires **3 consecutive** above-threshold checks before activating the alarm.
- **Hysteresis Clear Delay:** Waits **2 seconds** after readings fall back below threshold before silencing the alarm.
- **Pulsed Alert:** Drives `GPIO 25` HIGH/LOW in 150 ms pulses through the NPN driver stage (keeping `GPIO 25` LOW on boot).
- **Serial Telemetry:** Prints baseline, smoothed reading, threshold, and alarm state at `115200` baud.

## How to Flash
1. Open `fire_detection_alarm/fire_detection_alarm.ino` in the **Arduino IDE**.
2. Select your **ESP32 Dev Module** board and serial port.
3. Upload the sketch and open Serial Monitor at **`115200` baud** to watch calibration and live sensor output.
