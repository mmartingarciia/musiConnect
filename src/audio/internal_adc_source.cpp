#include "audio/internal_adc_source.h"

#include "fsl_adc16.h"
#include "fsl_clock.h"
#include "fsl_device_registers.h"
#include "fsl_port.h"

namespace {

constexpr uint32_t kDmaChannel = 0;
constexpr uint32_t kAdcChannelPte20 = 0;
constexpr uint32_t kTriggerFromPit0 = 4;  // SIM_SOPT7[ADC0TRGSEL]
constexpr uint32_t kDmaSize16Bits = 2;

InternalAdcSource* active_source = nullptr;

}  // namespace

void InternalAdcSource::init() {
  CLOCK_EnableClock(kCLOCK_PortE);
  CLOCK_EnableClock(kCLOCK_Dmamux0);
  CLOCK_EnableClock(kCLOCK_Dma0);
  CLOCK_EnableClock(kCLOCK_Pit0);
  PORT_SetPinMux(PORTE, 20, kPORT_PinDisabledOrAnalog);

  adc16_config_t config;
  ADC16_GetDefaultConfig(&config);
  config.clockSource = kADC16_ClockSourceAlt0;  // reloj de bus, 24 MHz
  config.enableAsynchronousClock = false;
  config.resolution = kADC16_ResolutionSE16Bit;
  config.longSampleMode = kADC16_LongSampleDisabled;

  // La calibración es más precisa con reloj lento y promedio de 32.
  config.clockDivider = kADC16_ClockDivider8;
  ADC16_Init(ADC0, &config);
  ADC16_SetHardwareAverage(ADC0, kADC16_HardwareAverageCount32);
  ADC16_DoAutoCalibration(ADC0);

  // Medición: 12 MHz, el máximo para 16 bits. Con promedio de 4 tarda unos 10 us.
  config.clockDivider = kADC16_ClockDivider2;
  config.enableHighSpeed = true;
  ADC16_Init(ADC0, &config);
  ADC16_SetHardwareAverage(ADC0, kADC16_HardwareAverageCount4);
  ADC16_EnableHardwareTrigger(ADC0, true);
  ADC16_EnableDMA(ADC0, true);
  SIM->SOPT7 = SIM_SOPT7_ADC0ALTTRGEN_MASK | SIM_SOPT7_ADC0TRGSEL(kTriggerFromPit0);

  adc16_channel_config_t channel = {};
  channel.channelNumber = kAdcChannelPte20;
  ADC16_SetChannelConfig(ADC0, 0, &channel);
}

void InternalAdcSource::start() {
  stop();
  buffer_.clear();
  dc_blocker_.reset();
  active_source = this;

  (void)ADC0->R[0];  // descarta una lectura vieja, si quedó alguna
  filling_ = 0;
  armDma();
  DMAMUX0->CHCFG[kDmaChannel] =
      DMAMUX_CHCFG_ENBL_MASK | DMAMUX_CHCFG_SOURCE(kDmaRequestMux0ADC0 & 0xFF);
  NVIC_SetPriority(DMA0_IRQn, 1);  // antes que el USB, que tiene 2
  NVIC_EnableIRQ(DMA0_IRQn);

  PIT->MCR = 0;  // enciende el módulo
  PIT->CHANNEL[0].LDVAL = CLOCK_GetBusClkFreq() / kSampleRateHz - 1;
  PIT->CHANNEL[0].TCTRL = PIT_TCTRL_TEN_MASK;
}

void InternalAdcSource::stop() {
  if (active_source == nullptr) {
    return;
  }
  PIT->CHANNEL[0].TCTRL = 0;
  NVIC_DisableIRQ(DMA0_IRQn);
  DMAMUX0->CHCFG[kDmaChannel] = 0;
  DMA0->DMA[kDmaChannel].DCR = 0;
  DMA0->DMA[kDmaChannel].DSR_BCR = DMA_DSR_BCR_DONE_MASK;
  NVIC_ClearPendingIRQ(DMA0_IRQn);
  active_source = nullptr;
}

void InternalAdcSource::armDma() {
  auto& dma = DMA0->DMA[kDmaChannel];
  dma.DSR_BCR = DMA_DSR_BCR_DONE_MASK;  // limpia el estado del bloque anterior
  dma.SAR = reinterpret_cast<uint32_t>(&ADC0->R[0]);
  dma.DAR = reinterpret_cast<uint32_t>(blocks_[filling_]);
  dma.DSR_BCR = DMA_DSR_BCR_BCR(sizeof(blocks_[0]));
  dma.DCR = DMA_DCR_EINT_MASK | DMA_DCR_ERQ_MASK | DMA_DCR_CS_MASK | DMA_DCR_DINC_MASK |
            DMA_DCR_SSIZE(kDmaSize16Bits) | DMA_DCR_DSIZE(kDmaSize16Bits);
}

void InternalAdcSource::onBlockReady() {
  const uint16_t* ready = blocks_[filling_];
  filling_ ^= 1;
  armDma();  // primero, para no perder la próxima lectura

  uint32_t sum = 0;
  for (uint32_t i = 0; i < kBlockSize; ++i) {
    const uint16_t reading = ready[i];
    sum += reading;
    const Sample sample = output_ == Output::kRawVoltage
                              ? static_cast<Sample>(static_cast<int32_t>(reading) - 32768)
                              : dc_blocker_.process(reading);
    buffer_.push(sample);  // si está lleno, la muestra se descarta
  }
  last_average_ = static_cast<uint16_t>(sum / kBlockSize);
}

extern "C" void DMA0_IRQHandler(void) {
  if (active_source != nullptr) {
    active_source->onBlockReady();
  }
}
