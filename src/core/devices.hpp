#ifndef RT_CORE_DEVICES_HPP_
#define RT_CORE_DEVICES_HPP_

// Small interfaces between the program logic and the hardware.
// The Raspberry Pi backend (src/hw) and the console backend (src/console)
// both implement them, so the same main loop runs on the Pi and on a PC.

#include <cstdint>
#include <string>
#include <vector>

namespace rt {

// One raw level change of the button line.
struct Edge {
  bool falling;               // true: line went high -> low (pressed, pull-up)
  std::uint64_t timestamp_ns; // CLOCK_MONOTONIC time the edge happened
};

class ButtonSource {
 public:
  virtual ~ButtonSource() = default;
  // Waits up to timeout_ms for edges and appends them to *out.
  // Returns false on a hard error.
  virtual bool Wait(int timeout_ms, std::vector<Edge>* out) = 0;
};

class LedPair {
 public:
  virtual ~LedPair() = default;
  // Sets both LEDs in one operation and returns the CLOCK_MONOTONIC time
  // read right after the change was applied (0 on failure).
  virtual std::uint64_t Set(bool red, bool green) = 0;
};

class TextDisplay {
 public:
  virtual ~TextDisplay() = default;
  static constexpr int kColumns = 16;
  static constexpr int kRows = 2;
  // Writes one row; the text is cut or padded to 16 characters.
  virtual void WriteRow(int row, const std::string& text) = 0;
};

}  // namespace rt

#endif  // RT_CORE_DEVICES_HPP_
