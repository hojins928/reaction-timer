#ifndef RT_CORE_REACTION_MACHINE_HPP_
#define RT_CORE_REACTION_MACHINE_HPP_

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace rt {
// 시작 -> 대기(빨강) -> 신호(초록) -> 회차 결과 -> (5회 후) 평균
class ReactionMachine {
 public:
  enum class State { kStart, kWaiting, kSignal, kTrialResult, kSummary };

  struct Config {
    int trials = 5;
    std::uint64_t result_hold_ns = 1500000000ull;
  };

  struct TrialRecord {
    int session;
    int trial;
    std::uint64_t reaction_ns;
    unsigned false_starts;
  };

  ReactionMachine(const Config& config,
                  std::function<std::uint64_t()> next_wait_ns);

  void OnPress(std::uint64_t press_ns, std::uint64_t now_ns);

  void Tick(std::uint64_t now_ns);

  bool SignalDue(std::uint64_t now_ns) const;

  // 초록 LED가 켜진 시각 = 측정 시작점
  void SignalShown(std::uint64_t green_on_ns);

  State state() const { return state_; }

  int trial() const;
  const std::vector<std::uint64_t>& results_ns() const { return results_ns_; }
  std::uint64_t AverageNs() const;

  bool red_led() const { return state_ == State::kWaiting; }
  bool green_led() const { return state_ == State::kSignal; }

  std::string Row(int row) const;

  bool TakeRecord(TrialRecord* out);

 private:
  void StartWaiting(std::uint64_t now_ns);

  Config config_;
  std::function<std::uint64_t()> next_wait_ns_;
  State state_ = State::kStart;
  std::uint64_t wait_end_ns_ = 0;
  std::uint64_t green_on_ns_ = 0;
  std::uint64_t result_until_ns_ = 0;
  std::vector<std::uint64_t> results_ns_;
  unsigned false_starts_ = 0;
  int session_ = 0;
  bool has_record_ = false;
  TrialRecord record_{};
};

long RoundToMs(std::uint64_t ns);
}

#endif
