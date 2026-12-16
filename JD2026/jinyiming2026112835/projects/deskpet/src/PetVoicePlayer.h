#pragma once

// ESP32-C3 + MAX98357A: play 16,000 Hz / PCM 16-bit / mono WAV files from LittleFS.
// A dedicated FreeRTOS task streams audio to the I2S DMA, so OLED updates cannot
// starve the amplifier. The latest touch reaction interrupts the previous sound.
// The original v30 expression engine is unchanged.

#include <Arduino.h>
#include <FS.h>
#include <LittleFS.h>
#include <driver/i2s.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include <string.h>

// Must match RoboEyesManager::takeVoiceMood() categories.
enum PetVoiceMood : uint8_t {
  PET_VOICE_NONE = 0,
  PET_VOICE_HAPPY = 1,
  PET_VOICE_SHY = 2,
  PET_VOICE_ANGRY = 3,
  PET_VOICE_SAD = 4,
  PET_VOICE_CURIOUS = 5,
  PET_VOICE_SLEEPY = 6,
  PET_VOICE_VOMIT = 7,
  PET_VOICE_SNORE = 8,
  PET_VOICE_STOP = 255
};

class PetVoicePlayer {
private:
  static constexpr i2s_port_t PORT = I2S_NUM_0;
  static constexpr uint32_t SAMPLE_RATE = 16000;
  static constexpr float VOLUME = 0.15f;  // 0.0~1.0. 0.15f = gentle default.
  static constexpr size_t MONO_BYTES = 512;  // 256 mono samples = 16 ms
  static constexpr size_t WAV_HEADER_LIMIT = 32;

  QueueHandle_t moodQueue_ = nullptr;
  TaskHandle_t taskHandle_ = nullptr;
  bool ready_ = false;
  uint8_t lastVariant_[9] = {0};
  uint8_t mono_[MONO_BYTES];
  int16_t stereo_[MONO_BYTES]; // 256 stereo frames, 1024 bytes

