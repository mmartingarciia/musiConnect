#pragma once

#include <cstdint>

#include "audio/audio_format.h"

// Centra en cero la lectura del ADC: sigue el nivel medio y lo resta.
// Equivale a un pasa-altos de unos 3,7 Hz, por debajo de cualquier instrumento.
class DcBlocker {
 public:
  void reset() { primed_ = false; }

  Sample process(uint16_t reading) {
    const int32_t scaled = static_cast<int32_t>(reading) << kShift;
    if (!primed_) {
      average_ = scaled;  // evita un golpe al arrancar
      primed_ = true;
    }
    average_ += (scaled - average_) >> kShift;
    return saturate(reading - (average_ >> kShift));
  }

 private:
  static constexpr int kShift = 11;

  static Sample saturate(int32_t value) {
    if (value > INT16_MAX) return INT16_MAX;
    if (value < INT16_MIN) return INT16_MIN;
    return static_cast<Sample>(value);
  }

  int32_t average_ = 0;  // nivel medio multiplicado por 2^kShift
  bool primed_ = false;
};
