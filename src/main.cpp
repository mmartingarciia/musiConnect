#include "audio/internal_adc_source.h"
#include "audio/ring_buffer.h"
#include "bsp/board_api.h"
#include "test/dac_tone.h"
#include "usb/usb_microphone.h"

namespace {

// Voltímetro para armar el preamp: ver "Armado paso a paso" en el README.
constexpr bool kVoltmeterEnabled = false;

// Tono de prueba en PTE30, para unir con PTE20 sin el preamp.
constexpr bool kDacToneEnabled = false;

static_assert(!(kVoltmeterEnabled && kDacToneEnabled), "Usar una sola prueba por vez");

// La punta divide por 2: 3,6 V en la punta son 1,8 V en el pin, sobre 3,3 V de escala.
constexpr uint16_t kUnsafeReading = 65535 * 18 / 33;
constexpr uint32_t kWarningBlinkMs = 100;

RingBuffer buffer;
InternalAdcSource source(buffer, kVoltmeterEnabled ? InternalAdcSource::Output::kRawVoltage
                                                   : InternalAdcSource::Output::kAudio);
UsbMicrophone microphone(buffer, source);

// Prendido mientras se graba. En modo voltímetro parpadea si la punta pasa los 3,6 V.
bool ledState() {
  if (!microphone.isStreaming()) {
    return false;
  }
  if (kVoltmeterEnabled && source.lastAverage() > kUnsafeReading) {
    return (tusb_time_millis_api() / kWarningBlinkMs) % 2 == 0;
  }
  return true;
}

}  // namespace

int main() {
  board_init();
  source.init();
  if (kDacToneEnabled) {
    startDacTone();
  }
  microphone.init();

  while (true) {
    microphone.task();
    board_led_write(ledState());
  }
}
