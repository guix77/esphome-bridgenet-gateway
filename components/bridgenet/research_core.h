#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace esphome::bridgenet {
// IDs are written in wire order, e.g. 0x6313 is sent as 63 13.
inline bool allowed_read(int destination, int command, int reg) {
  if (command == 0x2000 && destination == 0x7c) {
    constexpr int ids[] = {0x6713,0x6313,0x6413,0x6513,0x6613,0x6c13,0x7bfa,0x7cfa,
                          0xde89,0x1a21,0x0c88,0x6b2d,0x662d,0x692d,0x672d,0x6a2d};
    for (int id : ids) if (reg == id) return true;
  }
  if (command == 0x2001 && destination == 0xfe) {
    constexpr int ids[] = {0x0220,0x6126,0x6226,0x0b20,0x7d26,0xc028};
    for (int id : ids) if (reg == id) return true;
  }
  return false;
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
  uint32_t dropped() const { return dropped_; }
 private:
  std::array<T, N> items_{};
  size_t head_{0}, size_{0};
  uint32_t dropped_{0};
};
}
