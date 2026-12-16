// SPDX-License-Identifier: GPL-3.0-only
#include "bridgenet_aquanext.h"
#ifdef USE_DATETIME_DATETIME
#include "esphome/core/log.h"
#ifdef USE_API
#include "esphome/components/api/api_server.h"
#endif
namespace esphome::bridgenet {
// Local preparation follows Aldes VacationDateTime; see THIRD_PARTY_NOTICES.md.
void HolidayEnd::control(const datetime::DateTimeCall &call) {
  const int y=call.get_year().value_or(year_),m=call.get_month().value_or(month_),d=call.get_day().value_or(day_);
  const int h=call.get_hour().value_or(hour_),mi=call.get_minute().value_or(minute_);
  if(call.get_second().value_or(0)!=0 || local_timestamp(y,m,d,h,mi).empty()) {
    ESP_LOGW("aquanext", "Holiday end preparation rejected: invalid or ambiguous local date");return;
  }
  // Publish the prepared value immediately so HA can reconstruct the next edit.
  dirty_=true;
  year_=y;month_=m;day_=d;hour_=h;minute_=mi;second_=0;publish_state();
}
bool HolidayEnd::program() {
  if(!has_state()) {ESP_LOGW("aquanext", "Program holidays rejected: no prepared date");return false;}
  return profile_->control_holidays(true,year_,month_,day_,hour_,minute_);
}
void HolidayEnd::observed(int y,int m,int d,int h,int mi) {
  if(dirty_)return;
  if(has_state() && year_==y && month_==m && day_==d && hour_==h && minute_==mi)return;
  year_=y;month_=m;day_=d;hour_=h;minute_=mi;second_=0;publish_state();
}
void HolidayEnd::stopped() {
  if(dirty_ || !has_state())return;
  set_has_state(false);
#ifdef USE_API
  if(api::global_api_server)api::global_api_server->on_datetime_update(this);
#endif
}
}
#endif
