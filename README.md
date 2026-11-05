# Acoustic Wireless Telemetry & Data Transmission System

A short-range acoustic modem that sends digital data **over sound** between two ESP32 boards. The transmitter plays a dual-tone FSK signal through a speaker; the receiver listens through an INMP441 I2S microphone and decodes it with the Goertzel algorithm. No radio link and no wires — the audio channel *is* the link.

Built for the IEEE IGNITE project, Dept. of ECE, JNN College of Engineering.

---

## Repository contents

| File | Description |
| :--- | :--- |
| `audio_sfk_v001.ino` | Transmitter firmware — ESP32 |
| `esp_sfk_rec.ino` | Receiver firmware — ESP32-WROOM + INMP441 |
| `PINOUT.md` | Full pinout, wiring diagram and assembly notes |
| `README.md` | This document |

---

## How it works

1. **Preamble.** The transmitter plays a 2000 Hz tone for **300 ms**, then **100 ms of silence**. The receiver watches for 2000 Hz; when it appears and passes a signal-to-noise test, it waits for the silence gap, which marks the start of data.
2. **Framing.** The message is sent as ASCII bytes. Each byte is framed like a UART frame: a **start bit (0)**, **eight data bits** (least-significant bit first) and a **stop bit (1)** — 10 bits per byte.
3. **Modulation — dual-tone FSK.** Each bit is sent as **two tones in sequence**, 75 ms each:
   - bit `0` → 2200 Hz then 3200 Hz
   - bit `1` → 2600 Hz then 3600 Hz

   Using two tones per bit gives **frequency diversity**: the receiver sums the energy of both tones in a pair, so a disturbance on one of them does not immediately flip the decision.
4. **Detection — Goertzel.** The receiver samples at 22,050 Hz and measures the energy at each of the four data tones with the Goertzel algorithm — a single-bin DFT costing roughly one multiply-add per sample, cheap enough to run four filters per bit on a microcontroller. It compares `score(0) = mag(2200) + mag(3200)` against `score(1) = mag(2600) + mag(3600)` and takes the larger.
5. **Frame check.** A byte is accepted only if the start bit is `0` and the stop bit is `1`; otherwise the frame is rejected and its raw bits are printed as a diagnostic.
6. **End of message.** After the final valid byte the receiver meets a frame without valid start/stop framing and closes the message.

---

## Signal specification

| Parameter | Value |
| :--- | :--- |
| Sample rate | 22,050 Hz |
| Preamble tone | 2000 Hz |
| Preamble duration | 300 ms |
| Guard gap (silence) | 100 ms |
| Bit `0` | 2200 Hz + 3200 Hz, 75 ms each |
| Bit `1` | 2600 Hz + 3600 Hz, 75 ms each |
| Bit duration | **150 ms** |
| Frame | start + 8 data + stop = **10 bits per byte** |
| Analysis window | 60 ms, centred in each 75 ms sub-tone |
| Preamble detect threshold | magnitude ≥ 0.015 |
| SNR gate | preamble ÷ probe ratio > 2.0 (probes at 1800 Hz and 2400 Hz) |

---

## Data rate

| Quantity | Value |
| :--- | :--- |
| Raw (line) rate | 1 bit / 150 ms = **6.67 bit/s** |
| Payload rate | 8 data bits / 1.5 s = **5.33 bit/s** (≈ 0.67 bytes/s) |
| Per-message overhead | 0.4 s (preamble + gap) |
| Time for *L* characters | **T = 0.4 + 1.5·L seconds** — e.g. `hi` ≈ 3.4 s |

---

## Hardware

**Transmitter**
- ESP32 dev board (ESP32-WROOM)
- LM386 audio amplifier module
- 8 Ω speaker
- 5 V supply

**Receiver**
- ESP32-WROOM
- INMP441 I2S MEMS microphone (**3.3 V only**)

---

## Pinout (summary)

| Board | Signal | GPIO |
| :--- | :--- | :--- |
| Transmitter (ESP32) | Audio out → LM386 input | **25** |
| Receiver (ESP32-WROOM) | I2S WS (word select) | **15** |
| Receiver (ESP32-WROOM) | I2S BCLK (bit clock) | **14** |
| Receiver (ESP32-WROOM) | I2S DIN (from INMP441 `SD`) | **32** |

Full wiring, module pinout and assembly notes: see **[PINOUT.md](./PINOUT.md)**.

> The receiver firmware is written for the **ESP32-WROOM** (I2S WS = 15, BCLK = 14, DIN = 32). If you build the receiver on an ESP32-C3 SuperMini instead, change the three `I2S_*_PIN` defines at the top of `esp_sfk_rec.ino` to 5 / 4 / 6.

---

## Getting started

1. **Wire the transmitter** — GPIO 25 → coupling capacitor → LM386 input; LM386 → speaker; 5 V and GND common.
2. **Wire the receiver** — INMP441 `WS`/`SCK`/`SD` → GPIO 15/14/32; `L/R` → GND; `VDD` → 3V3; `GND` → GND.
3. **Flash** `audio_sfk_v001.ino` to the transmitter and `esp_sfk_rec.ino` to the receiver (Arduino IDE or PlatformIO).
4. **Open both serial monitors** at **115200 baud**.
5. **Type a message** on the transmitter's serial monitor and press Enter.
6. The receiver prints the decoded text.

---

## Serial output

Transmitter:

```
Ready. Type message and press Enter:
Transmitting: hi
Finished.
```

Receiver:

```
[!] Preamble Detected. Synchronizing Gap...
hi [Sync Fail Bits: 1101101011]
------------------------------------
Reconstructed Message: hi
------------------------------------

Listening for next preamble...
```

> The bracketed `[Sync Fail Bits: …]` is the receiver's **end-of-message detection** — after the last valid byte it meets a frame without valid start/stop bits and closes the message. It is not an error in the received data.

---

## Measured performance

Bench test, moderate background noise, 10 transmissions per distance, message `hi`:

| Distance | Message error rate | SNR |
| :--- | :--- | :--- |
| 1 m | 0 % | 47.1 dB |
| 2 m | 0 % | 42.6 dB |
| 3 m | 10 % | 34.6 dB |
| 4 m | 50 % | 31.3 dB |

Reliable to about **2 m**; degrading at 3 m; unreliable beyond roughly 4–5 m on this hardware.

---

## Limitations

- **No forward error correction and no CRC.** Error detection is the start/stop framing only — a corrupted byte is rejected, not repaired.
- Range is limited to a few metres with this driver chain.
- Low data rate (≈ 5 bit/s) — a deliberate trade of speed for robustness.
- Sensitive to narrowband interference within about **±50 Hz** of any carrier frequency, since the Goertzel detectors are narrowband and centred exactly on those tones.

---

## License

Developed for the IEEE IGNITE internship project, Dept. of ECE, JNN College of Engineering.
