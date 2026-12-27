#include "test/dac_tone.h"

#include <array>
#include <cstdint>

#include "fsl_clock.h"
#include "fsl_device_registers.h"
#include "fsl_port.h"

namespace {

constexpr uint32_t kDmaChannel = 1;
constexpr uint32_t kFrequencyHz = 440;
constexpr uint32_t kTableSize = 128;
constexpr uint32_t kDmaSize16Bits = 2;
constexpr uint32_t kDmaWrap256Bytes = 5;
constexpr uint32_t kDmaByteCount = 0xFFF00;  // el máximo que es múltiplo de la tabla

// Centrada en 1,65 V con 0,8 V de pico, sobre 12 bits.
constexpr std::array<uint16_t, kTableSize> makeTable() {
  std::array<uint16_t, kTableSize> table{};
  for (uint32_t i = 0; i < kTableSize; ++i) {
    const double angle = 2.0 * 3.14159265358979323846 * i / kTableSize;
    table[i] = static_cast<uint16_t>(2048.5 + 1000.0 * __builtin_sin(angle));
  }
  return table;
}

// El DMA solo puede repetir una tabla alineada a su tamaño.
alignas(256) constexpr std::array<uint16_t, kTableSize> kTable = makeTable();
static_assert(sizeof(kTable) == 256);

void rearmDma() {
  DMA0->DMA[kDmaChannel].DSR_BCR = DMA_DSR_BCR_DONE_MASK;
  DMA0->DMA[kDmaChannel].DSR_BCR = DMA_DSR_BCR_BCR(kDmaByteCount);
}

}  // namespace

void startDacTone() {
  CLOCK_EnableClock(kCLOCK_PortE);
  CLOCK_EnableClock(kCLOCK_Dac0);
  CLOCK_EnableClock(kCLOCK_Dmamux0);
  CLOCK_EnableClock(kCLOCK_Dma0);
  CLOCK_EnableClock(kCLOCK_Tpm1);
  PORT_SetPinMux(PORTE, 30, kPORT_PinDisabledOrAnalog);

  DAC0->C0 = DAC_C0_DACEN_MASK | DAC_C0_DACRFS_MASK;  // referencia: 3,3 V

  rearmDma();
  DMA0->DMA[kDmaChannel].SAR = reinterpret_cast<uint32_t>(kTable.data());
  DMA0->DMA[kDmaChannel].DAR = reinterpret_cast<uint32_t>(&DAC0->DAT[0].DATL);
  DMA0->DMA[kDmaChannel].DCR = DMA_DCR_EINT_MASK | DMA_DCR_ERQ_MASK | DMA_DCR_CS_MASK |
                               DMA_DCR_SINC_MASK | DMA_DCR_SMOD(kDmaWrap256Bytes) |
                               DMA_DCR_SSIZE(kDmaSize16Bits) | DMA_DCR_DSIZE(kDmaSize16Bits);
  DMAMUX0->CHCFG[kDmaChannel] =
      DMAMUX_CHCFG_ENBL_MASK | DMAMUX_CHCFG_SOURCE(kDmaRequestMux0TPM1Overflow & 0xFF);
  NVIC_SetPriority(DMA1_IRQn, 0);  // es muy corta: puede interrumpir a la del ADC
  NVIC_EnableIRQ(DMA1_IRQn);

  // Un valor de la tabla por cada vuelta del timer.
  constexpr uint32_t kStepsPerSecond = kFrequencyHz * kTableSize;
  constexpr uint32_t kTimerClockFromPll = 1;  // sin elegirlo, el timer no cuenta
  CLOCK_SetTpmClock(kTimerClockFromPll);
  const uint32_t timer_clock = CLOCK_GetPllFllSelClkFreq();
  TPM1->SC = 0;
  TPM1->CNT = 0;
  TPM1->MOD = (timer_clock + kStepsPerSecond / 2) / kStepsPerSecond - 1;
  TPM1->SC = TPM_SC_TOF_MASK | TPM_SC_DMA_MASK | TPM_SC_CMOD(1);
}

extern "C" void DMA1_IRQHandler(void) {
  rearmDma();
}
