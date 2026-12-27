#pragma once

// Fuente de audio que deja sus muestras en un RingBuffer a kSampleRateHz.
class AudioSource {
 public:
  virtual void start() = 0;
  virtual void stop() = 0;

 protected:
  ~AudioSource() = default;
};
