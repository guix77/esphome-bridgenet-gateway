#pragma once
#include <ctime>
namespace esphome {
struct ESPTime {
  unsigned second{},minute{},hour{},day_of_month{},month{},year{};
  time_t timestamp{};
  bool is_valid() const {return year>=2019 && month>=1 && month<=12 && day_of_month>=1 && day_of_month<=31;}
  void recalc_timestamp_utc(bool) {
    std::tm t{};t.tm_year=year-1900;t.tm_mon=month-1;t.tm_mday=day_of_month;
    t.tm_hour=hour;t.tm_min=minute;t.tm_sec=second;timestamp=timegm(&t);
  }
};
}
