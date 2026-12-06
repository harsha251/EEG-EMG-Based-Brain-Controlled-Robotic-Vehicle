# EEG–EMG Based Brain-Controlled Robotic Vehicle

A real-time hybrid Brain-Computer Interface (BCI) and Electromyography (EMG) control system that translates human brainwave focus and muscle contractions into wireless robotic vehicle movement.

## 📸 Hardware Prototype
![Hardware Setup 1](project(image%201).jpeg)
![Hardware Setup 2](project(image%202).jpeg)

---

## 🛠️ Tech Stack & Hardware
* **Microcontrollers:** ESP32-C6 (Transmitter / DSP Node), Seeed Studio XIAO ESP32-C3 (Receiver / Motor Controller)
* **Biopotential Acquisition:** EEG & Dual-Channel EMG Front-End
* **Communication:** Bluetooth Low Energy (BLE)
* **Actuation:** MX1508 Dual DC Motor Driver + DC Geared Motors
* **Firmware & Tools:** Embedded C++, Arduino IDE, Fast Fourier Transform (FFT)

---

## ⚙️ System Architecture & Control Logic

The system splits signal processing and motor actuation across two ESP32 nodes communicating over BLE:

1. **Signal Acquisition & DSP (`remote_esp32c6.ino` on ESP32-C6):**
   * Captures raw biopotential signals from frontal EEG and bilateral arm EMG channels.
   * Performs real-time **FFT frequency-band analysis** on the EEG stream to isolate concentration-related **Beta band** power.
   * Processes EMG amplitude thresholds from left and right arm muscle activations.
2. **Wireless Transmission (`BLE`):**
   * Maps classified cognitive and muscular states into compact control packets and transmits them wirelessly to the vehicle controller.
3. **Motor Actuation (`seed-esp32c6.ino` on XIAO ESP32-C3 + `MX1508`):**
   * Receives BLE command packets and drives the DC motors via PWM signals through the MX1508 driver.

### Control Mapping
| Biopotential Input | Signal Condition | Vehicle Action |
| :--- | :--- | :--- |
| **EEG (Frontal)** | Elevated Beta-band activity (Focus/Concentration) | **Forward** |
| **EMG (Left Arm)** | Unilateral left arm muscle activation | **Turn Left** |
| **EMG (Right Arm)** | Unilateral right arm muscle activation | **Turn Right** |
| **EMG (Both Arms)** | Simultaneous bilateral arm activation | **Reverse** |
| **Idle / Baseline** | Below EEG & EMG activation thresholds | **Stop** |

---

## 📁 Repository Files
* `remote_esp32c6.ino` — Transmitter firmware (EEG FFT analysis, EMG thresholding, BLE server)
* `seed-esp32c6.ino` — Receiver firmware (BLE client & MX1508 PWM motor control)
* `project(image 1).jpeg` & `project(image 2).jpeg` — Physical hardware prototype photos

---

## 🚀 Getting Started

### Prerequisites
* **Arduino IDE** (v2.x recommended) with the **Espressif ESP32 Board Package** installed.
* Required libraries: `arduinoFFT` and standard ESP32 `BLEDevice` libraries.

### Flashing the Firmware
1. **Transmitter (ESP32-C6):**
   * Open `remote_esp32c6.ino` in Arduino IDE (create a matching `remote_esp32c6` sketch folder if prompted).
   * Select **ESP32C6 Dev Module** as the board, connect via USB, and click **Upload**.
2. **Receiver (Seeed Studio XIAO ESP32-C3):**
   * Open `seed-esp32c6.ino` in Arduino IDE (create a matching `seed-esp32c6` sketch folder if prompted).
   * Select **XIAO_ESP32C3** as the board, connect via USB, and click **Upload**.
3. **Power Up:**
   * Power the vehicle chassis and MX1508 motor driver. Once the transmitter boots, both nodes automatically pair over BLE.

---

