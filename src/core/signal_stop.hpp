#ifndef RT_CORE_SIGNAL_STOP_HPP_
#define RT_CORE_SIGNAL_STOP_HPP_

// Taken from the lab common header (mep/common/signal_stop.hpp).
// Ctrl-C (SIGINT), SIGTERM and SIGHUP only set a flag, so the main loop can
// leave normally and release the GPIO lines and turn the LEDs off.

#include <csignal>

namespace {  // NOLINT
volatile sig_atomic_t g_stop_requested = 0;

void HandleStopSignal(int signal_number) {
  (void)signal_number;
  g_stop_requested = 1;
}
}  // namespace

inline bool InstallStopHandler() {
  return std::signal(SIGINT, HandleStopSignal) != SIG_ERR &&
         std::signal(SIGTERM, HandleStopSignal) != SIG_ERR &&
         std::signal(SIGHUP, HandleStopSignal) != SIG_ERR;
}

inline bool StopRequested() { return g_stop_requested != 0; }

#endif  // RT_CORE_SIGNAL_STOP_HPP_
