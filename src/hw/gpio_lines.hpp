#ifndef RT_HW_GPIO_LINES_HPP_
#define RT_HW_GPIO_LINES_HPP_

#include <gpiod.h>

#include <string>
#include <vector>

namespace rt {

// 핀 번호 (BCM)
namespace pins {
constexpr unsigned int kButton = 17;    // 버튼 (내부 풀업)
constexpr unsigned int kLedRed = 23;    // 빨강 LED
constexpr unsigned int kLedGreen = 24;  // 초록 LED
constexpr unsigned int kLcdRs = 26;
constexpr unsigned int kLcdE = 19;
constexpr unsigned int kLcdD4 = 13;
constexpr unsigned int kLcdD5 = 6;
constexpr unsigned int kLcdD6 = 5;
constexpr unsigned int kLcdD7 = 12;
}  // namespace pins

constexpr const char* kGpioChip = "/dev/gpiochip0";

// 여러 핀을 한 번에 요청해서 같이 제어 (LED 2개, LCD 데이터 4비트)
class GpioLines {
 public:
  GpioLines() = default;
  ~GpioLines();
  GpioLines(const GpioLines&) = delete;
  GpioLines& operator=(const GpioLines&) = delete;

  // 출력으로 열기 (초기값 LOW)
  bool OpenOutputs(const std::vector<unsigned int>& offsets,
                   const char* consumer);
  // 버튼 입력: 풀업 + 엣지 감지
  bool OpenEdgeInput(unsigned int offset, const char* consumer);

  // values 순서 = OpenOutputs에 넘긴 핀 순서
  bool SetAll(const std::vector<int>& values);
  bool Set(unsigned int offset, int value);
  int Get(unsigned int offset) const;

  gpiod_line_request* request() const { return request_; }
  const std::string& error() const { return error_; }

 private:
  bool Request(const std::vector<unsigned int>& offsets,
               gpiod_line_settings* settings, const char* consumer);
  void Release();

  gpiod_chip* chip_ = nullptr;
  gpiod_line_request* request_ = nullptr;
  std::vector<unsigned int> offsets_;
  std::string error_;
};

}  // namespace rt

#endif  // RT_HW_GPIO_LINES_HPP_
