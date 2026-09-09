# Acoustic Wireless Telemetry & Data Transmission System

A short-range acoustic wireless modem built using ESP32 microcontrollers, 2-FSK audio modulation, and Goertzel tone detection via an INMP441 I2S MEMS microphone.

---

## 🚀 Features

* **Dual-Tone FSK Modulation:** Transmits binary payload data using robust multi-tone audio frequencies ($2000\text{ Hz} - 3600\text{ Hz}$).
* **I2S Audio Pipeline:** Uses an INMP441 MEMS microphone for high-fidelity 24-bit digital audio acquisition on the receiver.
* **Goertzel DSP Decoding:** Real-time floating-point Goertzel tone detection running on an ESP32-C3.
* **Error Checking:** CRC8 checksum validation for reliable payload transmission.

---

## 🛠️ Hardware Stack

* **Transmitter (TX Node):** ESP32, Speaker / Piezo Transducer, optional PAM8403 Amplifier.
* **Receiver (RX Node):** ESP32-C3, INMP441 I2S MEMS Microphone.

---

## 📌 Pinout Connections

### Transmitter (ESP32)
| ESP32 Pin | Connected Hardware | Function |
| :--- | :--- | :--- |
| `GPIO 25` | Speaker / Amp In | PWM Audio Output |
| `5V` | Amplifier VCC | Power Supply |
| `GND` | Common Ground | Ground |

### Receiver (ESP32-C3 & INMP441)
| ESP32-C3 Pin | INMP441 Pin | Signal / Function |
| :--- | :--- | :--- |
| `GPIO 5` | `WS` | I2S Word Select (Audio Clock) |
| `GPIO 4` | `SCK` / `BCLK` | I2S Bit Clock |
| `GPIO 6` | `SD` | I2S Serial Data |
| `GND` | `L/R` | Left Channel Alignment |
| `3.3V` | `VDD` | 3.3V Power Supply |
| `GND` | `GND` | System Ground |

For full pin specifications and layout guidelines, check [PINOUT.md](./PINOUT.md).

---

## 📻 Signal & Modulation Specs

* **Sample Rate ($f_s$):** $22,050\text{ Hz}$
* **Preamble Sync Tone:** $2000\text{ Hz}$ ($200\text{ ms}$)
* **Bit '0' Tones:** $2200\text{ Hz}$ + $3200\text{ Hz}$ ($80\text{ ms}$ total)
* **Bit '1' Tones:** $2600\text{ Hz}$ + $3600\text{ Hz}$ ($80\text{ ms}$ total)
* **Frame Format:** $1\text{ Start Bit} + 8\text{ Data Bits} + 1\text{ Stop Bit}$

---

## 💻 Getting Started

1. **Upload Transmitter Firmware:** Flash the ESP32 TX code to your transmitter board using PlatformIO or Arduino IDE.
2. **Upload Receiver Firmware:** Flash the ESP32-C3 RX code to your receiver board.
3. **Transmit Data:** Open the Serial Monitor on the Transmitter (`115200` baud), enter a 4-character hex payload (e.g., `A57F`), and press Enter.
4. **Monitor Receiver:** Check the Receiver Serial Monitor to verify packet reception and CRC8 validation.

---

## 📄 License

Developed for the IEEE Ignite Project.