  static uint16_t le16(const uint8_t *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
  }
  static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
  }

  static uint8_t variantCount(uint8_t mood) {
    // C++11 compatible; avoid the out-of-class definition required by static arrays.
    switch (mood) {
      case PET_VOICE_HAPPY:   return 5;
      case PET_VOICE_SHY:     return 2;
      case PET_VOICE_ANGRY:   return 2;
      case PET_VOICE_SAD:     return 2;
      case PET_VOICE_CURIOUS: return 3;
      case PET_VOICE_SLEEPY:  return 1;
      case PET_VOICE_VOMIT:   return 1;
      case PET_VOICE_SNORE:   return 1;
      default: return 0;
    }
  }
  static const char* filename(uint8_t mood, uint8_t variant) {
    static const char* const names[9][5] = {
      {nullptr, nullptr, nullptr, nullptr, nullptr},
      {"/happy_1.wav", "/happy_2.wav", "/happy_3.wav", "/happy_4.wav", "/happy_5.wav"}, // happy
      {"/shy_1.wav", "/shy_2.wav", nullptr, nullptr, nullptr}, // shy
      {"/angry_1.wav", "/angry_2.wav", nullptr, nullptr, nullptr}, // angry
      {"/sad_1.wav", "/sad_2.wav", nullptr, nullptr, nullptr}, // sad
      {"/curious_1.wav", "/curious_2.wav", "/curious_3.wav", nullptr, nullptr}, // curious
      {"/sleepy_1.wav", nullptr, nullptr, nullptr, nullptr}, // sleepy
      {"/vomit_1.wav", nullptr, nullptr, nullptr, nullptr}, // vomit
      {"/snore_1.wav", nullptr, nullptr, nullptr, nullptr}, // snore
    };
    if (mood < PET_VOICE_HAPPY || mood > PET_VOICE_SNORE || variant >= variantCount(mood))
      return nullptr;
    return names[mood][variant];
  }

  // Find the 'data' chunk, don't assume the WAV header is exactly 44 bytes.
  // This accepts only uncompressed PCM, mono, 16 bit, 16000 Hz.
  bool openWav(const char *path, File &file, uint32_t &bytesLeft) {
    file = LittleFS.open(path, "r");
    if (!file) {
      Serial.printf("[VOICE] Missing %s; run Upload Filesystem Image\n", path);
      return false;
    }
    const size_t fileSize = file.size();
    uint8_t riff[12];
    if (fileSize < sizeof(riff) || file.read(riff, sizeof(riff)) != sizeof(riff) ||
        memcmp(riff, "RIFF", 4) != 0 || memcmp(riff + 8, "WAVE", 4) != 0) {
      Serial.printf("[VOICE] Not a RIFF/WAVE file: %s\n", path);
      file.close();
      return false;
    }
    bool fmtOK = false;
    for (size_t part = 0; part < WAV_HEADER_LIMIT; ++part) {
      if (file.position() > fileSize || fileSize - file.position() < 8) break;
      uint8_t chunk[8];
      if (file.read(chunk, sizeof(chunk)) != sizeof(chunk)) break;
      const uint32_t chunkSize = le32(chunk + 4);
      const size_t bodyPos = file.position();
      if (bodyPos > fileSize || chunkSize > fileSize - bodyPos) break;

      if (memcmp(chunk, "fmt ", 4) == 0) {
        if (chunkSize < 16) break;
        uint8_t fmt[16];
        if (file.read(fmt, sizeof(fmt)) != sizeof(fmt)) break;
        const uint16_t encoding = le16(fmt);
        const uint16_t channels = le16(fmt + 2);
        const uint32_t rate = le32(fmt + 4);
        const uint16_t blockAlign = le16(fmt + 12);
        const uint16_t bitDepth = le16(fmt + 14);
        fmtOK = (encoding == 1 && channels == 1 && rate == SAMPLE_RATE &&
                 bitDepth == 16 && blockAlign == 2);
        if (!fmtOK) {
          Serial.printf("[VOICE] WAV format wrong: %s (need PCM16 / mono / 16000Hz)\n", path);
          file.close();
          return false;
        }
      }
      else if (memcmp(chunk, "data", 4) == 0) {
        if (!fmtOK) {
          Serial.printf("[VOICE] WAV 'fmt ' chunk missing before data: %s\n", path);
          file.close();
          return false;
        }
        bytesLeft = chunkSize & ~1UL; // always consume whole 16-bit samples
        return bytesLeft > 0;
      }

      // WAV chunks can include LIST/JUNK/extra fmt bytes, with 1 byte of padding
      // after odd-length chunks. The parser must skip them properly.
      const size_t next = bodyPos + (size_t)chunkSize + (chunkSize & 1u);
      if (next > fileSize || !file.seek(next, SeekSet)) break;
    }
    Serial.printf("[VOICE] WAV header/data invalid: %s\n", path);
    file.close();
    return false;
  }

  static void taskEntry(void *arg) {
    static_cast<PetVoicePlayer*>(arg)->audioTask();
  }

  void audioTask() {
    File file;
    uint32_t bytesLeft = 0;

    for (;;) {
      uint8_t mood = 0;
      // When idle, sleep until a mood arrives. While playing, poll without delay
      // so a new reaction can immediately replace the current sound.
      if (xQueueReceive(moodQueue_, &mood, file ? 0 : portMAX_DELAY) == pdTRUE) {
        if (file) file.close();
        bytesLeft = 0;
        i2s_zero_dma_buffer(PORT); // remove any remaining sound of prior emotion
        if (mood >= PET_VOICE_HAPPY && mood <= PET_VOICE_SNORE) {
          const uint8_t count = variantCount(mood);
          // Avoid repeating the same sound twice, even when a mood has only 1-2 clips.
          uint8_t v = (uint8_t)random(0, count);
          if (count > 1 && lastVariant_[mood] == v + 1)
            v = (v + 1 + (uint8_t)random(0, count - 1)) % count;
          lastVariant_[mood] = v + 1;
          const char *path = filename(mood, v);
          if (path && openWav(path, file, bytesLeft)) {
            Serial.printf("[VOICE] Playing %s (%lu PCM bytes)\n", path,
                          (unsigned long)bytesLeft);
          }
        }
      }
      if (!file) continue;
      if (bytesLeft < 2) {
        file.close();
        continue;
      }

      const size_t want = bytesLeft < sizeof(mono_) ? bytesLeft : sizeof(mono_);
      size_t got = file.read(mono_, want);
      got &= ~(size_t)1; // whole 16-bit mono frames
      if (got == 0) {
        file.close();
        continue;
      }
      bytesLeft -= (uint32_t)got;

      const size_t frames = got / 2;
      for (size_t i = 0; i < frames; ++i) {
        const int16_t original = (int16_t)le16(&mono_[i * 2]);
        const int16_t sample = (int16_t)((int32_t)original * VOLUME);
        stereo_[2 * i]     = sample;
        stereo_[2 * i + 1] = sample;
      }

      size_t sent = 0;
      const size_t total = frames * 2u * sizeof(int16_t);
      while (sent < total) {
        uint8_t newerMood;
        if (xQueuePeek(moodQueue_, &newerMood, 0) == pdTRUE) break;
        size_t written = 0;
        const esp_err_t err = i2s_write(
            PORT, reinterpret_cast<const uint8_t*>(stereo_) + sent,
            total - sent, &written, pdMS_TO_TICKS(20));
        if (err != ESP_OK) {
          Serial.printf("[VOICE] i2s_write failed: %d\n", (int)err);
          file.close();
          break;
        }
        sent += written;
        // i2s_write may return 0 on a busy DMA: retry on next scheduler tick.
        if (written == 0) vTaskDelay(pdMS_TO_TICKS(1));
      }
      if (file && bytesLeft < 2) file.close();
    }
  }

