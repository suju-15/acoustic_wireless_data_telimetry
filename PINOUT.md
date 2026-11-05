# Pinout & Wiring — Acoustic Wireless Telemetry System

Complete pin mapping, wiring diagram and assembly notes for the two-node acoustic modem.

All pin numbers below match the firmware in this repository (`audio_sfk_v001.ino`, `esp_sfk_rec.ino`). If you change a pin in the code, update this document too.

---

## 1. System block diagram

```
        TRANSMITTER NODE                              RECEIVER NODE
 ┌──────────────────────┐                    ┌──────────────────────────────┐
 │      ESP32           │                    │        ESP32-WROOM           │
 │                      │                    │                              │
 │  GPIO 25 ────────────┼──┐                 │  GPIO 15 ◄──── WS  ──┐       │
 │                      │  │                 │  GPIO 14 ◄──── SCK ──┤       │
 │  5V ─────────────────┼──┤                 │  GPIO 32 ◄──── SD   ─┤       │
 │  GND ────────────────┼──┤                 │  3V3 ────────── VDD ─┤       │
 │                      │  │                 │  GND ────────── GND ─┤       │
 └──────────────────────┘  │                 └──────────────────────┼───────┘
                           │                                        │
                    ┌──────▼──────┐                          ┌──────▼──────┐
                    │   LM386     │                          │  INMP441    │
                    │  amplifier  │                          │  I2S MEMS   │
                    └──────┬──────┘                          │ microphone  │
                           │                                 └─────────────┘
                    ┌──────▼──────┐
                    │  8 Ω speaker│      ~~~~~~ acoustic channel ~~~~~~
                    └─────────────┘
```

---

## 2. Transmitter node — ESP32 (ESP32-WROOM)

| Signal | ESP32 pin | Connects to | Notes |
| :--- | :--- | :--- | :--- |
| `AUDIO_OUT` | **GPIO 25** | LM386 input (`IN+`) | PWM square-wave tone output, 2000–3600 Hz. Use a series DC-blocking capacitor (1–10 µF) between GPIO 25 and the amplifier input. |
| `VCC_5V` | **5V / VIN** | LM386 `V+` | Separate 5 V rail for the amplifier; a common ground is essential. |
| `GND` | **GND** | LM386 `GND`, speaker return | Single common ground for the whole node. |
| `TXD0` | **GPIO 1** | USB–serial bridge | Serial monitor output at **115200 baud**. |
| `RXD0` | **GPIO 3** | USB–serial bridge | Serial input — type the message here. |

**Optional but recommended:** a 10 kΩ logarithmic potentiometer between the GPIO-25 coupling capacitor and ground, wiper to the LM386 input, gives a manual volume/amplitude control. There is **no software amplitude control** — `tone()` always produces a full-swing square wave, so the pot (or the amplifier gain) is the only way to change level.

---

## 3. Receiver node — ESP32-WROOM + INMP441

| ESP32-WROOM pin | INMP441 pin | Signal | Direction | Notes |
| :--- | :--- | :--- | :--- | :--- |
| **GPIO 15** | `WS` | I2S word select (LRCK) | ESP32 → mic | Frame sync at the 22,050 Hz sample rate. |
| **GPIO 14** | `SCK` / `BCLK` | I2S bit clock | ESP32 → mic | 22,050 × 32 × 2 ≈ 1.41 MHz. |
| **GPIO 32** | `SD` | I2S serial data | mic → ESP32 | 24-bit MSB-aligned sample stream. |
| **GND** | `L/R` | Channel select | — | Tie to **GND** to select the **left** channel (matches `I2S_STD_SLOT_LEFT` in the firmware). |
| **3V3** | `VDD` | Power | — | **3.3 V only — never 5 V.** Fit a 100 nF decoupling capacitor across `VDD`–`GND`. |
| **GND** | `GND` | Ground | — | Common ground. |

### INMP441 module pin order (typical breakout)

| Pin | Name | Function |
| :--- | :--- | :--- |
| 1 | `VDD` | 3.3 V supply |
| 2 | `GND` | Ground |
| 3 | `L/R` | Left/right select — GND = left |
| 4 | `WS` | Word select |
| 5 | `SCK` | Bit clock |
| 6 | `SD` | Serial data out |

> Check the silkscreen on your own module — pin order varies between breakouts.

---

## 4. Wiring checklist

**Transmitter**
- [ ] GPIO 25 → coupling capacitor → LM386 input
- [ ] LM386 `V+` → 5 V, `GND` → common ground
- [ ] Speaker across the LM386 outputs
- [ ] USB connected for power and serial

**Receiver**
- [ ] `WS` → GPIO 15
- [ ] `SCK` → GPIO 14
- [ ] `SD` → GPIO 32
- [ ] `L/R` → GND (left channel)
- [ ] `VDD` → 3V3, `GND` → GND
- [ ] 100 nF across `VDD`–`GND`
- [ ] USB connected for power and serial

---

## 5. Assembly notes

1. **Decoupling.** Place a 100 nF ceramic capacitor directly across the INMP441 `VDD`–`GND` pins; I2S microphones are sensitive to supply noise.
2. **Keep I2S traces short.** `WS`, `SCK` and `SD` should stay under ~10 cm and be routed together, to avoid clock/data skew.
3. **Separate the amplifier from the microphone.** Acoustic and magnetic feedback from the speaker into the mic degrades the link; keep the driver chain physically away from the receiver.
4. **Grounding.** The transmitter and receiver are separate nodes on separate supplies — do not connect their grounds together, or you no longer have a wireless link.
5. **Using an ESP32-C3 SuperMini as the receiver instead.** Change the three defines at the top of `esp_sfk_rec.ino`:
   ```cpp
   #define I2S_WS_PIN   GPIO_NUM_5
   #define I2S_BCLK_PIN GPIO_NUM_4
   #define I2S_DIN_PIN  GPIO_NUM_6
   ```
   (5 / 4 / 6 are the pins used on the ESP32-C3 SuperMini build).

---

*IEEE IGNITE Acoustic Telemetry Project — Dept. of ECE, JNN College of Engineering.*
