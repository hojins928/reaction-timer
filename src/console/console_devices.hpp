#ifndef RT_CONSOLE_CONSOLE_DEVICES_HPP_
#define RT_CONSOLE_CONSOLE_DEVICES_HPP_

// PC 시뮬레이션: 스페이스바 = 버튼, 터미널에 LED/LCD 표시
// (화면 흐름 확인용, 시간은 실제 측정값 아님)

#include <termios.h>

#include <cstdint>
#include <string>
#include <vector>

#include "core/devices.hpp"

namespace rt {

class ConsoleButton : public ButtonSource {
 public:
  ConsoleButton();
  ~ConsoleButton() override;
  bool Wait(int timeout_ms, std::vector<Edge>* out) override;

 private:
  bool raw_ = false;
  termios saved_{};
};

class ConsoleLeds : public LedPair {
 public:
  std::uint64_t Set(bool red, bool green) override;
  bool red() const { return red_; }
  bool green() const { return green_; }

 private:
  bool red_ = false;
  bool green_ = false;
};

class ConsoleDisplay : public TextDisplay {
 public:
  explicit ConsoleDisplay(const ConsoleLeds* leds) : leds_(leds) {}
  void WriteRow(int row, const std::string& text) override;
  void Redraw();

 private:
  const ConsoleLeds* leds_;
  std::string rows_[kRows];
};

}  // namespace rt

#endif  // RT_CONSOLE_CONSOLE_DEVICES_HPP_