public:
  bool begin() {
    if (!LittleFS.begin(false)) {
      Serial.println("[VOICE] LittleFS mount failed. Use Upload Filesystem Image.");
      return false;
    }

    i2s_config_t config = {};
    config.mode = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_TX);
    config.sample_rate = SAMPLE_RATE;
    config.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
    config.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
    config.communication_format = I2S_COMM_FORMAT_STAND_I2S;
    config.intr_alloc_flags = 0;
    config.dma_buf_count = 8;
    config.dma_buf_len = 256;
    config.use_apll = false;
    config.tx_desc_auto_clear = true;
    config.fixed_mclk = 0;

    esp_err_t err = i2s_driver_install(PORT, &config, 0, nullptr);
    if (err != ESP_OK) {
      Serial.printf("[VOICE] i2s_driver_install failed: %d\n", (int)err);
      return false;
    }

    i2s_pin_config_t pins = {};
    pins.mck_io_num = I2S_PIN_NO_CHANGE;
    pins.bck_io_num = 0;   // BCLK
    pins.ws_io_num = 1;    // LRC / WS
    pins.data_out_num = 3; // DIN
    pins.data_in_num = I2S_PIN_NO_CHANGE;
    err = i2s_set_pin(PORT, &pins);
    if (err != ESP_OK) {
      Serial.printf("[VOICE] i2s_set_pin failed: %d\n", (int)err);
      i2s_driver_uninstall(PORT);
      return false;
    }

    i2s_zero_dma_buffer(PORT);
    moodQueue_ = xQueueCreate(1, sizeof(uint8_t));
    if (!moodQueue_) {
      Serial.println("[VOICE] Cannot create audio queue");
      i2s_driver_uninstall(PORT);
      return false;
    }
    if (xTaskCreate(taskEntry, "pet_audio", 4096, this, 2, &taskHandle_) != pdPASS) {
      Serial.println("[VOICE] Cannot create audio task");
      vQueueDelete(moodQueue_);
      moodQueue_ = nullptr;
      i2s_driver_uninstall(PORT);
      return false;
    }
    ready_ = true;
    Serial.println("[VOICE] Ready: user provided emotional WAV, 16kHz PCM16 mono, volume 0.15");
    return true;
  }

  void playMood(uint8_t mood) {
    if (ready_ && ((mood >= PET_VOICE_HAPPY && mood <= PET_VOICE_SNORE) ||
                   mood == PET_VOICE_STOP)) {
      // One-element queue: keep only the newest emotional response.
      xQueueOverwrite(moodQueue_, &mood);
    }
  }
};
