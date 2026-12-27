#pragma once

#include "audio/audio_source.h"
#include "audio/ring_buffer.h"

// Pasa las muestras del RingBuffer a la computadora por USB.
// Arranca la fuente cuando la computadora abre el micrófono y la detiene al cerrarlo.
class UsbMicrophone {
 public:
  UsbMicrophone(RingBuffer& buffer, AudioSource& source) : buffer_(buffer), source_(source) {}

  void init();

  // Se llama continuamente desde el bucle principal.
  void task();

  bool isStreaming() const { return streaming_; }

  // La llama TinyUSB cuando la computadora abre o cierra el micrófono.
  void setStreaming(bool enabled);

 private:
  void sendSamples();
  void sendSilence();

  RingBuffer& buffer_;
  AudioSource& source_;
  bool streaming_ = false;
  uint32_t last_sample_ms_ = 0;
};
