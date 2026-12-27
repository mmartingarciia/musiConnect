#include "audio/internal_adc_source.h"
#include "audio/ring_buffer.h"
#include "bsp/board_api.h"
#include "test/dac_tone.h"
#include "usb/usb_microphone.h"

namespace {

// Tono de prueba en PTE30. Poner en false al conectar el preamp.
constexpr bool kDacToneEnabled = true;

RingBuffer buffer;
InternalAdcSource source(buffer);
UsbMicrophone microphone(buffer, source);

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
    board_led_write(microphone.isStreaming());  // prendido mientras se graba
  }
}
