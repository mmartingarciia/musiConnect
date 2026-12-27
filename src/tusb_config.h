#pragma once

#define CFG_TUSB_OS            OPT_OS_NONE
#define CFG_TUSB_RHPORT0_MODE  (OPT_MODE_DEVICE | OPT_MODE_FULL_SPEED)
#define CFG_TUH_ENABLED        0
#define CFG_TUD_ENDPOINT0_SIZE 64

// Micrófono UAC1. Un paquete por milisegundo: 48 muestras, más una de margen.
#define CFG_TUD_AUDIO                        1
#define CFG_TUD_AUDIO_ENABLE_EP_IN           1
#define CFG_TUD_AUDIO_FUNC_1_EP_IN_SZ_MAX    ((48 + 1) * 2)
#define CFG_TUD_AUDIO_FUNC_1_EP_IN_SW_BUF_SZ (4 * CFG_TUD_AUDIO_FUNC_1_EP_IN_SZ_MAX)
