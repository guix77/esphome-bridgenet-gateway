#pragma once
#include <optional>
#include <cstdint>
#include "esphome/core/time.h"
namespace esphome::datetime {
class DateTimeCall {
 public:
  std::optional<unsigned> y,m,d,h,mi,s;
  auto get_year() const {return y;} auto get_month() const {return m;} auto get_day() const {return d;}
  auto get_hour() const {return h;} auto get_minute() const {return mi;} auto get_second() const {return s;}
};
class DateTimeEntity {
 public:
  virtual ~DateTimeEntity()=default;
  bool has_state() const {return known;}void set_has_state(bool v){known=v;}
  void publish_state(){known=true;publishes++;}
  unsigned publishes{};
 protected:
  uint16_t year_{};uint8_t month_{},day_{},hour_{},minute_{},second_{};
  bool known{};
  virtual void control(const DateTimeCall &)=0;
};
}
