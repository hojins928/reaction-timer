#include <unistd.h>

#include <cstdio>
#include <cstring>

#include "core/clock.hpp"
#include "core/signal_stop.hpp"
#include "hw/gpio_lines.hpp"
#include "hw/lcd1602.hpp"

namespace {
// 배선 점검: RS, E, D4~D7을 하나씩 3초간 High
int PinWalk() {
  struct Signal {
    const char* name;
    unsigned int gpio;
    int lcd_pin;
  };
  const Signal signals[] = {
      {"RS", rt::pins::kLcdRs, 4},  {"E", rt::pins::kLcdE, 6},
      {"D4", rt::pins::kLcdD4, 11}, {"D5", rt::pins::kLcdD5, 12},
      {"D6", rt::pins::kLcdD6, 13}, {"D7", rt::pins::kLcdD7, 14}};
  rt::GpioLines lines;
  std::vector<unsigned int> offsets;
  for (const Signal& s : signals) offsets.push_back(s.gpio);
  if (!lines.OpenOutputs(offsets, "lcd-pin-walk")) {
    std::fprintf(stderr, "gpio: %s\n", lines.error().c_str());
    return 1;
  }
  for (int round = 0; round < 2 && !StopRequested(); ++round) {
    for (const Signal& s : signals) {
      if (StopRequested()) break;
      std::vector<int> v(offsets.size(), 0);
      for (std::size_t i = 0; i < offsets.size(); ++i) {
        v[i] = offsets[i] == s.gpio ? 1 : 0;
      }
      lines.SetAll(v);
      std::printf("HIGH now: %-2s  (GPIO%-2u -> LCD pin %d)\n", s.name, s.gpio,
                  s.lcd_pin);
      std::fflush(stdout);
      sleep(3);
    }
  }
  lines.SetAll(std::vector<int>(offsets.size(), 0));
  return 0;
}
}

int main(int argc, char** argv) {
  InstallStopHandler();
  unsigned int scale = 1;
  if (argc > 1 && std::strcmp(argv[1], "--pins") == 0) return PinWalk();
  // --slow: 대기 시간 100배 (타이밍 문제 확인용)
  if (argc > 1 && std::strcmp(argv[1], "--slow") == 0) scale = 100;

  rt::Lcd1602 lcd;
  lcd.set_timing_scale(scale);
  if (!lcd.Open() || !lcd.Init()) {
    std::fprintf(stderr, "lcd: %s\n", lcd.error().c_str());
    return 1;
  }
  lcd.WriteRow(0, "LCD TEST 1602A");
  lcd.WriteRow(1, "4-BIT MODE OK");
  std::printf("Two lines written (timing x%u). If nothing is visible, adjust "
              "the V0 (contrast) resistor.\n", scale);
  sleep(2);

  for (int i = 0; i <= 10 && !StopRequested(); ++i) {
    char text[17];
    std::snprintf(text, sizeof(text), "COUNT %d", i);
    const std::uint64_t t0 = rt::NowNs();
    lcd.WriteRow(1, text);
    std::printf("row write %-8s %.3f ms\n", text,
                static_cast<double>(rt::NowNs() - t0) / 1e6);
    usleep(500000);
  }
  lcd.WriteRow(0, "LCD TEST DONE");
  lcd.WriteRow(1, "");
  return 0;
}
