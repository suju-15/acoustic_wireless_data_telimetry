# How it works

The link sends one byte at a time as a sequence of audio tones.

## 1. The message on the air

```
┌──────────────────┬───────────────┬──────────────┬───────────────────────────┐
│ 2000 Hz preamble │  silence gap  │  start bit   │ 8 data bits │  stop bit  │
│     300 ms       │     100 ms    │   150 ms     │  8 × 150 ms │   150 ms   │
└──────────────────┴───────────────┴──────────────┴───────────────────────────┘
        └── receiver hunts for this ──┘         └── repeated for every byte ──┘
```

## 2. Modulation — two tones per bit

Each bit is sent as **two tones in sequence**, 75 ms each:

| Bit | First tone | Second tone |
|---|---|---|
| `0` | 2200 Hz | 3200 Hz |
| `1` | 2600 Hz | 3600 Hz |

Two tones per bit gives **frequency diversity**: the receiver adds the strength of both tones before deciding, so if one is weakened by the speaker's response or a room reflection, the other still carries the decision.

The cost is time — 150 ms per bit instead of 75 ms.

## 3. Framing

Each byte is sent the way a serial port sends a character:

| Bit | Value | Purpose |
|---|---|---|
| start | 0 | marks the beginning of a byte |
| data × 8 | message bits, least-significant first | the character itself |
| stop | 1 | marks the end of a byte |

That is 10 bits per byte, so 2 of every 10 bits are framing — a 25 % overhead.

## 4. Reception

1. **Find the preamble.** The receiver measures energy at 2000 Hz. When it rises above a threshold, and passes a signal-to-noise check against two probe frequencies (1800 and 2400 Hz), it accepts that a message is starting.
2. **Find the gap.** It keeps listening until the 2000 Hz energy falls — that silence is the gap, and it marks where data begins.
3. **Decode each bit.** For each bit it reads two 75 ms windows and measures four tones with the **Goertzel algorithm** — a single-frequency DFT that costs about one multiply-add per sample. It compares:
   - `score 0` = strength at 2200 Hz + strength at 3200 Hz
   - `score 1` = strength at 2600 Hz + strength at 3600 Hz

   The larger score is the bit. No phase tracking is needed, which is why the link survives reverberation.
4. **Check the frame.** A byte is accepted only if its first bit is 0 and its tenth bit is 1.
5. **End of message.** When a frame fails that check, the receiver decides the message is over and prints what it has.

## 5. Why FSK and not something faster

| Scheme | Needs phase? | Needs a linear amplifier? | Speed |
|---|---|---|---|
| **FSK** (used) | No | No | Slow but robust |
| PSK / QAM | Yes | Yes | Fast, needs an equaliser |
| OFDM | Yes | Yes | Fastest, needs an FFT receiver |

A room smears a sound for hundreds of milliseconds, which destroys phase. Coherent schemes therefore need channel equalisation — real DSP. FSK never looks at phase, so it needs none. That is the whole trade: **low speed in exchange for not needing an equaliser.**

## 6. Data rate

| | |
|---|---|
| One bit | 150 ms |
| One byte | 10 bits × 150 ms = 1.5 s |
| Raw rate | 6.67 bit/s |
| Payload rate | 8 data bits ÷ 1.5 s = **5.33 bit/s** |
| Preamble overhead | 0.4 s per message |
| Time for *L* characters | **T = 0.4 + 1.5·L seconds** |

So `hi` takes about 3.4 s and a 20-character message about 30 s. Short messages are dominated by the preamble.

## 7. What is not implemented

- **No checksum and no error correction.** Corruption is caught only by the start/stop bits. A truncated message is printed exactly like a complete one.
- **No resynchronisation inside a message**, so timing error accumulates over long messages.
- **One-way only** — no acknowledgement, no retransmission.
