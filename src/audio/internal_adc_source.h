#pragma once

#include "audio/audio_source.h"
#include "audio/dc_blocker.h"
#include "audio/ring_buffer.h"

// Lee el pin PTE20 con el ADC interno.
// El timer PIT dispara cada conversión y el DMA junta las lecturas en bloques de 1 ms.
// Usa el mismo timer que ToneSource: no pueden estar activas a la vez.
class InternalAdcSource final : public AudioSource {
 public:
  enum class Output {
    kAudio,       // señal centrada en cero
    kRawVoltage,  // lectura sin filtrar, para medir voltajes fijos
  };

  explicit InternalAdcSource(RingBuffer& buffer, Output output = Output::kAudio)
      : buffer_(buffer), output_(output) {}

  // Configura y calibra el ADC. Se llama una vez, antes de start().
  void init();

  void start() override;
  void stop() override;

  // Promedio del último bloque, de 0 (0 V) a 65535 (3,3 V).
  uint16_t lastAverage() const { return last_average_; }

  // La llama la interrupción del DMA al completar un bloque.
  void onBlockReady();

 private:
  static constexpr uint32_t kBlockSize = kSampleRateHz / 1000;

  void armDma();

  RingBuffer& buffer_;
  const Output output_;
  DcBlocker dc_blocker_;
  // El DMA llena un bloque mientras se procesa el otro.
  uint16_t blocks_[2][kBlockSize] = {};
  uint8_t filling_ = 0;
  volatile uint16_t last_average_ = 0;
};
