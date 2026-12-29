// Beko freezer display panel sniffer (2x 74HC595 driven by the main board)
// Bus (5 V logic, read through 4.7k / 9.4k dividers):
//   blue  = CLOCK  (16 pulses per frame, ~62 kHz)        -> GPIO22
//   grey  = DATA   (sampled on the rising clock edge)    -> GPIO21
//   brown = LATCH  (high while a frame is shifted, ~260 us; frame ends on the falling edge) -> GPIO19
//   green = touch-key return (pulses while Set / Quick is touched) -> GPIO18 (pulse counter)
// ~480 frames/s. Low byte = walking zero (key scan). Only in the frame whose low byte is 0xFE
// the high byte carries the indicator LEDs (active LOW).
#pragma once
#include "driver/gpio.h"
#include "soc/gpio_reg.h"
#include <map>
#include <string>

namespace beko {
static const int RN = 256;
static volatile uint32_t shift = 0;
static volatile uint8_t nbits = 0;
static volatile uint32_t ring[RN];
static volatile uint8_t ring_n[RN];
static volatile uint32_t wi = 0;

static void IRAM_ATTR clk_isr(void *) {
  uint32_t in = REG_READ(GPIO_IN_REG);
  shift = (shift << 1) | ((in >> 21) & 1);
  if (nbits < 255) nbits++;
}
static void IRAM_ATTR latch_isr(void *) {
  uint32_t i = wi % RN;
  ring[i] = shift; ring_n[i] = nbits;
  wi++; nbits = 0; shift = 0;
}

inline void start() {
  gpio_install_isr_service(0);
  gpio_set_intr_type(GPIO_NUM_22, GPIO_INTR_POSEDGE);
  gpio_isr_handler_add(GPIO_NUM_22, clk_isr, nullptr);
  gpio_intr_enable(GPIO_NUM_22);
  gpio_set_intr_type(GPIO_NUM_19, GPIO_INTR_NEGEDGE);
  gpio_isr_handler_add(GPIO_NUM_19, latch_isr, nullptr);
  gpio_intr_enable(GPIO_NUM_19);
}

// LED byte = majority of the last ~0.5 s of LED frames; -1 if not clear
inline int led_byte() {
  std::map<int, int> h; int tot = 0;
  uint32_t end = wi; uint32_t n = end < RN ? end : RN;
  for (uint32_t k = 0; k < n; k++) {
    uint32_t i = (end - 1 - k) % RN;
    if (ring_n[i] != 16 || (ring[i] & 0xFF) != 0xFE) continue;
    h[(ring[i] >> 8) & 0xFF]++; tot++;
  }
  for (auto &p : h) if (tot >= 8 && p.second * 10 >= tot * 8) return p.first;
  return -1;
}

// debug: most frequent frames "bits:hex×count"
inline std::string frames() {
  std::map<uint64_t, int> h;
  uint32_t end = wi; uint32_t n = end < RN ? end : RN;
  for (uint32_t k = 0; k < n; k++) {
    uint32_t i = (end - 1 - k) % RN;
    h[((uint64_t) ring_n[i] << 32) | ring[i]]++;
  }
  std::string out; char buf[32]; int shown = 0;
  while (!h.empty() && shown < 10) {
    auto best = h.begin();
    for (auto it = h.begin(); it != h.end(); ++it) if (it->second > best->second) best = it;
    snprintf(buf, sizeof(buf), "%u:%04X×%d ", (unsigned) (best->first >> 32), (unsigned) (best->first & 0xFFFF), best->second);
    out += buf; h.erase(best); shown++;
  }
  return out;
}
}  // namespace beko
