#include "hw/gpio_lines.hpp"

#include <cerrno>
#include <cstring>

namespace rt {

GpioLines::~GpioLines() { Release(); }

void GpioLines::Release() {
  if (request_ != nullptr) {
    gpiod_line_request_release(request_);
    request_ = nullptr;
  }
  if (chip_ != nullptr) {
    gpiod_chip_close(chip_);
    chip_ = nullptr;
  }
}

bool GpioLines::Request(const std::vector<unsigned int>& offsets,
                        gpiod_line_settings* settings, const char* consumer) {
  Release();
  offsets_ = offsets;
  chip_ = gpiod_chip_open(kGpioChip);
  if (chip_ == nullptr) {
    error_ = std::string("cannot open ") + kGpioChip + ": " + std::strerror(errno);
    return false;
  }
  gpiod_line_config* line_cfg = gpiod_line_config_new();
  gpiod_request_config* req_cfg = gpiod_request_config_new();
  if (line_cfg != nullptr && req_cfg != nullptr &&
      gpiod_line_config_add_line_settings(line_cfg, offsets.data(),
                                          offsets.size(), settings) == 0) {
    gpiod_request_config_set_consumer(req_cfg, consumer);
    request_ = gpiod_chip_request_lines(chip_, req_cfg, line_cfg);
  }
  if (request_ == nullptr) {
    error_ = std::string("line request failed: ") + std::strerror(errno);
  }
  if (req_cfg != nullptr) gpiod_request_config_free(req_cfg);
  if (line_cfg != nullptr) gpiod_line_config_free(line_cfg);
  return request_ != nullptr;
}

bool GpioLines::OpenOutputs(const std::vector<unsigned int>& offsets,
                            const char* consumer) {
  gpiod_line_settings* s = gpiod_line_settings_new();
  if (s == nullptr) return false;
  bool ok =
      gpiod_line_settings_set_direction(s, GPIOD_LINE_DIRECTION_OUTPUT) == 0 &&
      gpiod_line_settings_set_output_value(s, GPIOD_LINE_VALUE_INACTIVE) == 0 &&
      Request(offsets, s, consumer);
  gpiod_line_settings_free(s);
  return ok;
}

bool GpioLines::OpenEdgeInput(unsigned int offset, const char* consumer) {
  gpiod_line_settings* s = gpiod_line_settings_new();
  if (s == nullptr) return false;
  bool ok =
      gpiod_line_settings_set_direction(s, GPIOD_LINE_DIRECTION_INPUT) == 0 &&
      gpiod_line_settings_set_bias(s, GPIOD_LINE_BIAS_PULL_UP) == 0 &&
      gpiod_line_settings_set_edge_detection(s, GPIOD_LINE_EDGE_BOTH) == 0 &&
      gpiod_line_settings_set_event_clock(s, GPIOD_LINE_CLOCK_MONOTONIC) == 0 &&
      Request(std::vector<unsigned int>{offset}, s, consumer);
  gpiod_line_settings_free(s);
  return ok;
}

bool GpioLines::SetAll(const std::vector<int>& values) {
  if (request_ == nullptr || values.size() != offsets_.size()) return false;
  std::vector<gpiod_line_value> v(values.size());
  for (std::size_t i = 0; i < values.size(); ++i) {
    v[i] = values[i] != 0 ? GPIOD_LINE_VALUE_ACTIVE : GPIOD_LINE_VALUE_INACTIVE;
  }
  // 한 번의 호출로 전체 핀 값 변경
  return gpiod_line_request_set_values_subset(request_, offsets_.size(),
                                              offsets_.data(), v.data()) == 0;
}

bool GpioLines::Set(unsigned int offset, int value) {
  if (request_ == nullptr) return false;
  return gpiod_line_request_set_value(
             request_, offset,
             value != 0 ? GPIOD_LINE_VALUE_ACTIVE : GPIOD_LINE_VALUE_INACTIVE) == 0;
}

int GpioLines::Get(unsigned int offset) const {
  if (request_ == nullptr) return -1;
  const gpiod_line_value v = gpiod_line_request_get_value(request_, offset);
  return v == GPIOD_LINE_VALUE_ERROR ? -1 : static_cast<int>(v);
}

}  // namespace rt
