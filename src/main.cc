#include <cstdio>
#include <cstring>
#include <memory>
#include <random>
#include <string>
#include <vector>

#include "console/console_devices.hpp"
#include "core/clock.hpp"
#include "core/debouncer.hpp"
#include "core/devices.hpp"
#include "core/reaction_machine.hpp"
#include "core/result_log.hpp"
#include "core/signal_stop.hpp"

#ifdef RT_WITH_GPIO
#include "hw/gpio_button.hpp"
#include "hw/gpio_leds.hpp"
#include "hw/lcd1602.hpp"
#endif

namespace {
// 대기 시간 2~5초, 디바운스 30ms
constexpr std::uint64_t kMinWaitMs = 2000;
constexpr std::uint64_t kMaxWaitMs = 5000;
constexpr std::uint64_t kDebounceMs = 30;
constexpr int kPollMs = 2;

struct Devices {
  std::unique_ptr<rt::ButtonSource> button;
  std::unique_ptr<rt::LedPair> leds;
  std::unique_ptr<rt::TextDisplay> display;
};

// PC 시뮬레이션: 스페이스바 = 버튼
bool OpenConsole(Devices* d) {
  std::unique_ptr<rt::ConsoleLeds> leds(new rt::ConsoleLeds());
  d->display.reset(new rt::ConsoleDisplay(leds.get()));
  d->leds = std::move(leds);
  d->button.reset(new rt::ConsoleButton());
  return true;
}

#ifdef RT_WITH_GPIO
// 라즈베리파이: 버튼 GPIO17, LED GPIO23/24, LCD
bool OpenHardware(Devices* d) {
  std::unique_ptr<rt::GpioButton> button(new rt::GpioButton());
  if (!button->Open()) {
    std::fprintf(stderr, "button: %s\n", button->error().c_str());
    return false;
  }
  std::unique_ptr<rt::GpioLeds> leds(new rt::GpioLeds());
  if (!leds->Open()) {
    std::fprintf(stderr, "leds: %s\n", leds->error().c_str());
    return false;
  }
  std::unique_ptr<rt::Lcd1602> lcd(new rt::Lcd1602());
  if (!lcd->Open() || !lcd->Init()) {
    std::fprintf(stderr, "lcd: %s\n", lcd->error().c_str());
    return false;
  }
  d->button = std::move(button);
  d->leds = std::move(leds);
  d->display = std::move(lcd);
  return true;
}
#endif
}

int main(int argc, char** argv) {
  bool simulate = false;
  std::string log_path = "results.csv";
  for (int i = 1; i < argc; ++i) {
    if (std::strcmp(argv[i], "--sim") == 0) {
      simulate = true;
    } else if (std::strcmp(argv[i], "--log") == 0 && i + 1 < argc) {
      log_path = argv[++i];
    } else {
      std::fprintf(stderr, "usage: %s [--sim] [--log results.csv]\n", argv[0]);
      return 2;
    }
  }
#ifndef RT_WITH_GPIO
  simulate = true;
#endif

  if (!InstallStopHandler()) {
    std::perror("signal");
    return 1;
  }

  Devices dev;
  bool opened = false;
#ifdef RT_WITH_GPIO
  if (!simulate) opened = OpenHardware(&dev);
#endif
  if (simulate) opened = OpenConsole(&dev);
  if (!opened) return 1;

  rt::ResultLog log;
  if (!log.Open(log_path)) {
    std::fprintf(stderr, "cannot open log %s\n", log_path.c_str());
    return 1;
  }

  std::mt19937 rng(std::random_device{}());
  std::uniform_int_distribution<std::uint64_t> wait_ms(kMinWaitMs, kMaxWaitMs);
  rt::ReactionMachine machine(rt::ReactionMachine::Config(), [&]() {
    return wait_ms(rng) * rt::kNsPerMs;
  });
  rt::Debouncer debouncer(kDebounceMs * rt::kNsPerMs);

  bool red_on = false;
  bool green_on = false;
  dev.leds->Set(false, false);
  std::vector<rt::Edge> edges;

  // 단일 루프: 버튼 시각은 커널이 기록하므로 늦게 읽어도 측정값은 같음
  while (!StopRequested()) {
    edges.clear();
    if (!dev.button->Wait(kPollMs, &edges)) {
      std::fprintf(stderr, "button read failed\n");
      break;
    }
    for (const rt::Edge& e : edges) {
      std::uint64_t press_ns = 0;
      if (debouncer.Feed(e, &press_ns)) machine.OnPress(press_ns, rt::NowNs());
    }

    const std::uint64_t now = rt::NowNs();
    machine.Tick(now);

    std::uint64_t green_on_ns = 0;
    // 빨강 -> 초록 전환, 이 시각부터 반응시간 측정
    if (machine.SignalDue(now)) {
      green_on_ns = dev.leds->Set(false, true);
      machine.SignalShown(green_on_ns);
      red_on = false;
      green_on = true;
    } else if (machine.red_led() != red_on || machine.green_led() != green_on) {
      red_on = machine.red_led();
      green_on = machine.green_led();
      dev.leds->Set(red_on, green_on);
    }

    // LCD는 LED보다 나중에 갱신
    dev.display->WriteRow(0, machine.Row(0));
    dev.display->WriteRow(1, machine.Row(1));
    if (green_on_ns != 0 && !simulate) {
      std::printf("signal: LCD write finished %.3f ms after the green LED\n",
                  static_cast<double>(rt::NowNs() - green_on_ns) / 1e6);
    }

    rt::ReactionMachine::TrialRecord rec{};
    // 회차가 끝나면 CSV에 기록
    if (machine.TakeRecord(&rec)) {
      log.Append(rec);
      if (!simulate) {
        std::printf("set %d trial %d: %.3f ms (early presses %u)\n",
                    rec.session, rec.trial,
                    static_cast<double>(rec.reaction_ns) / 1e6, rec.false_starts);
        if (rec.trial == rt::ReactionMachine::Config().trials) {
          std::printf("set %d average: %.3f ms\n", rec.session,
                      static_cast<double>(machine.AverageNs()) / 1e6);
        }
      }
    }
  }

  dev.leds->Set(false, false);
  dev.display->WriteRow(0, "STOPPED");
  dev.display->WriteRow(1, "");
  if (!simulate) {
    std::printf("bounce edges dropped: %lu\n", debouncer.bounce_count());
  }
  return 0;
}
