# IEEE Ignite: Acoustic Wireless Telemetry & Data Transmission System

This document contains the official PINOUT mapping, hardware interconnection architecture, and signal specifications for the **Acoustic Wireless Telemetry System** project. Designed for integration into GitHub repositories, technical documentation, and hardware assembly guides.

---

## 1. System Overview & Hardware Mapping

The system operates as a dual-node short-range acoustic modem:
* **Transmitter Node (TX):** Generates dual-tone Frequency Shift Keying (2-FSK) acoustic signals via standard ESP32 PWM / DAC driver.
* **Receiver Node (RX):** Captures acoustic waves via INMP441 I2S MEMS Microphone and executes Goertzel tone detection on an ESP32-C3 microcontroller.

---

## 2. Transmitter Node Pinout (ESP32)

| Pin Name | ESP32 GPIO | Component Connection | Signal Type | Description / Notes |
| :--- | :--- | :--- | :--- | :--- |
| **AUDIO_OUT** | `GPIO 25` | Speaker / Piezo / PAM8403 In | Analog / PWM Output | Tone frequency output ($2000\text{ Hz} - 3600\text{ Hz}$). Requires 1µF series DC-blocking cap if feeding an amplifier. |
| **VCC_5V** | `5V (VIN)` | PAM8403 Amplifier `VCC` | Power (5V) | Dedicated 5V rail for speaker drive amplifier. |
| **VCC_3V3** | `3.3V` | Pull-ups / Logic | Power (3.3V) | Onboard regulated power supply rail. |
| **GND** | `GND` | Common Ground | System Ground | Tied to power supply and amplifier ground. |
| **TXD0** | `GPIO 1` | USB Serial Bridge | UART TX | Serial monitoring at `115200` baud. |
| **RXD0** | `GPIO 3` | USB Serial Bridge | UART RX | Serial command input (`A57F` hex format). |

---

## 3. Receiver Node Pinout (ESP32-C3 & INMP441 MEMS)

| ESP32-C3 Pin | Pin Function | INMP441 Module Pin | Signal Direction | Description / Specifications |
| :--- | :--- | :--- | :--- | :--- |
| **GPIO 5** | `I2S_WS` | `WS` (Word Select) | ESP32-C3 $\rightarrow$ INMP441 | Left / Right Audio Clock ($f_s = 22,050\text{ Hz}$). Frame synchronization. |
| **GPIO 4** | `I2S_BCK` | `SCK` / `BCLK` | ESP32-C3 $\rightarrow$ INMP441 | Bit Clock ($22050 \times 32 \times 2 = 1.4112\text{ MHz}$). |
| **GPIO 6** | `I2S_SD` | `SD` (Serial Data) | INMP441 $\rightarrow$ ESP32-C3 | 24-bit MSB-aligned digital I2S sample data stream. |
| **GND** | `GND` | `L/R` (Left/Right) | Hardwired Connection | Tied to `GND` to select **Left Channel** output alignment. |
| **3.3V** | `3.3V` | `VDD` | Power Supply | Regulated 3.3V supply. **Do not connect to 5V.** Place 100nF decoupling capacitor across `VDD`-`GND`. |
| **GND** | `GND` | `GND` | System Ground | Tied to common ground plane. |

---

## 4. Signal Layer & FSK Frequency Allocation

| Function / Symbol | Frequency ($Hz$) | Sub-Tone 1 ($Hz$) | Sub-Tone 2 ($Hz$) | Duration ($ms$) |
| :--- | :--- | :--- | :--- | :--- |
| **Preamble Sync Tone** | $2000\text{ Hz}$ | N/A | N/A | $200\text{ ms}$ burst |
| **Channel Guard Gap** | Silence ($0\text{ Hz}$) | N/A | N/A | $50\text{ ms}$ gap |
| **Bit '0' Symbol** | Dual-Tone | $2200\text{ Hz}$ | $3200\text{ Hz}$ | $80\text{ ms}$ total ($40\text{ ms}$ per sub-tone) |
| **Bit '1' Symbol** | Dual-Tone | $2600\text{ Hz}$ | $3600\text{ Hz}$ | $80\text{ ms}$ total ($40\text{ ms}$ per sub-tone) |

---

## 5. Hardware Layout & Assembly Rules

1. **Decoupling Capacitors:** Place a `100nF` ceramic capacitor directly across INMP441 `VDD` and `GND` pins to filter high-frequency switching noise.
2. **I2S Trace Routing:** Keep `WS`, `BCLK`, and `SD` lines short ($<10\text{ cm}$) and uniform in length to prevent clock-data phase skew.
3. **Amplifier Isolation:** Keep speaker drive circuitry away from the INMP441 microphone module to mitigate mechanical feedback and magnetic field coupling.

---
*Created for IEEE Ignite Acoustic Telemetry Project Repository.*
