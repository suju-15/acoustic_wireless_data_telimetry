#include <Arduino.h>
#include <driver/i2s_std.h>

// --- Pin Definitions (Custom Mapping) ---
#define I2S_WS_PIN   GPIO_NUM_15  // Word Select (LRCK)
#define I2S_BCLK_PIN GPIO_NUM_14  // Bit Clock (SCK / BCLK)
#define I2S_DIN_PIN  GPIO_NUM_32  // Data In (SD from microphone)

// --- Acoustic Modem Timing ---
#define SAMPLE_RATE          22050
#define HALF_BIT_DURATION_MS 75  // 75 ms per sub-tone
#define SAMPLES_PER_HALF_BIT ((SAMPLE_RATE * HALF_BIT_DURATION_MS) / 1000) // 1653 samples

// Truncated window (60 ms) to avoid edge transitions
#define EVAL_DURATION_MS     60 
#define SAMPLES_PER_EVAL     ((SAMPLE_RATE * EVAL_DURATION_MS) / 1000) // 1323 samples

// --- Frequencies (Hz) ---
#define PREAMBLE_TONE 2000
#define LOW_TONE_1    2200
#define LOW_TONE_2    3200
#define HIGH_TONE_1   2600
#define HIGH_TONE_2   3600

#define PREAMBLE_MAG_THRESHOLD 0.015f
#define SNR_THRESHOLD          2.0f


// --- Global Static Buffers ---
int32_t raw_i2s_buffer[SAMPLES_PER_HALF_BIT];
float   chunk_buffer[SAMPLES_PER_HALF_BIT];
float   temp_half_1[SAMPLES_PER_HALF_BIT];
float   temp_half_2[SAMPLES_PER_HALF_BIT];

i2s_chan_handle_t rx_handle = NULL;

// --- SNR instrumentation ---
// Tracks the idle noise floor at the preamble frequency and prints S, N, SNR(dB)
// so no external instrument is needed. Set PRINT_IDLE_NOISE 0 to silence the
// periodic [noise] line once you have measured N.
float         g_noise_floor   = 0.0f;
unsigned long g_last_nf_print = 0;
#define PRINT_IDLE_NOISE 0

// --- Floating-Point Goertzel ---
float getToneMagnitude(const float *samples, size_t num_samples, float target_freq) {
  if (num_samples == 0) return 0.0f;

  float omega = (2.0f * M_PI * target_freq) / (float)SAMPLE_RATE;
  float cosine = cosf(omega);
  float sine   = sinf(omega);
  float coeff  = 2.0f * cosine;

  float q0 = 0.0f, q1 = 0.0f, q2 = 0.0f;

  for (size_t i = 0; i < num_samples; i++) {
    q0 = coeff * q1 - q2 + samples[i];
    q2 = q1;
    q1 = q0;
  }

  float real = q1 - q2 * cosine;
  float imag = q2 * sine;

  return (2.0f * sqrtf(real * real + imag * imag)) / (float)num_samples;
}

void setupI2S() {
  i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  i2s_new_channel(&chan_cfg, NULL, &rx_handle);

  i2s_std_config_t std_cfg = {
    .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(SAMPLE_RATE),
    .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO),
    .gpio_cfg = {
      .mclk = I2S_GPIO_UNUSED,
      .bclk = I2S_BCLK_PIN,
      .ws   = I2S_WS_PIN,
      .dout = I2S_GPIO_UNUSED,
      .din  = I2S_DIN_PIN,
      .invert_flags = { .mclk_inv = false, .bclk_inv = false, .ws_inv = false }
    }
  };
  std_cfg.slot_cfg.slot_mask = I2S_STD_SLOT_LEFT;

  i2s_channel_init_std_mode(rx_handle, &std_cfg);
  i2s_channel_enable(rx_handle);
}

bool readAudioChunk(float *out_buffer) {
  size_t bytes_read = 0;
  esp_err_t err = i2s_channel_read(rx_handle, raw_i2s_buffer, sizeof(raw_i2s_buffer), &bytes_read, pdMS_TO_TICKS(100));

  if (err != ESP_OK || bytes_read == 0) return false;

  size_t samples = bytes_read / sizeof(int32_t);
  float sum = 0.0f;

  for (size_t i = 0; i < samples; i++) {
    int32_t raw_sample = raw_i2s_buffer[i] >> 8;
    if (raw_sample & 0x00800000) {
      raw_sample |= 0xFF000000;
    }
    out_buffer[i] = (float)raw_sample / 8388608.0f;
    sum += out_buffer[i];
  }

  float dc_offset = sum / (float)samples;
  for (size_t i = 0; i < samples; i++) {
    out_buffer[i] -= dc_offset;
  }

  return true;
}

