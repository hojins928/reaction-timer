#include "core/result_log.hpp"

#include <ctime>

namespace rt {

ResultLog::~ResultLog() {
  if (file_ != nullptr) std::fclose(file_);
}

bool ResultLog::Open(const std::string& path) {
  file_ = std::fopen(path.c_str(), "a");
  if (file_ == nullptr) return false;
  if (std::ftell(file_) == 0) {
    std::fprintf(file_, "wall_time,session,trial,reaction_us,false_starts\n");
    std::fflush(file_);
  }
  return true;
}

bool ResultLog::Append(const ReactionMachine::TrialRecord& record) {
  if (file_ == nullptr) return false;
  char when[32];
  const std::time_t now = std::time(nullptr);
  std::strftime(when, sizeof(when), "%Y-%m-%dT%H:%M:%S", std::localtime(&now));
  // 반응 시간은 us 단위로 저장
  std::fprintf(file_, "%s,%d,%d,%llu,%u\n", when, record.session, record.trial,
               static_cast<unsigned long long>(record.reaction_ns / 1000ull),
               record.false_starts);
  return std::fflush(file_) == 0;
}

}  // namespace rt
