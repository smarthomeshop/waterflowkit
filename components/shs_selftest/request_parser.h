#pragma once
#include <cstddef>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace esphome::shs_selftest {
// The ESPHome pulse counter starts at zero before its first publication.
inline bool observed_flow_pulses(float before, float current) {
  return std::isfinite(current) && current > 0 &&
         (std::isnan(before) || (std::isfinite(before) && before >= 0 && current > before));
}
// Never interpret text inside an Improv frame (including a Wi-Fi credential)
// as a test request. No allocation, no echo of host data or stored credentials.
class RequestParser {
 public:
  template<class Start, class Forward>
  void feed(uint8_t b, uint32_t now, Start start, Forward forward) {
    // A delayed binary payload must never be treated as a console line.
    if (mode_ != IDLE && mode_ != FRAME && uint32_t(now - last_ms_) > 1000) reset_();
    last_ms_ = now;
    if (mode_ == IDLE) {
      if (b == 'I') mode_ = FRAME;
      else if (b == 'S') mode_ = LINE;
      else return;
    }
    if (mode_ == DROP) {
      if (b == '\n') reset_();
      return;
    }
    if (mode_ == FRAME) {
      frame_[used_++] = b;
      if (used_ <= 6 && b != "IMPROV"[used_-1]) {
        reset_();
      } else if (used_ >= 10 && used_ == 10U + frame_[8]) {
        forward(frame_, used_);
        reset_();
      }
      return;
    }
    constexpr char prefix[] = "SHS_TEST/1 start ";
    constexpr size_t offset = sizeof(prefix)-1;
    if (b != '\n') {
      if (used_ >= offset+33) { mode_ = DROP; return; }
      frame_[used_++] = b;
      return;
    }
    size_t n = used_;
    reset_();
    if (n && frame_[n-1]=='\r') --n;
    if (n != offset + sizeof(last_nonce_) || std::memcmp(frame_, prefix, offset)) return;
    const auto *nonce = frame_ + offset;
    for (size_t i = 0; i < sizeof(last_nonce_); ++i) {
      const auto c = nonce[i];
      if (!(('0' <= c && c <= '9') || ('a' <= c && c <= 'f'))) return;
    }
    if (std::memcmp(nonce, last_nonce_, sizeof(last_nonce_)) == 0) return;
    std::memcpy(last_nonce_, nonce, sizeof(last_nonce_));
    start();
  }
 private:
  enum Mode : uint8_t { IDLE, LINE, FRAME, DROP } mode_{IDLE};
  uint32_t last_ms_{0};
  uint8_t frame_[265]{};
  size_t used_{0};
  uint8_t last_nonce_[32]{};
  void reset_() { used_=0; mode_=IDLE; }
};
}  // namespace esphome::shs_selftest
