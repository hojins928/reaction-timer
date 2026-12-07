#include "hw/gpio_button.hpp"

#include <cerrno>
#include <cstdint>

namespace rt {

namespace {
constexpr std::size_t kBufferEvents = 32;
}  // namespace

GpioButton::~GpioButton() {
  if (buffer_ != nullptr) gpiod_edge_event_buffer_free(buffer_);
}

bool GpioButton::Open(unsigned int offset) {
  offset_ = offset;
  if (!lines_.OpenEdgeInput(offset, "reaction-button")) return false;
  buffer_ = gpiod_edge_event_buffer_new(kBufferEvents);
  return buffer_ != nullptr;
}

bool GpioButton::Wait(int timeout_ms, std::vector<Edge>* out) {
  gpiod_line_request* req = lines_.request();
  if (req == nullptr || buffer_ == nullptr) return false;
  const std::int64_t timeout_ns =
      static_cast<std::int64_t>(timeout_ms < 0 ? 0 : timeout_ms) * 1000000;
  const int ready = gpiod_line_request_wait_edge_events(req, timeout_ns);
  // Ctrl-C로 깨어난 경우(EINTR)는 오류 아님
  if (ready < 0) return errno == EINTR;
  if (ready == 0) return true;  // 타임아웃

  const int n = gpiod_line_request_read_edge_events(req, buffer_, kBufferEvents);
  if (n < 0) return errno == EINTR;
  for (int i = 0; i < n; ++i) {
    gpiod_edge_event* ev = gpiod_edge_event_buffer_get_event(buffer_, i);
    Edge e;
    e.falling =
        gpiod_edge_event_get_event_type(ev) == GPIOD_EDGE_EVENT_FALLING_EDGE;
    e.timestamp_ns = gpiod_edge_event_get_timestamp_ns(ev);
    out->push_back(e);
  }
  return true;
}

int GpioButton::Level() const { return lines_.Get(offset_); }

}  // namespace rt
