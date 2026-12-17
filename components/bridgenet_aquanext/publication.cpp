// SPDX-License-Identifier: GPL-3.0-only
#include "bridgenet_aquanext.h"
#include <type_traits>
#ifdef USE_SENSOR
#include "esp_heap_caps.h"
#include "esphome/core/hal.h"
#ifdef USE_API
#include "esphome/components/api/api_server.h"
#endif
namespace esphome::bridgenet {
// EntityBase clears local state, then native API publishes missing_state=true.
// Used for explicit withdrawals and rollback to an unobserved holiday state.
template<typename T> void clear_entity(T *entity) {
  if(!entity || !entity->has_state())return;
  entity->set_has_state(false);
#ifdef USE_API
  if(api::global_api_server) {
    if constexpr(std::is_same_v<T,sensor::Sensor>)api::global_api_server->on_sensor_update(entity);
    else if constexpr(std::is_same_v<T,text_sensor::TextSensor>)api::global_api_server->on_text_sensor_update(entity);
    else if constexpr(std::is_same_v<T,switch_::Switch>)api::global_api_server->on_switch_update(entity);
    else if constexpr(std::is_same_v<T,select::Select>)api::global_api_server->on_select_update(entity);
    else api::global_api_server->on_binary_sensor_update(entity);
  }
#endif
}
void text_value(text_sensor::TextSensor *entity,const std::string &value) {
  if(!entity)return;
  if(value.empty())return; // Preserve the last valid publication.
  if(!entity->has_state() || entity->state!=value)entity->publish_state(value);
}
void binary_value(binary_sensor::BinarySensor *entity,bool valid,bool value) {
  if(!entity)return;
  if(!valid)return;
  if(!entity->has_state() || entity->state!=value)entity->publish_state(value);
}
void AquanextProfile::publish() {
  const uint32_t now=millis();
  for(unsigned i=0;i<5;i++) {
    auto *entity=control_switches_[i];if(!entity)continue;
    const float v=control_value(OPTIMISTIC_CONTROL_IDS[i]);
    if(std::isnan(v))clear_entity(entity);
    else if(!entity->has_state() || entity->state!=(v==1))entity->publish_state(v==1);
  }
  for(unsigned i=0;i<2;i++) {
    auto *entity=control_selects_[i];if(!entity)continue;
    const float v=control_value(OPTIMISTIC_CONTROL_IDS[5+i]);
    const unsigned offset=i; // Heating: 0..2; schedule: 1..2.
    if(std::isnan(v) || v<offset || v>=3)clear_entity(entity);
    else if(!entity->has_state() || entity->active_index().value_or(99)!=unsigned(v)-offset)
      entity->publish_state(size_t(unsigned(v)-offset));
  }
  text_value(weekly_schedule_,schedule_value_);
  text_value(main_board_version_,main_board_version_value_);
  if(error_history_ && core_->startup_reads_complete())text_value(error_history_,error_history_value_);
  for(unsigned i=0;i<14;i++) {
    auto *entity=temperatures_[i];if(!entity)continue;
    const uint16_t id=TEMPERATURE_IDS[i];
    auto *state=core_->cache().get(broadcast_owner(id),id);
    // Raw values remain the last valid samples even if a later read is unavailable.
    if(!state || !state->seen || state->width!=2)continue;
    if(!entity->has_state() || elapsed(now,temperature_published_[i],60000)) {
      entity->publish_state(int16_t(state->raw[0]|(state->raw[1]<<8))/10.0f);
      temperature_published_[i]=now;
    }
  }
  for(unsigned i=0;i<3;i++) {
    auto *entity=energy_[i];if(!entity)continue;
    auto *low=core_->cache().get(0x7c,ENERGY_IDS[i][0]);
    auto *high=core_->cache().get(0x7c,ENERGY_IDS[i][1]);
    if(!low || !high || !low->seen || !high->seen || !low->available || !high->available ||
       low->width!=2 || high->width!=2 || !low->observation || low->observation!=high->observation)continue;
    const uint32_t raw=uint32_t(low->raw[0]) | (uint32_t(low->raw[1])<<8) |
      (uint32_t(high->raw[0])<<16) | (uint32_t(high->raw[1])<<24);
    if(!energy_seen_[i] || energy_raw_[i]!=raw) {
      energy_raw_[i]=raw;energy_seen_[i]=true;
      entity->publish_state(float(double(raw)/360.0));
    }
  }
  const uint16_t installer_ids[]={0x7d26,0x4c2d,0x738e,0x6e8b,0x712b};
  for(unsigned i=0;i<5;i++) {
    const float raw=value(installer_ids[i]);
    if(installer_[i] && !std::isnan(raw)) {
      float v=i==1?raw:raw/10.0f;
      if(i==4) {
        // P32 offers 1..20 days, then 30 days via a distinct upper-range code.
        const unsigned minutes=unsigned(raw);
        if(minutes==28860)v=30;
        else if(minutes>=1440 && minutes<=28800 && minutes%1440==0)v=minutes/1440;
        else {clear_entity(installer_[i]);continue;}
      }
      if(!installer_[i]->has_state() || installer_[i]->state!=v)installer_[i]->publish_state(v);
    }
  }
  auto *on=core_->cache().get(0x77,0xd69a),*mode=core_->cache().get(0x77,0xc29a);
  std::string mode_value;
  if(on && mode && on->seen && mode->seen && on->available && mode->available &&
     on->observation==mode->observation && on->observation!=0 && mode->raw[0]<=3) {
    mode_value=CURRENT_HEATING_MODES[mode->raw[0]].label;
  }
  text_value(business_text_[0],mode_value);
  const auto &error=broadcast_state_[0];
  std::string error_value;
  if(error.seen && error.size>=1 && error.data[0]!=0xff) {
    char raw[16];std::snprintf(raw,sizeof(raw),"%u",error.data[0]);error_value=raw;
    // No runtime error labels or no-fault byte are qualified for Aquanext yet.
  }
  text_value(business_text_[1],error_value);
  const auto &clock=broadcast_state_[1];std::string clock_value;
  if(clock.seen && clock.size>=6 && clock.data[4]>=1 && clock.data[4]<=7)
    clock_value=local_timestamp(2000+clock.data[5],clock.data[3],clock.data[2],clock.data[1],clock.data[0]);
  if(business_text_[2] && !clock_value.empty() && clock.observation!=clock_published_observation_) {
    business_text_[2]->publish_state(clock_value);
    clock_published_observation_=clock.observation;
  }
  const auto &observed=broadcast_state_[2];
  const auto *holiday=holiday_optimistic_?holiday_requested_:observed.data;
  const bool holiday_valid=holiday_optimistic_ || (observed.seen && observed.size==7);
  if(holiday_valid)binary_value(holidays_,true,holiday[0]==3);
  else clear_entity(holidays_);
  std::string end;
  if(holiday_valid && holiday[0]==3)
    end=local_timestamp(2000+holiday[5],holiday[4],holiday[3],holiday[2],holiday[1]);
  if(!end.empty())text_value(business_text_[3],end);
  else clear_entity(business_text_[3]);

#ifdef USE_DATETIME_DATETIME
  // Draft initialization must also use real observations, never optimistic presentation.
  if(holiday_end_ && observed.seen && observed.size==7) {
    if(observed.data[0]==3 && !local_timestamp(2000+observed.data[5],observed.data[4],observed.data[3],observed.data[2],observed.data[1]).empty())
      holiday_end_->observed(2000+observed.data[5],observed.data[4],observed.data[3],observed.data[2],observed.data[1]);
    if(observed.data[0]==0)holiday_end_->stopped();
  }
#endif

}
}
#endif
