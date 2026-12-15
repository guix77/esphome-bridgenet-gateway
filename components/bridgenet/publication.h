// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "acquisition.h"
#include <cmath>
#include <cstdio>
#include <ctime>
#include <string>

namespace esphome::bridgenet {
// Ordering is shared with the entity declarations in __init__.py.
constexpr uint16_t TEMPERATURE_IDS[]={0x6713,0x6313,0x6413,0x6147,0x6513,0x6613,0x6c13,0x7bfa,0x7cfa,
                                      0x6b2d,0x662d,0x692d,0x672d,0x6a2d};
// Convert a device-local date using TZ set by ESPHome's standard time component.
// Reject DST gaps and ambiguous times instead of applying today's UTC offset.
inline std::string local_timestamp(int year,int month,int day,int hour,int minute) {
  if(!valid_date(year,month,day) || hour<0 || hour>23 || minute<0 || minute>59)return {};
  time_t match{};unsigned matches=0;
  for(int dst=0;dst<=1;dst++) {
    std::tm local{};local.tm_year=year-1900;local.tm_mon=month-1;local.tm_mday=day;
    local.tm_hour=hour;local.tm_min=minute;local.tm_isdst=dst;
    const time_t candidate=std::mktime(&local);std::tm check{};
    if(candidate==time_t(-1) || !localtime_r(&candidate,&check))continue;
    if(check.tm_year==year-1900 && check.tm_mon==month-1 && check.tm_mday==day &&
       check.tm_hour==hour && check.tm_min==minute && check.tm_isdst==dst){match=candidate;matches++;}
  }
  if(matches!=1)return {};
  std::tm utc{};if(!gmtime_r(&match,&utc))return {};
  char out[32];std::strftime(out,sizeof(out),"%Y-%m-%dT%H:%M:00Z",&utc);return out;
}
struct BroadcastState {
  uint8_t data[8]{},size{};uint32_t received{};bool seen{};
  bool fresh(uint32_t now,uint32_t age) const {return seen && !elapsed(now,received,age);}
};
}
