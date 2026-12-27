#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>

#include "audio/audio_format.h"

// Buffer circular para un solo productor (interrupción) y un solo consumidor (main).
class RingBuffer {
 public:
  static constexpr uint32_t kCapacity = 256;  // unos 5,3 ms a 48 kHz

  // Si está lleno descarta la muestra y devuelve false.
  bool push(Sample sample) {
    const uint32_t write = write_.load(std::memory_order_relaxed);
    if (write - read_.load(std::memory_order_acquire) == kCapacity) {
      return false;
    }
    samples_[write & kMask] = sample;
    write_.store(write + 1, std::memory_order_release);
    return true;
  }

  // Copia hasta max_count muestras y devuelve cuántas copió.
  size_t pop(Sample* destination, size_t max_count) {
    const uint32_t read = read_.load(std::memory_order_relaxed);
    const uint32_t available = write_.load(std::memory_order_acquire) - read;
    const size_t count = max_count < available ? max_count : available;
    for (size_t i = 0; i < count; ++i) {
      destination[i] = samples_[(read + i) & kMask];
    }
    read_.store(read + count, std::memory_order_release);
    return count;
  }

  // Solo la llama el consumidor.
  void clear() {
    read_.store(write_.load(std::memory_order_acquire), std::memory_order_release);
  }

 private:
  static constexpr uint32_t kMask = kCapacity - 1;
  static_assert((kCapacity & kMask) == 0, "La capacidad tiene que ser potencia de 2");

  Sample samples_[kCapacity] = {};
  // Crecen sin volver a 0: la resta da la cantidad de muestras guardadas.
  std::atomic<uint32_t> write_{0};
  std::atomic<uint32_t> read_{0};
};
