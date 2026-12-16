// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#ifdef USE_DATETIME_DATETIME
#include "esphome/components/datetime/datetime_entity.h"
namespace esphome::bridgenet {
class AquanextProfile;
class HolidayEnd : public datetime::DateTimeEntity {
 public:
  explicit HolidayEnd(AquanextProfile *profile):profile_(profile) {year_=month_=day_=hour_=minute_=second_=0;}
  void observed(int year,int month,int day,int hour,int minute);
  void stopped();
  bool program();
 protected:
  void control(const datetime::DateTimeCall &call) override;
  AquanextProfile *profile_;
  bool dirty_{};
};
}
#endif
