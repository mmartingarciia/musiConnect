#include "bsp/board_api.h"

namespace {
constexpr uint32_t kBlinkIntervalMs = 500;
}

int main() {
  board_init();

  uint32_t last_toggle_ms = 0;
  bool led_on = false;

  while (true) {
    const uint32_t now_ms = tusb_time_millis_api();
    if (now_ms - last_toggle_ms >= kBlinkIntervalMs) {
      last_toggle_ms = now_ms;
      led_on = !led_on;
      board_led_write(led_on);
    }
  }
}
