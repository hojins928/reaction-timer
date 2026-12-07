#include "console/console_devices.hpp"
#include "core/clock.hpp"

namespace rt {

std::uint64_t ConsoleLeds::Set(bool red, bool green) {
  red_ = red;
  green_ = green;
  return NowNs();
}

}  // namespace rt
