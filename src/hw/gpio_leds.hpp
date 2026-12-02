#ifndef RT_HW_GPIO_LEDS_HPP_
#define RT_HW_GPIO_LEDS_HPP_

#include <cstdint>
#include <string>

#include "core/devices.hpp"
#include "hw/gpio_lines.hpp"

namespace rt {

// 빨강/초록 LED를 한 번에 전환 (전환 시각 = 측정 시작)
class GpioLeds : public LedPair {
 public:
  ~GpioLeds() override;
  bool Open(unsigned int red = pins::kLedRed,
            unsigned int green = pins::kLedGreen);
  std::uint64_t Set(bool red, bool green) override;
  const std::string& error() const { return lines_.error(); }

 private:
  GpioLines lines_;
};

}  // namespace rt

#endif  // RT_HW_GPIO_LEDS_HPP_
