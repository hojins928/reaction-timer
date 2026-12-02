#ifndef RT_CORE_DEVICES_HPP_
#define RT_CORE_DEVICES_HPP_

#include <cstdint>
#include <string>
#include <vector>

namespace rt {
// 버튼 신호 변화 하나 (falling = 눌림)
struct Edge {
  bool falling;
  std::uint64_t timestamp_ns;
};

// 하드웨어와 PC 시뮬레이션이 같이 쓰는 인터페이스
class ButtonSource {
 public:
  virtual ~ButtonSource() = default;

  virtual bool Wait(int timeout_ms, std::vector<Edge>* out) = 0;
};

class LedPair {
 public:
  virtual ~LedPair() = default;

  // 두 LED를 한 번에 바꾸고, 바꾼 직후의 시각을 반환
  virtual std::uint64_t Set(bool red, bool green) = 0;
};

class TextDisplay {
 public:
  virtual ~TextDisplay() = default;
  static constexpr int kColumns = 16;
  static constexpr int kRows = 2;

  virtual void WriteRow(int row, const std::string& text) = 0;
};
}

#endif
