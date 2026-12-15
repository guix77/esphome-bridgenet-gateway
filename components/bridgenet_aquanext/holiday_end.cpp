// SPDX-License-Identifier: GPL-3.0-only
#include "bridgenet_aquanext.h"
#ifdef USE_DATETIME_DATETIME
#include "esphome/core/log.h"
#ifdef USE_API
#include "esphome/components/api/api_server.h"
#endif
namespace esphome::bridgenet {
void HolidayEnd::control(const datetime::DateTimeCall &call) {
  const int y=call.get_year().value_or(year_),m=call.get_month().value_or(month_),d=call.get_day().value_or(day_);
  const int h=call.get_hour().value_or(hour_),mi=call.get_minute().value_or(minute_);
  // The protocol has minute resolution. Never publish an optimistic return date.
  if(call.get_second().value_or(0)!=0 || !profile_->control_holidays(true,y,m,d,h,mi))
    ESP_LOGW("aquanext", "Holiday end rejected");
}
void HolidayEnd::observed(int y,int m,int d,int h,int mi) {
  if(has_state() && year_==y && month_==m && day_==d && hour_==h && minute_==mi)return;
  year_=y;month_=m;day_=d;hour_=h;minute_=mi;second_=0;publish_state();
}
void HolidayEnd::stopped() {
  if(!has_state())return;
  set_has_state(false);
#ifdef USE_API
  if(api::global_api_server)api::global_api_server->on_datetime_update(this);
#endif
}
}
#endif
