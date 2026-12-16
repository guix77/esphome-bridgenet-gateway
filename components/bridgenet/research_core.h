#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace esphome::bridgenet {
inline bool valid_destination(int dst) {
  return dst>=0 && dst<=255 && dst!=0xa9 && dst!=0xaa;
}
inline bool structured_read(int dst,int cmd,int reg) {
  return valid_destination(dst) && (cmd==0x2000 || cmd==0x2001) && reg>=0 && reg<=65535;
}
inline bool elapsed(uint32_t now, uint32_t since, uint32_t duration) {
  return uint32_t(now - since) >= duration;
}
// Correlation cannot prove causality for broadcast answers: report a candidate.
inline bool broadcast_candidate(int command, int reg, int pb, int sb,
                                const uint8_t *data, size_t size) {
  return command == 0x2001 && pb == 0x20 && sb == 0x0e && size >= 2 &&
         data[0] == uint8_t(reg >> 8) && data[1] == uint8_t(reg);
}
template<typename T, size_t N> class BoundedQueue {
 public:
  bool push(const T &item) {
    if (size_ == N) { dropped_++; return false; }
    items_[(head_ + size_) % N] = item; size_++; return true;
  }
  bool pop(T &item) {
    if (!size_) return false;
    item = items_[head_]; head_ = (head_ + 1) % N; size_--; return true;
  }
  bool full() const { return size_ == N; }
  uint32_t dropped() const { return dropped_; }
 private:
  std::array<T, N> items_{};
  size_t head_{0}, size_{0};
  uint32_t dropped_{0};
};
}
