#include "audio/tone_source.h"

#include "fsl_clock.h"
#include "fsl_device_registers.h"

namespace {
ToneSource* active_source = nullptr;
}

void ToneSource::start() {
  stop();
  buffer_.clear();
  oscillator_.reset();
  active_source = this;

  CLOCK_EnableClock(kCLOCK_Pit0);
  PIT->MCR = 0;  // enciende el módulo
  PIT->CHANNEL[0].LDVAL = CLOCK_GetBusClkFreq() / kSampleRateHz - 1;
  PIT->CHANNEL[0].TFLG = PIT_TFLG_TIF_MASK;
  PIT->CHANNEL[0].TCTRL = PIT_TCTRL_TIE_MASK | PIT_TCTRL_TEN_MASK;
  NVIC_SetPriority(PIT_IRQn, 0);
  NVIC_EnableIRQ(PIT_IRQn);
}

void ToneSource::stop() {
  NVIC_DisableIRQ(PIT_IRQn);
  if (active_source != nullptr) {
    PIT->CHANNEL[0].TCTRL = 0;
    active_source = nullptr;
  }
}

void ToneSource::onTimer() {
  buffer_.push(oscillator_.next());  // si está lleno, la muestra se descarta
}

extern "C" void PIT_IRQHandler(void) {
  PIT->CHANNEL[0].TFLG = PIT_TFLG_TIF_MASK;
  if (active_source != nullptr) {
    active_source->onTimer();
  }
}