// Block until the preamble burst ends (silence gap detected)
bool alignToSilenceGap() {
  unsigned long timeout = millis();
  while (millis() - timeout < 500) { // Max 500ms wait
    if (!readAudioChunk(chunk_buffer)) return false;
    float mag = getToneMagnitude(chunk_buffer, SAMPLES_PER_HALF_BIT, PREAMBLE_TONE);
    // If preamble magnitude drops below threshold, gap is found
    if (mag < PREAMBLE_MAG_THRESHOLD) {
      return true;
    }
  }
  return false;
}

// Decode 1 Bit using truncated sample window centered in sub-tone slot
int decodeBit() {
  if (!readAudioChunk(temp_half_1)) return -1;
  if (!readAudioChunk(temp_half_2)) return -1;

  // Evaluate Goertzel using SAMPLES_PER_EVAL (ignores edge transitions)
  float mag_low_1  = getToneMagnitude(temp_half_1, SAMPLES_PER_EVAL, LOW_TONE_1);
  float mag_low_2  = getToneMagnitude(temp_half_2, SAMPLES_PER_EVAL, LOW_TONE_2);
  float score_zero = mag_low_1 + mag_low_2;

  float mag_high_1 = getToneMagnitude(temp_half_1, SAMPLES_PER_EVAL, HIGH_TONE_1);
  float mag_high_2 = getToneMagnitude(temp_half_2, SAMPLES_PER_EVAL, HIGH_TONE_2);
  float score_one  = mag_high_1 + mag_high_2;

  return (score_one > score_zero) ? 1 : 0;
}

int decodeByte() {
  int frame_bits[10];

  for (int b = 0; b < 10; b++) {
    int bit_val = decodeBit();
    if (bit_val == -1) return -1;
    frame_bits[b] = bit_val;
  }

  // Diagnostic: Print raw frame bits if framing fails
  if (frame_bits[0] != 0 || frame_bits[9] != 1) {
    Serial.print(" [Sync Fail Bits: ");
    for(int i=0; i<10; i++) Serial.print(frame_bits[i]);
    Serial.print("] ");
    return -2;
  }

  uint8_t byte_val = 0;
  for (int i = 0; i < 8; i++) {
    byte_val |= (frame_bits[1 + i] << i);
  }
  return byte_val;
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("\n=============================================");
  Serial.println(" ESP32 WROOM Frame-Synchronized Acoustic Receiver");
  Serial.println("=============================================");

  setupI2S();

  Serial.println("System Ready. Listening for Preamble...");
}

void loop() {
  if (readAudioChunk(chunk_buffer)) {
    float target_mag = getToneMagnitude(chunk_buffer, SAMPLES_PER_HALF_BIT, PREAMBLE_TONE);

    // --- SNR instrumentation: while idle, track the noise floor at this frequency ---
    if (target_mag < PREAMBLE_MAG_THRESHOLD) {
      if (g_noise_floor <= 0.0f) g_noise_floor = target_mag;
      else                       g_noise_floor = 0.98f * g_noise_floor + 0.02f * target_mag;
      if (PRINT_IDLE_NOISE && (millis() - g_last_nf_print > 2000)) {
        g_last_nf_print = millis();
        Serial.printf("[noise] N=%.5f\n", g_noise_floor);
      }
    }

    if (target_mag >= PREAMBLE_MAG_THRESHOLD) {
      // --- SNR instrumentation: report signal, noise floor and SNR in dB ---
      float n_floor = (g_noise_floor > 1e-6f) ? g_noise_floor : 1e-6f;
      float snr_db  = 20.0f * log10f(target_mag / n_floor);
      Serial.printf("[SNR] S=%.5f N=%.5f SNR=%.1f dB\n", target_mag, n_floor, snr_db);

      float noise_left  = getToneMagnitude(chunk_buffer, SAMPLES_PER_HALF_BIT, 1800);
      float noise_right = getToneMagnitude(chunk_buffer, SAMPLES_PER_HALF_BIT, 2400);
      float bg_noise    = ((noise_left + noise_right) / 2.0f) + 1e-6f;

      if ((target_mag / bg_noise) > SNR_THRESHOLD) {
        Serial.println("\n[!] Preamble Detected. Synchronizing Gap...");

        // Wait until preamble burst ends (detects 100ms silence gap)
        if (alignToSilenceGap()) {
          String reconstructed_msg = "";
          bool receiving = true;
          int error_count = 0;

          while (receiving) {
            int decoded_char = decodeByte();

            if (decoded_char >= 0) {
              char c = (char)decoded_char;
              reconstructed_msg += c;
              Serial.print(c);
              error_count = 0;
            } else {
              error_count++;
              if (error_count >= 2 || reconstructed_msg.length() > 0) {
                receiving = false;
                if (reconstructed_msg.length() > 0) {
                  Serial.println("\n------------------------------------");
                  Serial.print("Reconstructed Message: ");
                  Serial.println(reconstructed_msg);
                  Serial.println("------------------------------------\n");
                } else {
                  Serial.println("\n-> [Frame Sync Failure]");
                }
              }
            }
            vTaskDelay(1);
          }
        }
        Serial.println("Listening for next preamble...");
      }
    }
  }

  vTaskDelay(1);
}
