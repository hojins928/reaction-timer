#include "core/reaction_machine.hpp"

#include <cstdio>
#include <utility>

namespace rt {
long RoundToMs(std::uint64_t ns) {
  return static_cast<long>((ns + 500000ull) / 1000000ull);
}

ReactionMachine::ReactionMachine(const Config& config,
                                 std::function<std::uint64_t()> next_wait_ns)
    : config_(config), next_wait_ns_(std::move(next_wait_ns)) {}

void ReactionMachine::StartWaiting(std::uint64_t now_ns) {
  state_ = State::kWaiting;
  wait_end_ns_ = now_ns + next_wait_ns_();
}

void ReactionMachine::OnPress(std::uint64_t press_ns, std::uint64_t now_ns) {
  switch (state_) {
    case State::kStart:
    case State::kSummary:
      results_ns_.clear();
      false_starts_ = 0;
      ++session_;
      StartWaiting(now_ns);
      break;

    case State::kWaiting:
      // 빨간불일 때 누름: 기록하지 않고 대기 다시 시작
      ++false_starts_;
      StartWaiting(now_ns);
      break;

    case State::kSignal:
      // 초록불 전에 눌렸는데 늦게 읽힌 경우도 부정 출발
      if (press_ns < green_on_ns_) {
        ++false_starts_;
        StartWaiting(now_ns);
        break;
      }
      results_ns_.push_back(press_ns - green_on_ns_);
      record_.session = session_;
      record_.trial = static_cast<int>(results_ns_.size());
      record_.reaction_ns = press_ns - green_on_ns_;
      record_.false_starts = false_starts_;
      has_record_ = true;
      false_starts_ = 0;
      state_ = State::kTrialResult;
      result_until_ns_ = now_ns + config_.result_hold_ns;
      break;

    case State::kTrialResult:
      // 결과 표시 중 입력은 무시
      break;
  }
}

void ReactionMachine::Tick(std::uint64_t now_ns) {
  if (state_ != State::kTrialResult || now_ns < result_until_ns_) return;
  if (static_cast<int>(results_ns_.size()) < config_.trials) {
    StartWaiting(now_ns);
  } else {
    state_ = State::kSummary;
  }
}

bool ReactionMachine::SignalDue(std::uint64_t now_ns) const {
  return state_ == State::kWaiting && now_ns >= wait_end_ns_;
}

void ReactionMachine::SignalShown(std::uint64_t green_on_ns) {
  if (state_ != State::kWaiting) return;
  green_on_ns_ = green_on_ns;
  state_ = State::kSignal;
}

int ReactionMachine::trial() const {
  const int done = static_cast<int>(results_ns_.size());
  if (state_ == State::kTrialResult || state_ == State::kSummary) return done;
  return done + 1;
}

std::uint64_t ReactionMachine::AverageNs() const {
  if (results_ns_.empty()) return 0;
  std::uint64_t sum = 0;
  for (std::uint64_t v : results_ns_) sum += v;
  return sum / results_ns_.size();
}

std::string ReactionMachine::Row(int row) const {
  char buf[32];
  switch (state_) {
    case State::kStart:
      return row == 0 ? "REACTION TIMER" : "PRESS TO START";
    case State::kWaiting:
    case State::kSignal:
    case State::kTrialResult:
      if (row == 0) {
        std::snprintf(buf, sizeof(buf), "TRY %d/%d", trial(), config_.trials);
        return buf;
      }
      if (state_ == State::kWaiting) return "WAIT...";
      if (state_ == State::kSignal) return "PRESS!";
      std::snprintf(buf, sizeof(buf), "%ld ms", RoundToMs(results_ns_.back()));
      return buf;
    case State::kSummary:
      if (row == 0) {
        std::snprintf(buf, sizeof(buf), "AVG: %ld ms", RoundToMs(AverageNs()));
        return buf;
      }
      return "PRESS TO RETRY";
  }
  return "";
}

bool ReactionMachine::TakeRecord(TrialRecord* out) {
  if (!has_record_) return false;
  has_record_ = false;
  if (out != nullptr) *out = record_;
  return true;
}
}
