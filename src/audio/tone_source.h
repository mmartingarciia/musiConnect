#pragma once

#include "audio/audio_source.h"
#include "audio/ring_buffer.h"
#include "audio/sine_oscillator.h"

// Tono de prueba: el timer PIT interrumpe una vez por muestra.
class ToneSource final : public AudioSource {
 public:
  explicit ToneSource(RingBuffer& buffer) : buffer_(buffer) {}

  void start() override;
  void stop() override;

  // La llama la interrupción del PIT.
  void onTimer();

 private:
  static constexpr uint32_t kFrequencyHz = 440;
  static constexpr Sample kAmplitude = 8192;  // un cuarto del máximo (-12 dBFS)

  RingBuffer& buffer_;
  SineOscillator oscillator_{kFrequencyHz, kAmplitude};
};
