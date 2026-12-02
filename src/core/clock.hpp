#ifndef RT_CORE_CLOCK_HPP_
#define RT_CORE_CLOCK_HPP_

#include <cstdint>
#include <ctime>

namespace rt {
// CLOCK_MONOTONIC 기준 현재 시각(ns). 버튼 이벤트 타임스탬프와 같은 시계
inline std::uint64_t NowNs() {
  timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return static_cast<std::uint64_t>(ts.tv_sec) * 1000000000ull +
         static_cast<std::uint64_t>(ts.tv_nsec);
}

constexpr std::uint64_t kNsPerMs = 1000000ull;
constexpr std::uint64_t kNsPerUs = 1000ull;
}

#endif
