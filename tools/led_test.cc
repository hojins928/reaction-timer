// LED 테스트: 빨강 1초 -> 초록 1초 x3, 전환 시간(us) 출력

#include <unistd.h>

#include <cstdio>

#include "core/clock.hpp"
#include "core/signal_stop.hpp"
#include "hw/gpio_leds.hpp"

int main() {
  InstallStopHandler();
  rt::GpioLeds leds;
  if (!leds.Open()) {
    std::fprintf(stderr, "leds: %s\n", leds.error().c_str());
    return 1;
  }
  for (int i = 1; i <= 3 && !StopRequested(); ++i) {
    leds.Set(true, false);
    std::printf("[%d] red\n", i);
    sleep(1);
    const std::uint64_t before = rt::NowNs();
    const std::uint64_t after = leds.Set(false, true);
    std::printf("[%d] green  (switch call took %.1f us)\n", i,
                static_cast<double>(after - before) / 1e3);
    sleep(1);
    leds.Set(false, false);
    usleep(300000);
  }
  leds.Set(false, false);
  return 0;
}
