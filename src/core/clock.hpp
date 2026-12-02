#ifndef RT_CORE_CLOCK_HPP_
#define RT_CORE_CLOCK_HPP_

#include <cstdint>
#include <ctime>

namespace rt {

// Every timestamp in the program uses CLOCK_MONOTONIC in nanoseconds.
// libgpiod edge events default to the same clock, so a button timestamp
// taken by the kernel and a time read here can be subtracted directly.
// The monotonic clock never jumps when the wall clock is changed.
inline std::uint64_t NowNs() {
  timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return static_cast<std::uint64_t>(ts.tv_sec) * 1000000000ull +
         static_cast<std::uint64_t>(ts.tv_nsec);
}

constexpr std::uint64_t kNsPerMs = 1000000ull;
constexpr std::uint64_t kNsPerUs = 1000ull;

}  // namespace rt

#endif  // RT_CORE_CLOCK_HPP_
