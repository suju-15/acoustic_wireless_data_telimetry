# Connections

Pin assignments, wiring and assembly notes. Every pin below matches the firmware in [`firmware/`](../firmware/).

## Wiring diagram

```
        TRANSMITTER                                   RECEIVER
 ┌──────────────────────┐                     ┌──────────────────────────────┐
 │      ESP32           │                     │        ESP32-WROOM           │
 │                      │                     │                              │
 │  GPIO 25 ────────────┼──┐                  │  GPIO 15 ◄──── WS  ──┐       │
 │                      │  │                  │  GPIO 14 ◄──── SCK ──┤       │
 │  5V ─────────────────┼──┤                  │  GPIO 32 ◄──── SD   ─┤       │
 │  GND ────────────────┼──┤                  │  3V3 ────────── VDD ─┤       │
 │                      │  │                  │  GND ────────── GND ─┤       │
 └──────────────────────┘  │                  └──────────────────────┼───────┘
                           │                                         │
                    ┌──────▼──────┐                           ┌──────▼──────┐
                    │  amplifier  │                           │  INMP441    │
                    └──────┬──────┘                           │  I2S MEMS   │
                           │                                  │  microphone │
                    ┌──────▼──────┐                           └─────────────┘
                    │   speaker   │    ~~~~ acoustic link ~~~~
                    └─────────────┘
```

## Transmitter — ESP32

| Signal | Pin | Connects to | Notes |
|---|---|---|---|
| Audio out | **GPIO 25** | amplifier input | PWM square wave, 2000–3600 Hz. Fit a series DC-blocking capacitor (1–10 µF) between the pin and the amplifier input. |
| Power | **5V** | amplifier V+ | Separate rail for the amplifier; common ground is essential. |
| Ground | **GND** | amplifier GND, speaker return | One common ground for the whole node. |
| Serial | **GPIO 1 / 3** | USB | Monitor at 115200 baud; this is where you type the message. |

A 10 kΩ potentiometer between the coupling capacitor and ground gives a manual volume control. There is **no software amplitude control** — `tone()` always produces a full-swing square wave, so the pot (or the amplifier gain) is the only way to change level.

## Receiver — ESP32-WROOM + INMP441

| ESP32 pin | INMP441 pin | Signal | Direction | Notes |
|---|---|---|---|---|
| **GPIO 15** | `WS` | word select (LRCK) | ESP32 → mic | Frame sync at 22,050 Hz |
| **GPIO 14** | `SCK` / `BCLK` | bit clock | ESP32 → mic | ≈1.41 MHz |
| **GPIO 32** | `SD` | serial data | mic → ESP32 | 24-bit, MSB-aligned |
| **GND** | `L/R` | channel select | — | Tie to GND for the **left** channel |
| **3V3** | `VDD` | power | — | **3.3 V only — never 5 V.** Fit 100 nF across VDD–GND. |
| **GND** | `GND` | ground | — | Common ground |

### INMP441 module pin order (typical breakout)

| Pin | Name | Function |
|---|---|---|
| 1 | `VDD` | 3.3 V supply |
| 2 | `GND` | Ground |
| 3 | `L/R` | Left/right select — GND = left |
| 4 | `WS` | Word select |
| 5 | `SCK` | Bit clock |
| 6 | `SD` | Serial data out |

Check the silkscreen on your own module — pin order varies between breakouts.

## Wiring checklist

**Transmitter**
- [ ] GPIO 25 → coupling capacitor → amplifier input
- [ ] Amplifier V+ → 5 V, GND → common ground
- [ ] Speaker across the amplifier outputs
- [ ] USB connected for power and serial

**Receiver**
- [ ] `WS` → GPIO 15
- [ ] `SCK` → GPIO 14
- [ ] `SD` → GPIO 32
- [ ] `L/R` → GND (left channel)
- [ ] `VDD` → 3V3, `GND` → GND
- [ ] 100 nF across `VDD`–`GND`
- [ ] USB connected for power and serial

## Assembly notes

1. **Decoupling.** Place a 100 nF ceramic capacitor directly across the INMP441 `VDD`–`GND` pins; I2S microphones are sensitive to supply noise.
2. **Keep I2S traces short.** `WS`, `SCK` and `SD` should stay under ~10 cm and be routed together, to avoid clock/data skew.
3. **Separate the amplifier from the microphone.** Acoustic and magnetic feedback from the speaker into the mic degrades the link; keep the driver chain physically away from the receiver.
4. **Do not common the grounds between the two nodes** — they are separate wireless ends.
5. **Using an ESP32-C3 SuperMini as the receiver instead.** Change the three defines at the top of [`receiver.ino`](../firmware/receiver/receiver.ino):

   ```cpp
   #define I2S_WS_PIN   GPIO_NUM_5
   #define I2S_BCLK_PIN GPIO_NUM_4
   #define I2S_DIN_PIN  GPIO_NUM_6
   ```
