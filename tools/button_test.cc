// 버튼 테스트: 엣지마다 시각 출력, Ctrl-C 시 채터링 제거 개수 요약

#include <cstdio>
#include <vector>

#include "core/clock.hpp"
#include "core/debouncer.hpp"
#include "core/signal_stop.hpp"
#include "hw/gpio_button.hpp"

int main() {
  InstallStopHandler();
  rt::GpioButton button;
  if (!button.Open()) {
    std::fprintf(stderr, "button: %s\n", button.error().c_str());
    return 1;
  }
  std::printf("GPIO%u ready, level=%d (1 = released). Press the button, "
              "Ctrl-C to stop.\n", rt::pins::kButton, button.Level());

  rt::Debouncer debouncer(30 * rt::kNsPerMs);
  std::vector<rt::Edge> edges;
  unsigned long raw_edges = 0;
  unsigned long presses = 0;
  std::uint64_t press_ns = 0;

  while (!StopRequested()) {
    edges.clear();
    if (!button.Wait(100, &edges)) break;
    for (const rt::Edge& e : edges) {
      ++raw_edges;
      std::uint64_t p = 0;
      const bool is_press = debouncer.Feed(e, &p);
      if (is_press) {
        ++presses;
        press_ns = p;
      }
      std::printf("%-7s t=%llu ns  +%.3f ms since press  %s\n",
                  e.falling ? "FALL" : "RISE",
                  static_cast<unsigned long long>(e.timestamp_ns),
                  static_cast<double>(e.timestamp_ns - press_ns) / 1e6,
                  is_press ? "<- PRESS" : "");
    }
  }
  std::printf("\nraw edges: %lu, presses: %lu, bounce edges dropped: %lu\n",
              raw_edges, presses, debouncer.bounce_count());
  return 0;
}
