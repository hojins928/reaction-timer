#ifndef RT_CORE_DEBOUNCER_HPP_
#define RT_CORE_DEBOUNCER_HPP_

#include <cstdint>

#include "core/devices.hpp"

namespace rt {

// 디바운스: 첫 하강 엣지 시각을 눌린 시각으로 쓰고,
// 그 뒤 holdoff 안의 엣지는 채터링으로 보고 버림
class Debouncer {
 public:
  explicit Debouncer(std::uint64_t holdoff_ns) : holdoff_ns_(holdoff_ns) {}

  // 새로 눌린 경우 true, *press_ns에 시각 저장
  bool Feed(const Edge& edge, std::uint64_t* press_ns);

  bool pressed() const { return pressed_; }
  unsigned long bounce_count() const { return bounce_count_; }

 private:
  std::uint64_t holdoff_ns_;
  bool pressed_ = false;
  bool has_last_ = false;
  std::uint64_t last_accepted_ns_ = 0;
  unsigned long bounce_count_ = 0;
};

}  // namespace rt

#endif  // RT_CORE_DEBOUNCER_HPP_
