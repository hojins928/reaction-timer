#ifndef RT_CORE_RESULT_LOG_HPP_
#define RT_CORE_RESULT_LOG_HPP_

#include <cstdio>
#include <string>

#include "core/reaction_machine.hpp"

namespace rt {

// 측정 1회마다 CSV 한 줄 추가 후 바로 flush
// (중간에 강제 종료돼도 이미 쓴 줄은 남음)
class ResultLog {
 public:
  ResultLog() = default;
  ~ResultLog();
  ResultLog(const ResultLog&) = delete;
  ResultLog& operator=(const ResultLog&) = delete;

  // 파일 열기, 새 파일이면 헤더 줄 작성
  bool Open(const std::string& path);
  bool Append(const ReactionMachine::TrialRecord& record);

 private:
  std::FILE* file_ = nullptr;
};

}  // namespace rt

#endif  // RT_CORE_RESULT_LOG_HPP_
