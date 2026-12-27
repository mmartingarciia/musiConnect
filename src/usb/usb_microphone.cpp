#include "usb/usb_microphone.h"

#include "bsp/board_api.h"
#include "fsl_device_registers.h"
#include "tusb.h"
#include "usb/usb_ids.h"

namespace {

constexpr size_t kSamplesPerPacket = kSampleRateHz / 1000;
constexpr uint32_t kSourceTimeoutMs = 2;
constexpr uint8_t kUsbPort = 0;  // el KL25Z tiene un solo USB

UsbMicrophone* active_microphone = nullptr;

}  // namespace

void UsbMicrophone::init() {
  active_microphone = this;
  // Menos prioridad que la fuente de audio, para no atrasar ninguna muestra.
  NVIC_SetPriority(USB0_IRQn, 2);

  const tusb_rhport_init_t config = {.role = TUSB_ROLE_DEVICE, .speed = TUSB_SPEED_FULL};
  tusb_init(kUsbPort, &config);
}

void UsbMicrophone::task() {
  tud_task();
  if (streaming_ && !tud_audio_mounted()) {
    setStreaming(false);  // se desconectó con el micrófono abierto
  }
  if (streaming_) {
    sendSamples();
  }
}

void UsbMicrophone::setStreaming(bool enabled) {
  if (enabled == streaming_) {
    return;
  }
  streaming_ = enabled;
  if (enabled) {
    // Reserva inicial de 2 ms para absorber diferencias de ritmo.
    sendSilence();
    sendSilence();
    last_sample_ms_ = tusb_time_millis_api();
    source_.start();
  } else {
    source_.stop();
  }
}

void UsbMicrophone::sendSamples() {
  tu_fifo_t* usb_fifo = tud_audio_get_ep_in_ff();
  const uint32_t now_ms = tusb_time_millis_api();

  Sample samples[kSamplesPerPacket];
  const size_t space = tu_fifo_remaining(usb_fifo) / sizeof(Sample);
  const size_t count = buffer_.pop(samples, space < kSamplesPerPacket ? space : kSamplesPerPacket);
  if (count > 0) {
    tud_audio_write(samples, static_cast<uint16_t>(count * sizeof(Sample)));
    last_sample_ms_ = now_ms;
  } else if (now_ms - last_sample_ms_ >= kSourceTimeoutMs &&
             tu_fifo_count(usb_fifo) < sizeof(samples)) {
    sendSilence();  // la fuente dejó de entregar muestras
  }
}

void UsbMicrophone::sendSilence() {
  static const Sample silence[kSamplesPerPacket] = {};
  tud_audio_write(silence, sizeof(silence));
}

bool tud_audio_set_itf_cb(uint8_t rhport, const tusb_control_request_t* request) {
  (void)rhport;
  if (active_microphone != nullptr && tu_u16_low(request->wIndex) == kAudioStreamingInterface) {
    active_microphone->setStreaming(tu_u16_low(request->wValue) != 0);
  }
  return true;
}
