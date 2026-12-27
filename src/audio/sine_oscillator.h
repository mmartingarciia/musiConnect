#pragma once

#include <array>
#include <cstdint>

#include "audio/audio_format.h"

namespace sine_table {

constexpr uint32_t kBits = 8;
constexpr uint32_t kSize = 1U << kBits;

constexpr std::array<int16_t, kSize> make() {
  std::array<int16_t, kSize> table{};
  for (uint32_t i = 0; i < kSize; ++i) {
    const double angle = 2.0 * 3.14159265358979323846 * i / kSize;
    table[i] = static_cast<int16_t>(__builtin_sin(angle) * 32767.0);
  }
  return table;
}

// Se calcula al compilar y queda en flash.
inline constexpr std::array<int16_t, kSize> kValues = make();

}  // namespace sine_table

// Senoidal por tabla, con interpolación lineal y sin punto flotante en ejecución.
class SineOscillator {
 public:
  constexpr SineOscillator(uint32_t frequency_hz, Sample amplitude)
      : phase_step_(static_cast<uint32_t>((uint64_t{frequency_hz} << 32) / kSampleRateHz)),
        amplitude_(amplitude) {}

  void reset() { phase_ = 0; }

  Sample next() {
    const uint32_t index = phase_ >> kFractionBits;
    const int32_t fraction = static_cast<int32_t>((phase_ >> (kFractionBits - 15)) & 0x7FFF);
    const int32_t current = sine_table::kValues[index];
    const int32_t following = sine_table::kValues[(index + 1) % sine_table::kSize];
    const int32_t value = current + (following - current) * fraction / 32768;
    phase_ += phase_step_;
    return static_cast<Sample>(value * amplitude_ / 32768);
  }

 private:
  static constexpr uint32_t kFractionBits = 32 - sine_table::kBits;

  uint32_t phase_ = 0;
  uint32_t phase_step_;
  int32_t amplitude_;
};
