#include <poll.h>
#include <unistd.h>

#include "console/console_devices.hpp"
#include "core/clock.hpp"

namespace rt {

ConsoleButton::ConsoleButton() {
  // 엔터 없이 키 하나씩 읽도록 터미널 설정
  if (isatty(STDIN_FILENO) && tcgetattr(STDIN_FILENO, &saved_) == 0) {
    termios raw = saved_;
    raw.c_lflag &= ~static_cast<tcflag_t>(ICANON | ECHO);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    raw_ = tcsetattr(STDIN_FILENO, TCSANOW, &raw) == 0;
  }
}

ConsoleButton::~ConsoleButton() {
  if (raw_) tcsetattr(STDIN_FILENO, TCSANOW, &saved_);
}

bool ConsoleButton::Wait(int timeout_ms, std::vector<Edge>* out) {
  pollfd p{STDIN_FILENO, POLLIN, 0};
  const int ready = poll(&p, 1, timeout_ms);
  if (ready < 0) return true;  // Ctrl-C
  if (ready == 0) return true;
  char keys[16];
  const ssize_t n = read(STDIN_FILENO, keys, sizeof(keys));
  for (ssize_t i = 0; i < n; ++i) {
    if (keys[i] != ' ') continue;
    // 키 입력을 눌림/뗌 엣지 한 쌍으로 변환
    const std::uint64_t now = NowNs();
    out->push_back(Edge{true, now});
    out->push_back(Edge{false, now + 50 * kNsPerMs});
  }
  return true;
}

}  // namespace rt
