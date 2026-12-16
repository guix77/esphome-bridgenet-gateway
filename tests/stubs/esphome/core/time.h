#pragma once
#ifdef BRIDGENET_REAL_TIMEZONE
#include_next "esphome/core/time.h"
#else
#include <ctime>
#include <cstdint>
#include <string>
namespace esphome {
struct ESPTime {
  uint8_t second{},minute{},hour{},day_of_month{},month{};uint16_t year{};
  time_t timestamp{};
  bool is_valid() const {return year>=2019 && month>=1 && month<=12 && day_of_month>=1 && day_of_month<=31;}
  static ESPTime from_tm(const std::tm &t,time_t epoch) {
    ESPTime out{};out.year=t.tm_year+1900;out.month=t.tm_mon+1;out.day_of_month=t.tm_mday;
    out.hour=t.tm_hour;out.minute=t.tm_min;out.second=t.tm_sec;out.timestamp=epoch;return out;
  }
  static ESPTime from_epoch_local(time_t epoch) {std::tm t{};localtime_r(&epoch,&t);return from_tm(t,epoch);}
  static ESPTime from_epoch_utc(time_t epoch) {std::tm t{};gmtime_r(&epoch,&t);return from_tm(t,epoch);}
  std::string strftime(const char *format) const {
    std::tm t{};gmtime_r(&timestamp,&t);char out[64];std::strftime(out,sizeof(out),format,&t);return out;
  }
  void recalc_timestamp_local() {
    std::tm t{};t.tm_year=year-1900;t.tm_mon=month-1;t.tm_mday=day_of_month;
    t.tm_hour=hour;t.tm_min=minute;t.tm_sec=second;t.tm_isdst=-1;timestamp=mktime(&t);
  }
  void recalc_timestamp_utc(bool) {
    std::tm t{};t.tm_year=year-1900;t.tm_mon=month-1;t.tm_mday=day_of_month;
    t.tm_hour=hour;t.tm_min=minute;t.tm_sec=second;timestamp=timegm(&t);
  }
};
}

#endif
