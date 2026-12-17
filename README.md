# Scoliosis Brace Monitor

An embedded system that measures the force applied inside a scoliosis brace, records it, and tracks how long the brace is worn each day. A companion Android app shows live readings and sets the daily goal over Bluetooth.

Undergraduate thesis project by Dimitra Prapa.

> Research prototype. It is not a medical device and must not be used for diagnosis or treatment decisions.

## Why

Brace treatment depends on the brace being worn for the prescribed hours and applying pressure where it should. This prototype records both, so wear time does not rely on memory.

## How it works

```mermaid
flowchart LR
    S[3 FSR sensors] -->|analog| T[Teensy 4.0]
    C[DS3231 clock] -->|I2C| T
    T -->|SPI| D[SD card log]
    T <-->|UART| B[HC-05 Bluetooth]
    B <--> A[Android app]
```

1. About once per second, the Teensy averages 10 samples from each sensor and converts them to force and pressure.
2. Wear time counts only while **all three** sensors read more than 3 N.
3. Readings go to the SD card with a timestamp, and forces go to the app over Bluetooth.
4. At the daily cutoff (00:00 by default) the system compares wear time with the goal, writes a report and resets the counter.

If the SD card is removed, the firmware reports an error and retries until logging can resume.

## Hardware

| Component | Purpose | Connection in the code |
|---|---|---|
| Teensy 4.0 | Main controller | 12-bit ADC |
| 3 × FSR402 or similar | Force sensing | `A0`, `A1`, `A2`, through voltage dividers |
| DS3231 | Real-time clock | I2C (`Wire`) |
| SD card module | Data logging | SPI, chip select on pin `10` |
| HC-05 | Bluetooth | `Serial1`, 9600 baud |
| LiPo battery | Power | |

## Repository structure

```text
firmware/scoliosis_brace_monitor/   Teensy firmware
matlab/                             Scripts that plot sensor data live
app/                                Blocks code of the Android app (MIT App Inventor)
```

## Getting started

1. Install the Arduino IDE with Teensy support (Teensyduino).
2. Install the **RTClib** library (Adafruit).
3. Open `firmware/scoliosis_brace_monitor/scoliosis_brace_monitor.ino`.
4. Select **Teensy 4.0** and upload.
5. Open the Serial Monitor at 9600 baud to see the readings.

## Settings

| Variable | Default | Meaning |
|---|---|---|
| `goalHours`, `goalMinutes` | 15 h 0 min | Daily wear goal |
| `cutoffHour`, `cutoffMinute` | 00:00 | Time of the daily report |
| `deviationHours` | 0.016667 (1 min) | How close to the goal counts as "almost" |
| `READ_INTERVAL` | 1000 ms | Minimum time between readings |

## Bluetooth commands

| Command | Example | Reply |
|---|---|---|
| Set the clock (24-hour, or 12-hour with AM/PM) | `SETTIME:2025-08-04 14:30:00` | `RTC updated from Bluetooth!` |
| Set the daily goal | `SETGOAL:15:00` | `Goal updated: 15h 0m` |

## Calculations

```cpp
voltage  = raw * (3.3 / 4095.0);
force    = pow(voltage / 3.3, 2.5) * 100.0;   // N, 0 below 0.1 V
pressure = (force / 0.000127) / 1000.0;       // kPa, sensor area in m²
```

## Log format

Readings are appended to `data4.txt`. Illustrative entry:

```text
2025-08-04 12:00:01

Force1(N): 5.1  Force2(N): 4.4  Force3(N): 6.4
Pressure1(kPa): 39.8  Pressure2(kPa): 35.0  Pressure3(kPa): 50.5
```

## Live plots in MATLAB

| Script | What it plots | Baud |
|---|---|---|
| `plot_live_forces.m` | Force from the three sensors, from the firmware in this repository | 9600 |
| `plot_temperature_pressure_battery.m` | Temperature, FSR voltage, power and battery voltage. Needs firmware that sends those values, which is not included here | 115200 |

Set the serial port (`COM6` in the scripts) to match your computer.

## Limitations

- The force curve is an approximation of the sensor response, so values are estimates unless each sensor is calibrated.
- The current day's wear time is held in memory and is lost if power is cut before the daily report.
