// Lo que la placa le informa a la computadora: un micrófono UAC1 mono.

#include "audio/audio_format.h"
#include "tusb.h"
#include "usb/usb_ids.h"

namespace {

enum StringIndex : uint8_t { kLanguage, kManufacturer, kProduct, kStringCount };

constexpr uint8_t kInputTerminal = 1;
constexpr uint8_t kOutputTerminal = 2;

const tusb_desc_device_t device_descriptor = {
    .bLength = sizeof(tusb_desc_device_t),
    .bDescriptorType = TUSB_DESC_DEVICE,
    .bcdUSB = 0x0200,
    .bDeviceClass = 0,  // la clase la define cada interfaz
    .bDeviceSubClass = 0,
    .bDeviceProtocol = 0,
    .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor = 0x1209,  // identificador de pruebas de pid.codes: no distribuir con este
    .idProduct = 0x0001,
    .bcdDevice = 0x0100,
    .iManufacturer = kManufacturer,
    .iProduct = kProduct,
    .iSerialNumber = 0,
    .bNumConfigurations = 1,
};

constexpr uint16_t kTerminalsLength =
    TUD_AUDIO10_DESC_INPUT_TERM_LEN + TUD_AUDIO10_DESC_OUTPUT_TERM_LEN;

constexpr uint16_t kConfigurationLength =
    TUD_CONFIG_DESC_LEN + TUD_AUDIO10_DESC_STD_AC_LEN + TUD_AUDIO10_DESC_CS_AC_LEN(1) +
    kTerminalsLength + 2 * TUD_AUDIO10_DESC_STD_AS_LEN + TUD_AUDIO10_DESC_CS_AS_INT_LEN +
    TUD_AUDIO10_DESC_TYPE_I_FORMAT_LEN(1) + TUD_AUDIO10_DESC_STD_AS_ISO_EP_LEN +
    TUD_AUDIO10_DESC_CS_AS_ISO_EP_LEN;

const uint8_t configuration_descriptor[] = {
    TUD_CONFIG_DESCRIPTOR(1, kInterfaceCount, 0, kConfigurationLength, 0x00, 100),

    // Control: entrada de micrófono conectada directo a la salida USB.
    // Sin control de volumen: la ganancia es analógica.
    TUD_AUDIO10_DESC_STD_AC(kAudioControlInterface, 0, 0),
    TUD_AUDIO10_DESC_CS_AC(0x0100, kTerminalsLength, kAudioStreamingInterface),
    TUD_AUDIO10_DESC_INPUT_TERM(kInputTerminal, AUDIO_TERM_TYPE_IN_GENERIC_MIC, 0, 1,
                                AUDIO10_CHANNEL_CONFIG_NON_PREDEFINED, 0, 0),
    TUD_AUDIO10_DESC_OUTPUT_TERM(kOutputTerminal, AUDIO_TERM_TYPE_USB_STREAMING, 0,
                                 kInputTerminal, 0),

    // Alternativa 0: micrófono cerrado, no ocupa ancho de banda.
    TUD_AUDIO10_DESC_STD_AS_INT(kAudioStreamingInterface, 0, 0, 0),

    // Alternativa 1: micrófono abierto.
    TUD_AUDIO10_DESC_STD_AS_INT(kAudioStreamingInterface, 1, 1, 0),
    TUD_AUDIO10_DESC_CS_AS_INT(kOutputTerminal, 1, AUDIO10_DATA_FORMAT_TYPE_I_PCM),
    TUD_AUDIO10_DESC_TYPE_I_FORMAT(1, sizeof(Sample), 8 * sizeof(Sample), kSampleRateHz),
    TUD_AUDIO10_DESC_STD_AS_ISO_EP(
        kAudioEndpointIn,
        static_cast<uint8_t>(TUSB_XFER_ISOCHRONOUS) |
            static_cast<uint8_t>(TUSB_ISO_EP_ATT_ASYNCHRONOUS),
        CFG_TUD_AUDIO_FUNC_1_EP_IN_SZ_MAX, 1, 0),
    TUD_AUDIO10_DESC_CS_AS_ISO_EP(0, 0, 0),
};
static_assert(sizeof(configuration_descriptor) == kConfigurationLength);

const char* const strings[kStringCount] = {nullptr, "MusiConnect", "MusiConnect"};

}  // namespace

const uint8_t* tud_descriptor_device_cb(void) {
  return reinterpret_cast<const uint8_t*>(&device_descriptor);
}

const uint8_t* tud_descriptor_configuration_cb(uint8_t index) {
  (void)index;
  return configuration_descriptor;
}

const uint16_t* tud_descriptor_string_cb(uint8_t index, uint16_t language) {
  (void)language;
  constexpr uint8_t kMaxLength = 31;
  static uint16_t response[1 + kMaxLength];

  uint8_t length = 0;
  if (index == kLanguage) {
    response[1] = 0x0409;  // inglés
    length = 1;
  } else if (index < kStringCount) {
    for (const char* text = strings[index]; *text != '\0' && length < kMaxLength; ++text) {
      response[1 + length++] = static_cast<uint8_t>(*text);
    }
  } else {
    return nullptr;
  }
  response[0] = static_cast<uint16_t>((TUSB_DESC_STRING << 8) | (2 * length + 2));
  return response;
}
