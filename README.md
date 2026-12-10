# Acoustic Wireless Telemetry

Sends text between two ESP32 boards using **sound** instead of radio.

One board plays a sequence of audio tones through a speaker. The other listens with a microphone and reconstructs the text. No Wi-Fi, no Bluetooth, no radio licence — the audio channel is the link.

![Final prototype](images/prototype.jpg)

*Left: transmitter (ESP32 + volume control + speaker terminals). Right: receiver (ESP32 + INMP441 microphone).*

## At a glance

| | |
|---|---|
| **Range** | 0 % error to 2 m, 50 % error at 4 m |
| **Data rate** | 5.3 bit/s payload (6.7 bit/s on air) |
| **Modulation** | Dual-tone FSK, 2000–3600 Hz |
| **Hardware** | 2 × ESP32-WROOM, INMP441 I2S microphone, amplifier + speaker |

## Where to look

| Document | What it covers |
|---|---|
| [How it works](docs/HOW_IT_WORKS.md) | Modulation, framing, decoding, data rate |
| [Connections](docs/CONNECTIONS.md) | Pinout, wiring diagram, assembly notes |
| [Testing and results](docs/TESTING_AND_RESULTS.md) | Measured performance, test logs, limitations |
| [`firmware/transmitter/`](firmware/transmitter/) | Transmitter sketch |
| [`firmware/receiver/`](firmware/receiver/) | Receiver sketch |

## Quick start

1. Wire both boards as described in [Connections](docs/CONNECTIONS.md).
2. Open `firmware/transmitter/transmitter.ino` in the Arduino IDE and flash it to the transmitter board.
3. Open `firmware/receiver/receiver.ino` and flash it to the receiver board.
4. Open both serial monitors at **115200 baud**.
5. Type a message on the transmitter and press Enter.

---

Built for the IEEE IGNITE internship programme, Dept. of ECE, JNN College of Engineering.
