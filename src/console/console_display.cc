#include <cstdio>

#include "console/console_devices.hpp"

namespace rt {

void ConsoleDisplay::WriteRow(int row, const std::string& text) {
  if (row < 0 || row >= kRows) return;
  std::string padded = text.substr(0, kColumns);
  padded.resize(kColumns, ' ');
  rows_[row] = padded;
  Redraw();
}

void ConsoleDisplay::Redraw() {
  const char* red = leds_ != nullptr && leds_->red() ? "\033[41m R \033[0m" : " . ";
  const char* green =
      leds_ != nullptr && leds_->green() ? "\033[42m G \033[0m" : " . ";
  // 16x2 박스를 같은 자리에 다시 그림
  static bool drawn = false;
  if (drawn) std::printf("\033[4A");
  drawn = true;
  std::printf("+----------------+  LED\n");
  std::printf("|%s|  %s\n", rows_[0].c_str(), red);
  std::printf("|%s|  %s\n", rows_[1].c_str(), green);
  std::printf("+----------------+  (space = button, Ctrl-C = quit)\n");
  std::fflush(stdout);
}

}  // namespace rt
