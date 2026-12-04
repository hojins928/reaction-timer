#include "hw/lcd1602.hpp"

#include <vector>

#include "core/clock.hpp"

namespace rt {
namespace {
// HD44780 명령 코드
constexpr std::uint8_t kClearDisplay = 0x01;
constexpr std::uint8_t kEntryModeIncrement = 0x06;
constexpr std::uint8_t kDisplayOnNoCursor = 0x0C;
constexpr std::uint8_t kDisplayOff = 0x08;
constexpr std::uint8_t kFunction4Bit2Line = 0x28;
constexpr std::uint8_t kSetDdramAddress = 0x80;
constexpr std::uint8_t kRowOffset[2] = {0x00, 0x40};

// 데이터시트 대기 시간 (us)
constexpr unsigned int kCommandUs = 50;
constexpr unsigned int kClearUs = 2000;
constexpr unsigned int kEnablePulseUs = 1;

// 출력 순서: RS, E, D4, D5, D6, D7
const std::vector<unsigned int> kLcdPins = {
    pins::kLcdRs, pins::kLcdE, pins::kLcdD4,
    pins::kLcdD5, pins::kLcdD6, pins::kLcdD7};
}

// 짧은 대기는 sleep 대신 바쁜 대기 (sleep은 오차가 큼)
void DelayUs(unsigned int us) {
  const std::uint64_t end = NowNs() + static_cast<std::uint64_t>(us) * kNsPerUs;
  while (NowNs() < end) {
  }
}

void Lcd1602::Delay(unsigned int us) const { DelayUs(us * scale_); }

bool Lcd1602::Open() { return lines_.OpenOutputs(kLcdPins, "reaction-lcd"); }

void Lcd1602::WriteNibble(std::uint8_t nibble, bool rs) {
  lines_.SetAll({rs ? 1 : 0, 0, (nibble >> 0) & 1, (nibble >> 1) & 1,
                 (nibble >> 2) & 1, (nibble >> 3) & 1});

  // E를 High -> Low로 바꾸는 순간 LCD가 데이터를 읽음
  lines_.Set(pins::kLcdE, 1);
  Delay(kEnablePulseUs);
  lines_.Set(pins::kLcdE, 0);
}

void Lcd1602::WriteByte(std::uint8_t value, bool rs) {
  // 4비트 모드: 상위 4비트 먼저, 하위 4비트 나중
  WriteNibble(value >> 4, rs);
  WriteNibble(value & 0x0F, rs);
  Delay(kCommandUs);
}

void Lcd1602::Command(std::uint8_t cmd) { WriteByte(cmd, false); }

bool Lcd1602::Init() {
  if (lines_.request() == nullptr) return false;

  // 4비트 모드 초기화 순서 (데이터시트)
  Delay(50000);
  WriteNibble(0x3, false);
  Delay(4500);
  WriteNibble(0x3, false);
  Delay(150);
  WriteNibble(0x3, false);
  Delay(150);
  WriteNibble(0x2, false);
  Delay(150);

  Command(kFunction4Bit2Line);
  Command(kDisplayOff);
  Clear();
  Command(kEntryModeIncrement);
  Command(kDisplayOnNoCursor);
  return true;
}

void Lcd1602::Clear() {
  Command(kClearDisplay);
  Delay(kClearUs);
  shown_[0].clear();
  shown_[1].clear();
}

void Lcd1602::SetCursor(int column, int row) {
  if (row < 0 || row >= kRows) row = 0;
  if (column < 0 || column >= kColumns) column = 0;
  Command(static_cast<std::uint8_t>(kSetDdramAddress | (kRowOffset[row] + column)));
}

void Lcd1602::Print(const std::string& text) {
  for (char c : text) WriteByte(static_cast<std::uint8_t>(c), true);
}

void Lcd1602::WriteRow(int row, const std::string& text) {
  if (row < 0 || row >= kRows) return;
  std::string padded = text.substr(0, kColumns);
  padded.resize(kColumns, ' ');
  // 바뀐 줄만 다시 씀
  if (padded == shown_[row]) return;
  SetCursor(0, row);
  Print(padded);
  shown_[row] = padded;
}
}
