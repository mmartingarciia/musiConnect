#include "audio/ring_buffer.h"
#include "audio/tone_source.h"
#include "bsp/board_api.h"
#include "usb/usb_microphone.h"

namespace {
RingBuffer buffer;
ToneSource source(buffer);
UsbMicrophone microphone(buffer, source);
}  // namespace

int main() {
  board_init();
  microphone.init();

  while (true) {
    microphone.task();
    board_led_write(microphone.isStreaming());  // prendido mientras se graba
  }
}
