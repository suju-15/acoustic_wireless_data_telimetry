// ESP32 Acoustic Transmitter (Shifted Frequencies)
// used with lm386 amplifier 
#include <Arduino.h>

#define AUDIO_OUT_PIN 25     // GPIO 25
#define BIT_DURATION_MS 150  // 150ms per bit

// Optimized High-Band Frequencies
const int LOW_TONE_1    = 2200;
const int LOW_TONE_2    = 3200;
const int HIGH_TONE_1   = 2600;
const int HIGH_TONE_2   = 3600;
const int PREAMBLE_TONE = 2000;

void playTone(int freq, int durationMs) {
  if (freq > 0) {
    tone(AUDIO_OUT_PIN, freq);
  } else {
    noTone(AUDIO_OUT_PIN);
  }
  delay(durationMs);
}

void transmitBit(bool bitValue) {
  if (bitValue) {
    // High Bit (1): 2600 Hz then 3600 Hz
    playTone(HIGH_TONE_1, BIT_DURATION_MS / 2);
    playTone(HIGH_TONE_2, BIT_DURATION_MS / 2);
  } else {
    // Low Bit (0): 2200 Hz then 3200 Hz
    playTone(LOW_TONE_1, BIT_DURATION_MS / 2);
    playTone(LOW_TONE_2, BIT_DURATION_MS / 2);
  }
}

void transmitByte(uint8_t byteData) {
  transmitBit(0); // Start Bit (0)

  for (int i = 0; i < 8; i++) {
    bool bitVal = (byteData >> i) & 0x01;
    transmitBit(bitVal);
  }

  transmitBit(1); // Stop Bit (1)
}

void transmitMessage(String msg) {
  Serial.print("Transmitting: ");
  Serial.println(msg);

  // 2000 Hz Preamble Burst
  playTone(PREAMBLE_TONE, 300);
  playTone(0, 100);

  for (unsigned int i = 0; i < msg.length(); i++) {
    transmitByte((uint8_t)msg[i]);
  }

  noTone(AUDIO_OUT_PIN);
  Serial.println("Finished.");
}

void setup() {
  Serial.begin(115200);
  pinMode(AUDIO_OUT_PIN, OUTPUT);
  Serial.println("Ready. Type message and press Enter:");
}

void loop() {
  if (Serial.available() > 0) {
    String inputStr = Serial.readStringUntil('\n');
    inputStr.trim();
    if (inputStr.length() > 0) {
      transmitMessage(inputStr);
    }
  }
}
