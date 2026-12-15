// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../bridgenet/acquisition.h"
#include "aquanext.h"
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
// Convert a device-local date using ESPHome's parsed timezone, independent of libc TZ.
// Reject DST gaps and ambiguous times instead of applying today's UTC offset.
inline std::string local_timestamp(int year,int month,int day,int hour,int minute) {
  if(!valid_date(year,month,day) || hour<0 || hour>23 || minute<0 || minute>59)return {};
  int64_t days=0;
  for(int y=1970;y<year;y++)days+=365+(y%4==0 && (y%100!=0 || y%400==0));
  for(int m=1;m<month;m++)for(int d=1;valid_date(year,m,d);d++)days++;
  const int64_t wall_seconds=((days+day-1)*24+hour)*3600+minute*60;
  const auto &tz=time::get_global_tz();
  const int32_t offsets[]={tz.std_offset_seconds,tz.dst_offset_seconds};
  const unsigned candidates=tz.has_dst() && offsets[0]!=offsets[1]?2:1;
  time_t match{};unsigned matches=0;
  for(unsigned i=0;i<candidates;i++) {
    const time_t candidate=wall_seconds+offsets[i];std::tm check{};
    if(!time::epoch_to_local_tm(candidate,tz,&check))continue;
    if(check.tm_year==year-1900 && check.tm_mon==month-1 && check.tm_mday==day &&
       check.tm_hour==hour && check.tm_min==minute){match=candidate;matches++;}
  }
  if(matches!=1)return {};
  std::tm utc{};if(!gmtime_r(&match,&utc))return {};
  char out[32];std::strftime(out,sizeof(out),"%Y-%m-%dT%H:%M:00Z",&utc);return out;
}
struct BroadcastState {
  uint8_t data[8]{},size{};uint32_t received{},observation{};bool seen{};
  bool fresh(uint32_t now,uint32_t age) const {return seen && !elapsed(now,received,age);}
};
}
