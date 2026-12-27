#pragma once

#include <cstdint>

// Formato de la fase 1: mono, 16 bits, 48 kHz.
using Sample = int16_t;
constexpr uint32_t kSampleRateHz = 48000;
