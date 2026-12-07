#ifndef RT_HW_GPIO_BUTTON_HPP_
#define RT_HW_GPIO_BUTTON_HPP_

#include <string>
#include <vector>

#include "core/devices.hpp"
#include "hw/gpio_lines.hpp"

namespace rt {

// 버튼 입력 (커널 엣지 이벤트, 눌린 시각은 커널 타임스탬프 사용)
class GpioButton : public ButtonSource {
 public:
  ~GpioButton() override;
  bool Open(unsigned int offset = pins::kButton);
  bool Wait(int timeout_ms, std::vector<Edge>* out) override;
  // 현재 상태: 0 눌림, 1 뗌, -1 오류
  int Level() const;
  const std::string& error() const { return lines_.error(); }

 private:
  GpioLines lines_;
  unsigned int offset_ = pins::kButton;
  gpiod_edge_event_buffer* buffer_ = nullptr;
};

}  // namespace rt

#endif  // RT_HW_GPIO_BUTTON_HPP_
