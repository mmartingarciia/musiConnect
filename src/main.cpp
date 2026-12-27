#include "audio/ring_buffer.h"
#include "audio/tone_source.h"
#include "bsp/board_api.h"

namespace {
RingBuffer buffer;
ToneSource tone(buffer);
}  // namespace

// Prueba sin USB: el LED cambia cada 24000 muestras, medio segundo a 48 kHz.
int main() {
  board_init();
  tone.start();

  constexpr size_t kSamplesPerToggle = kSampleRateHz / 2;
  size_t received = 0;
  bool led_on = false;

  while (true) {
    Sample samples[48];
    received += buffer.pop(samples, 48);
    if (received >= kSamplesPerToggle) {
      received -= kSamplesPerToggle;
      led_on = !led_on;
      board_led_write(led_on);
    }
  }
}
