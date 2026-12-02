#ifndef RT_CORE_SIGNAL_STOP_HPP_
#define RT_CORE_SIGNAL_STOP_HPP_

// 실습 공용 헤더(signal_stop.hpp) 재사용: Ctrl-C 시 플래그만 세우고 정상 종료
#include <csignal>

namespace {
volatile sig_atomic_t g_stop_requested = 0;

void HandleStopSignal(int signal_number) {
  (void)signal_number;
  g_stop_requested = 1;
}
}

inline bool InstallStopHandler() {
  return std::signal(SIGINT, HandleStopSignal) != SIG_ERR &&
         std::signal(SIGTERM, HandleStopSignal) != SIG_ERR &&
         std::signal(SIGHUP, HandleStopSignal) != SIG_ERR;
}

inline bool StopRequested() { return g_stop_requested != 0; }

#endif
