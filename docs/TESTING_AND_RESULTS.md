# Testing and results

## Test setup

- 10 transmissions per distance point, message `hi`
- Moderate background noise (music playing in the room)
- Distance measured with a tape; transmitter and receiver at the same height, facing each other
- Success = the received text matched the sent text character for character

## Measured performance

| Distance | Trials | Exact decodes | Message error rate | Signal power | Noise power | SNR |
|---|---|---|---|---|---|---|
| 1 m | 10 | 10 | 0 % | 1.300 × 10⁻³ | 2.560 × 10⁻⁸ | 47.1 dB |
| 2 m | 10 | 10 | 0 % | 8.821 × 10⁻⁴ | 4.840 × 10⁻⁸ | 42.6 dB |
| 3 m | 10 | 9 | 10 % | 1.002 × 10⁻³ | 3.481 × 10⁻⁷ | 34.6 dB |
| 4 m | 10 | 5 | 50 % | 4.036 × 10⁻⁴ | 3.025 × 10⁻⁷ | 31.3 dB |

Powers are the squared Goertzel magnitudes; SNR = 10·log₁₀(Pₛ/Pₙ).

![SNR results table](../images/test-snr-results.png)

**Summary:** the link is error-free to 2 m, degrades at 3 m, and fails half the time at 4 m. Beyond about 5 m it is not usable.

## What the numbers show

The SNR falls 15.8 dB from 1 m to 4 m — but **the signal only fell 5.1 dB while the noise rose 10.7 dB**. So two-thirds of the loss came from the noise floor rising, not from the signal weakening. That is consistent with the amplifier being turned up to reach further: its own noise comes up with the signal.

| Step | Δ signal | Δ noise | Δ SNR |
|---|---|---|---|
| 1 → 2 m | −1.68 dB | +2.77 dB | −4.45 dB |
| 2 → 3 m | +0.55 dB | +8.57 dB | −8.02 dB |
| 3 → 4 m | −3.95 dB | −0.61 dB | −3.34 dB |
| **1 → 4 m** | **−5.08 dB** | **+10.72 dB** | **−15.80 dB** |

The practical threshold is about **35 dB** of SNR: 0 % error at 42.6 dB, 50 % at 31.3 dB.

## Effect of noise

**Broadband noise is tolerated.** With music playing throughout the tests, the link still decoded perfectly at short range. Broadband noise spreads its energy across the spectrum, so little of it falls inside any one narrow Goertzel filter.

**Narrowband tones are not.** Testing with a single interfering tone showed the link is unaffected unless the tone falls within about **±50 Hz of a carrier** (2000, 2200, 2600, 3200 or 3600 Hz). Inside that window the message either corrupts or the receiver fails to synchronise. This is expected: the detectors are narrowband and centred exactly on those frequencies, so an in-band tone is indistinguishable from the wanted signal.

## Test logs

Transmitter serial output:

![Transmitter log](../images/test-transmit-log.png)

Receiver serial output for the same message:

![Receiver log](../images/test-receive-log.png)

> The bracketed `[Sync Fail Bits: …]` is the receiver's **end-of-message detection** — after the last valid byte it meets a frame without valid start/stop bits and closes the message. It is not an error in the received data.

Character-set checks — uppercase, digits and symbols all decoded correctly:

| Uppercase A–Z | Digits 0–9 | Symbols |
|---|---|---|
| ![Uppercase](../images/test-receive-uppercase.png) | ![Digits](../images/test-receive-digits.png) | ![Symbols](../images/test-receive-symbols.png) |

## Limitations of this dataset

- **10 trials per point**, so each error-rate step is quantised at 10 %. The 3 m figure rests on a single failed message.
- **No data point at 5 m or beyond** — "unreliable past 5 m" is an observation, not a tabulated result.
- **SNR is measured on the preamble** (2000 Hz), while the data tones run up to 3600 Hz. If the driver rolls off at high frequency, the effective data-tone SNR is lower than reported.
- **The transmitter gain was not held constant** between runs, which is why the signal magnitude is not monotonic (it rises from 2 m to 3 m).
- **No bit-error rate** was measured — only message error rate.
