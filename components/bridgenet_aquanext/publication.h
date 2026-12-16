// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../bridgenet/acquisition.h"
#include "aquanext.h"
#include "esphome/core/time.h"
#include "esphome/components/time/posix_tz.h"
#include <cmath>
#include <cstdio>
#include <ctime>
#include <string>

namespace esphome::bridgenet {
// Machine keys stay internal; only labels are published to Home Assistant.
struct EnumState {const char *key;const char *label;};
constexpr EnumState CURRENT_HEATING_MODES[]={
  {"off","Off"},
  {"heat_pump","Heat pump"},
  {"heat_pump_and_element_1","Heat pump + element 1"},
  {"heat_pump_and_elements_1_2","Heat pump + elements 1 & 2"},
};
// Ordering is shared with the entity declarations in __init__.py.
constexpr uint16_t TEMPERATURE_IDS[]={0x6713,0x6313,0x6413,0x6147,0x6513,0x6613,0x6c13,0x7bfa,0x7cfa,
                                      0x6b2d,0x662d,0x692d,0x672d,0x6a2d};
// ESPHome has no timezone-received flag. In dynamic mode, mark an unused field
// of the initial UTC rule; native HA set_global_tz() replaces it even for UTC.
inline void await_homeassistant_timezone() {
#ifdef USE_HOMEASSISTANT_TIMEZONE
  time::ParsedTimezone pending{};pending.dst_start.day=65535;
  time::set_global_tz(pending);
#endif
}
inline bool local_timezone_ready() {
#ifdef USE_HOMEASSISTANT_TIMEZONE
  return time::get_global_tz().dst_start.day!=65535;
#else
  return true;
#endif
}
// Adapted from Aldes vacation_time.h; see THIRD_PARTY_NOTICES.md.
// Reject DST gaps and folds through native ESPHome calendar round trips.
inline bool local_epoch(int year,int month,int day,int hour,int minute,time_t &epoch) {
  if(!local_timezone_ready() || !valid_date(year,month,day) || hour<0 || hour>23 || minute<0 || minute>59)return false;
  ESPTime local{};local.year=year;local.month=month;local.day_of_month=day;
  local.hour=hour;local.minute=minute;local.recalc_timestamp_local();
  auto same=[&](time_t candidate) {
    const auto t=ESPTime::from_epoch_local(candidate);
    return t.year==year && t.month==month && t.day_of_month==day &&
      t.hour==hour && t.minute==minute && t.second==0;
  };
  if(!same(local.timestamp))return false;
#ifdef USE_TIME_TIMEZONE
  // Use the native rules' offset difference instead of scanning three hours on
  // every publication loop; the transport needs the loop to remain responsive.
  const auto &tz=time::get_global_tz();
  const int32_t delta=std::abs(tz.std_offset_seconds-tz.dst_offset_seconds);
  if(tz.has_dst() && delta && (same(local.timestamp-delta) || same(local.timestamp+delta)))return false;
#endif
  epoch=local.timestamp;return true;
}
inline std::string local_timestamp(int year,int month,int day,int hour,int minute) {
  time_t epoch{};if(!local_epoch(year,month,day,hour,minute,epoch))return {};
  return ESPTime::from_epoch_utc(epoch).strftime("%Y-%m-%dT%H:%M:00Z");
}
struct BroadcastState {
  uint8_t data[8]{},size{};uint32_t received{},observation{};bool seen{};
  bool fresh(uint32_t now,uint32_t age) const {return seen && !elapsed(now,received,age);}
};
}
