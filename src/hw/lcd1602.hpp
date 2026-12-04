#ifndef RT_HW_LCD1602_HPP_
#define RT_HW_LCD1602_HPP_

#include <cstdint>
#include <string>

#include "core/devices.hpp"
#include "hw/gpio_lines.hpp"

namespace rt {
// 1602 LCD (4비트 모드). R/W는 GND 고정이라 busy flag 대신 고정 대기 시간 사용
class Lcd1602 : public TextDisplay {
 public:
  bool Open();
  bool Init();
  void Clear();
  void SetCursor(int column, int row);
  void Print(const std::string& text);

  void WriteRow(int row, const std::string& text) override;
  const std::string& error() const { return lines_.error(); }

  // 진단용: 모든 대기 시간을 scale배로
  void set_timing_scale(unsigned int scale) { scale_ = scale == 0 ? 1 : scale; }

 private:
  void Delay(unsigned int us) const;
  unsigned int scale_ = 1;
  void WriteNibble(std::uint8_t nibble, bool rs);
  void WriteByte(std::uint8_t value, bool rs);
  void Command(std::uint8_t cmd);

  GpioLines lines_;
  std::string shown_[kRows];
};

void DelayUs(unsigned int us);
}

#endif
