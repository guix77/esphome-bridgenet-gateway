#pragma once
#ifdef BRIDGENET_REAL_TIMEZONE
// Exercise the pinned ESPHome implementation instead of the host adapter.
#include_next "esphome/components/time/posix_tz.h"
#else
#define USE_TIME_TIMEZONE
#include <cstdint>
#include <ctime>
namespace esphome::time {
// Host-only adapter; the dedicated timezone test links the actual ESPHome source.
struct ParsedTimezone {
  int32_t std_offset_seconds{-3600},dst_offset_seconds{-7200};
  bool has_dst() const {return true;}
};
inline const ParsedTimezone &get_global_tz() {static const ParsedTimezone tz;return tz;}
inline bool epoch_to_local_tm(time_t epoch,const ParsedTimezone &,std::tm *out) {
  return localtime_r(&epoch,out)!=nullptr;
}
}
#endif
