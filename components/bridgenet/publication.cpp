// SPDX-License-Identifier: GPL-3.0-only
#include "bridgenet.h"
#include "error_labels.h"
#include <type_traits>
#ifdef USE_SENSOR
#include "esp_heap_caps.h"
#include "esphome/core/hal.h"
#ifdef USE_API
#include "esphome/components/api/api_server.h"
#endif
namespace esphome::bridgenet {
// EntityBase clears local state, then native API publishes missing_state=true.
// Used only for an explicit withdrawal, such as a confirmed holiday stop.
template<typename T> void clear_entity(T *entity) {
  if(!entity || !entity->has_state())return;
  entity->set_has_state(false);
#ifdef USE_API
  if(api::global_api_server) {
    if constexpr(std::is_same_v<T,sensor::Sensor>)api::global_api_server->on_sensor_update(entity);
    else if constexpr(std::is_same_v<T,text_sensor::TextSensor>)api::global_api_server->on_text_sensor_update(entity);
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
void Research::publish_entities() {
  const uint32_t now=millis();
  for(unsigned i=0;i<14;i++) {
    auto *entity=temperatures_[i];if(!entity)continue;
    const uint16_t id=TEMPERATURE_IDS[i];
    auto *state=acquisition_.cache.get(broadcast_owner(id),id);
    // Raw values remain the last valid samples even if a later read is unavailable.
    if(!state || !state->seen || state->width!=2)continue;
    if(!entity->has_state() || elapsed(now,temperature_published_[i],60000)) {
      entity->publish_state(int16_t(state->raw[0]|(state->raw[1]<<8))/10.0f);
      temperature_published_[i]=now;
    }
  }
  auto *on=acquisition_.cache.get(0x77,0xd69a),*mode=acquisition_.cache.get(0x77,0xc29a);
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
    if(const auto *label=legacy_error_label(error.data[0]))error_value+=std::string(": ")+label;
  }
  text_value(business_text_[1],error_value);
  const auto &clock=broadcast_state_[1];std::string clock_value;
  if(clock.seen && clock.size>=6 && clock.data[4]>=1 && clock.data[4]<=7)
    clock_value=local_timestamp(2000+clock.data[5],clock.data[3],clock.data[2],clock.data[1],clock.data[0]);
  if(business_text_[2] && !clock_value.empty() && clock.observation!=clock_published_observation_) {
    business_text_[2]->publish_state(clock_value);
    clock_published_observation_=clock.observation;
  }
  const auto &holiday=broadcast_state_[2];
  const bool holiday_valid=holiday.seen && holiday.size==7 && (holiday.data[0]==0 || holiday.data[0]==3);
  binary_value(holidays_,holiday_valid,holiday_valid && holiday.data[0]==3);
  std::string end;
  if(holiday_valid && holiday.data[0]==3)
    end=local_timestamp(2000+holiday.data[5],holiday.data[4],holiday.data[3],holiday.data[2],holiday.data[1]);
  text_value(business_text_[3],end);
  if(holiday_valid && holiday.data[0]==0)clear_entity(business_text_[3]);
  binary_value(gateway_binary_[0],true,hub_->is_listen_only());
  binary_value(gateway_binary_[1],true,wedged_);
  binary_value(gateway_binary_[2],true,conflict_);
  if(!gateway_seen_ || elapsed(now,gateway_published_,60000)) {
    const float values[]={float(hub_->get_stat_crc_errors()),float(hub_->get_stat_bus_lost()),
      float(hub_->get_stat_failed()),float(events_.dropped()),float(heap_caps_get_free_size(MALLOC_CAP_8BIT)),
      float(heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT)),float(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT))};
    for(unsigned i=0;i<7;i++)if(gateway_sensors_[i])gateway_sensors_[i]->publish_state(values[i]);
    gateway_seen_=true;gateway_published_=now;
  }
}
}
#endif
