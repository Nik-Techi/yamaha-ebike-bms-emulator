# Yamaha E-Bike BMS Emulator (36V / 10S)

[![Platform](https://img.shields.io/badge/Platform-Arduino%20Nano-00979D?style=flat-square&logo=arduino&logoColor=white)](https://www.arduino.cc/)
[![Protocol](https://img.shields.io/badge/Protocol-UART%202400%208E1-d97706?style=flat-square)](#4-key-code-highlights)
[![Battery](https://img.shields.io/badge/Battery-10S%20Li--Ion%20(36V)-22c55e?style=flat-square)](#5-build-log-step-by-step)
[![License](https://img.shields.io/badge/License-MIT-blue?style=flat-square)](LICENSE)

An Arduino-based **protocol emulator ("dongle")** for proprietary 36V Yamaha e-bike battery systems.  
This project replaces the locked, faulty original Yamaha BMS electronics with an open **Smart Bluetooth BMS** and an **Arduino Nano** that sends a valid 19-byte data frame with checksum to the Yamaha mid-drive motor every **250 ms** through an optocoupler — including a **WS2812B LED fuel gauge** behind the original housing window.

<p align="center">
  <img src="docs/images/06_rainbow_fuel_gauge.jpg" alt="Yamaha E-Bike Battery with WS2812B Rainbow Fuel Gauge" width="520">
</p>

> [!WARNING]
> **Safety Notice:** Working on 36V/42V lithium-ion battery packs carries serious fire and injury risks in case of short circuits or incorrect wiring. This repository is for documentation, research, and educational purposes only. Reproduce at your own risk.

---

## Table of Contents

- [1. Overview](#1-overview)
- [2. Hardware & Schematic](#2-hardware--schematic)
- [3. Setup & Usage](#3-setup--usage)
- [4. Key Code Highlights](#4-key-code-highlights)
- [5. Build Log (Step by Step)](#5-build-log-step-by-step)
- [6. Conclusion & Field Test](#6-conclusion--field-test)
- [7. Repository Structure](#7-repository-structure)

---

## 1. Overview

Modern Yamaha e-bike motors communicate with the battery's original BMS (Battery Management System) over a serial data line. If the motor does not periodically receive a valid data packet with the right checksum, it refuses to assist and enters an error state.

When the original BMS fails or when building a custom 10S pack, this lock blocks the entire bike. This project solves the problem in two layers:

1. **Protection & Monitoring via Smart Bluetooth BMS:** Handles safe charging/discharging, cell balancing, and live telemetry via smartphone app (see also my companion [Raymon E-Nine JBD BMS App](https://github.com/Nik-Techi/raymon-ebike-bms-app)).
2. **Protocol Emulation via Arduino Nano:**
   - Measures the current pack voltage through a resistor divider (`100 kΩ / 10 kΩ`).
   - Smooths out voltage drops under load (*voltage sag*) using a digital low-pass filter.
   - Maps the voltage to a realistic percentage (`0–100%`) using a non-linear Li-Ion discharge curve.
   - Sends the full 19-byte Yamaha frame (`2400 Baud, 8E1`) every **250 ms**, galvanically isolated through an optocoupler.
   - Drives **4 addressable WS2812B LEDs** as a visual battery indicator behind the original Yamaha window.

---

## 2. Hardware & Schematic

### Schematic

<p align="center">
  <img src="hardware/schematic.jpg" alt="Yamaha Hacking Dongle Schematic" width="760">
</p>

> A high-resolution PDF version is available at [`hardware/schematic.pdf`](hardware/schematic.pdf).

### Bill of Materials

| Component | Spec / Value | Role in System |
| :--- | :--- | :--- |
| **Microcontroller** | Arduino Nano (5V logic) | Voltage measurement, filtering, protocol emulation & LED control |
| **BMS** | 10S Smart Bluetooth BMS | Cell protection, balancing & BLE telemetry |
| **Buck Converter** | DC-DC Step-Down | Steps 30–42 V battery voltage down to Arduino `VIN` |
| **Voltage Divider** | `100 kΩ` + `10 kΩ` resistors | Scales 42 V down to < 5 V for pin `A0` (calibrated factor `10.78`) |
| **Signal Isolation** | Optocoupler + `1 kΩ` resistor | Galvanic isolation between Arduino `D1/TX` and the e-bike data line |
| **Fuel Gauge** | 4× WS2812B RGB LEDs | Visual charge level indicator on the battery case |
| **Switch** | Toggle switch | Powers/disconnects the emulator circuit |

### Pinout (Arduino Nano)

| Pin | Function | Description |
| :--- | :--- | :--- |
| `VIN` / `GND` | Power supply | Output from the DC-DC step-down converter |
| `A0` | `VOLT_PIN` | Analog voltage sensing via the `100 kΩ / 10 kΩ` divider |
| `D1 (TX)` | Yamaha UART TX | Serial data line (`2400 Baud, 8E1`) through `1 kΩ` to the optocoupler |
| `D4` | `LED_PIN` | Data line (`DIN`) for the 4× WS2812B LEDs |

---

## 3. Setup & Usage

### Flashing the Firmware

1. Open **Arduino IDE** and install the **`FastLED`** library via the Library Manager.
2. Open the final sketch:  
   [`firmware/yamaha_bms_emulator_final/yamaha_bms_emulator_final.ino`](firmware/yamaha_bms_emulator_final/yamaha_bms_emulator_final.ino)
3. Select **Arduino Nano** as the board and flash the sketch.
4. *(Important if building your own)*: Measure the real pack voltage with a multimeter and fine-tune `TEILER_FAKTOR` (default: `10.78`) so the readings match reality.

### Daily Operation & LED Codes

* **Power On:** As soon as the battery / switch is turned on, all 4 LEDs briefly flash **white** on boot. The emulator then automatically takes over communication with the Yamaha display and motor.
* **On-Battery Charge Level (10% steps):**

| Charge Level | Active LEDs | Color / Effect | Meaning |
| :--- | :---: | :--- | :--- |
| **90% – 100%** | 4 LEDs | Rainbow wave | Full / nearly full |
| **80% – 89%** | 4 LEDs | Green | Very good charge |
| **70% – 79%** | 4 LEDs | Yellow-Green | Good charge |
| **60% – 69%** | 3 LEDs | Yellow-Green | Solid remaining capacity |
| **50% – 59%** | 3 LEDs | Yellow | Half full |
| **40% – 49%** | 2 LEDs | Orange | Below half |
| **30% – 39%** | 2 LEDs | Red-Orange | Charge soon |
| **20% – 29%** | 1 LED | Red-Orange | Low charge |
| **10% – 19%** | 1 LED | Red | Reserve |
| **0% – 9%** | 1 LED | **Blinking Red (300 ms)** | Critical – charge immediately |

---

## 4. Key Code Highlights

The final firmware is in [`yamaha_bms_emulator_final.ino`](firmware/yamaha_bms_emulator_final/yamaha_bms_emulator_final.ino) (204 lines). After an initial unsmoothed test and a V2 with `millis()` timing, the final version solves three key technical challenges:

### 1. Serial Protocol & 19-Byte Frame (`2400 Baud, 8E1`)

```cpp
// data[4] is the battery percentage, data[18] is the checksum
byte data[] = {0xFF,0xFF,0x0E,0x06,0x64,0x19,0x01,0x7F,0x7F,0x7F,0x2A,0xF8,0x01,0x18,0x11,0x80,0x7F,0x7F,0x00};

void setup() {
  // 2400 Baud, 8 Data Bits, Even Parity, 1 Stop Bit
  Serial.begin(2400, SERIAL_8E1);
}
```
* **Details:** The Yamaha motor does not use standard `8N1` UART — it strictly requires **Even Parity (`SERIAL_8E1`)** at **2400 Baud**. Inside this 19-byte packet, the calculated percentage sits at `data[4]` and the checksum at `data[18]`.

### 2. Dynamic Checksum (`chksum()`)

```cpp
byte chksum() {
  int _t = data[0];
  for (byte i = 17; i > 0; i--) {
    _t = _t - data[i];
  }
  return ((_t % 256) + 256);
}
```
* **Details:** Because `data[4]` changes continuously while riding, the checksum must be recalculated before every transmission. If `data[18]` is off, the motor rejects the frame.

### 3. 98/2 Low-Pass Filter ("Software Shock Absorber")

```cpp
if (firstRead) {
  smoothedVoltage = measuredVoltage; // Use real voltage immediately at startup
  firstRead = false;
} else {
  // 98% previous value, 2% new value -> prevents heavy fluctuation on steep climbs
  smoothedVoltage = (smoothedVoltage * 0.98) + (measuredVoltage * 0.02);
}
```
* **Details:** On steep climbs the motor draws high current, causing temporary *voltage sag*. Without filtering, the display percentage would plummet under load and jump back up at traffic lights. Exponential smoothing (`98%` old / `2%` new every 100 ms) keeps the readout steady and realistic, while `firstRead` ensures an accurate initial reading on boot.

### 4. Non-Linear Li-Ion Discharge Curve (`getBatteryPercentage()`)

```cpp
int getBatteryPercentage(float v) {
  if (v >= 41.2) return 100;
  if (v >= 40.2) return mapFloat(v, 40.2, 41.2, 90, 100);
  // ...
  if (v >= 37.0) return mapFloat(v, 37.0, 38.3, 60, 70);
  if (v >= 36.0) return mapFloat(v, 36.0, 37.0, 50, 60); // 36.0V = exact 50%
  if (v >= 35.0) return mapFloat(v, 35.0, 36.0, 40, 50);
  // ...
  return 0;
}
```
* **Details:** Lithium-ion cells do not discharge linearly. Most of the usable capacity sits in the middle plateau (`38.3 V` to `33.8 V`), while voltage drops rapidly below `32.5 V`. Piecewise linear interpolation models this real cell curve accurately.

### 5. Non-Blocking Multitasking with `millis()`

```cpp
if (currentMillis - previousMillisVoltage >= 100) { ... } // Voltage every 100 ms
if (currentMillis - previousMillisLED >= 50)      { ... } // LEDs every 50 ms
if (currentMillis - previousMillisYamaha >= 250)  { ... } // Yamaha frame every 250 ms
```
* **Details:** Instead of blocking `delay()` calls, voltage sampling, smooth LED animations, and the strict 250 ms Yamaha frame timing run in parallel without interfering with each other.

---

## 5. Build Log (Step by Step)

The full conversion from a dead/locked original battery to a tested system took 8 steps:

### Step 1: Remove Original BMS
Removing the original Yamaha BMS board from the pack and exposing the cell taps.

<img src="docs/images/01_original_bms_removal.jpg" alt="Original BMS removed" width="460">

### Step 2: Prepare Balance Harness
Building and routing the 10S balance harness cleanly along the cell block for the new BMS.

<img src="docs/images/02_balancer_wiring.jpg" alt="Balance wiring" width="460">

### Step 3: Install & Wire Smart Bluetooth BMS
Mounting the 10S Smart BMS including temperature sensors and main power leads onto the pack.

<img src="docs/images/03_smart_bms_installed.jpg" alt="Smart BMS installed" width="460">

### Step 4: Bench-Test Arduino & Circuit
Assembling the buck converter, voltage divider, optocoupler, and Arduino Nano on the open housing for flashing and serial verification.

<img src="docs/images/04_arduino_bench_test.jpg" alt="Arduino bench test" width="460">

### Step 5: Cable Management & Case Integration
Securing and bundling all sense and control wires so everything fits safely and vibration-proof inside the original enclosure.

<img src="docs/images/05_cable_management.jpg" alt="Cable management" width="460">

### Step 6: Final Assembly & WS2812B Fuel Gauge
The 4 WS2812B LEDs sit right behind the original Yamaha window to indicate charge status (shown here in 90–100% rainbow mode).

<img src="docs/images/06_rainbow_fuel_gauge.jpg" alt="Finished pack with LEDs" width="460">

### Step 7: App Telemetry & Cell Balancing Check
Monitoring all 10 cell voltages in the Smart BMS app under load (`-147.9 W` / `4.2 A`): cells stay well balanced with a max delta of just `Δ 0.014 V`.

<img src="docs/images/07_smart_bms_app.jpg" alt="Smart BMS app telemetry" width="420">

### Step 8: Full-Load Capacity Test
Final discharge test on an electronic load at a constant **150 W**: measured usable capacity of **394.148 Wh (`10.913 Ah`)** with no cutoffs or overheating.

<img src="docs/images/08_capacity_test_394wh.jpg" alt="Capacity test 394 Wh" width="420">

---

## 6. Conclusion & Field Test

The system was tested on real rides and met every expectation:

* **100% Acceptance:** The Yamaha mid-drive motor accepts the rebuilt battery with zero error codes or dropouts.
* **Climb Test Passed:** Over **750 m of continuous elevation gain** without connection loss or erratic range jumps.
* **Steady Readout:** The `98/2` filter reliably eliminates voltage-sag drops on steep climbs.
* **Verified Hardware:** `394.15 Wh` measured capacity and `0.014 V` cell delta under Smart BMS monitoring.

---

## 7. Repository Structure

```text
yamaha-ebike-bms-emulator/
├── README.md
├── LICENSE
├── .gitignore
├── firmware/
│   ├── yamaha_bms_emulator_final/
│   │   └── yamaha_bms_emulator_final.ino   # Final firmware (filter + discharge curve + 10% LEDs)
│   └── archive/
│       └── yamaha_bms_emulator_v2_250ms.ino      # Earlier version without 98/2 filter
├── hardware/
│   ├── schematic.jpg                             # Schematic (overview)
│   └── schematic.pdf                             # Schematic (PDF)
└── docs/
    └── images/                                   # Documented build-log photos (Steps 1–8)
```

---

<p align="center">
  Built by <strong>Nik (Techi)</strong> · <a href="https://t3chi.dev">t3chi.dev</a> · <a href="https://github.com/Nik-Techi">GitHub</a>
</p>
