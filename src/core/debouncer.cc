#include "core/debouncer.hpp"

namespace rt {

bool Debouncer::Feed(const Edge& edge, std::uint64_t* press_ns) {
  const bool in_holdoff =
      has_last_ && edge.timestamp_ns - last_accepted_ns_ < holdoff_ns_;
  if (in_holdoff) {
    ++bounce_count_;
    return false;
  }

  if (edge.falling) {
    // 뗀 엣지를 놓친 경우도 새로 눌린 것으로 처리
    pressed_ = true;
    has_last_ = true;
    last_accepted_ns_ = edge.timestamp_ns;
    if (press_ns != nullptr) *press_ns = edge.timestamp_ns;
    return true;
  }

  if (pressed_) {
    pressed_ = false;
    has_last_ = true;
    last_accepted_ns_ = edge.timestamp_ns;
  }
  // 이미 뗀 상태의 상승 엣지는 무시
  return false;
}

}  // namespace rt
