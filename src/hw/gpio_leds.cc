#include "hw/gpio_leds.hpp"

#include "core/clock.hpp"

namespace rt {

GpioLeds::~GpioLeds() {
  // 종료 시 LED 끄기
  if (lines_.request() != nullptr) lines_.SetAll({0, 0});
}

bool GpioLeds::Open(unsigned int red, unsigned int green) {
  return lines_.OpenOutputs({red, green}, "reaction-leds");
}

std::uint64_t GpioLeds::Set(bool red, bool green) {
  if (!lines_.SetAll({red ? 1 : 0, green ? 1 : 0})) return 0;
  // 전환 직후 시각 반환
  return NowNs();
}

}  // namespace rt
