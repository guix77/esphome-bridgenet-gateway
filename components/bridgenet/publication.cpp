// SPDX-License-Identifier: GPL-3.0-only
#include "bridgenet.h"
#ifdef USE_SENSOR
#include "esp_heap_caps.h"
#include "esphome/core/hal.h"
namespace esphome::bridgenet {
void Research::publish_entities() {
  const uint32_t now=millis();
  auto binary_value=[](auto *entity,bool valid,bool value) {
    if(entity && valid && (!entity->has_state() || entity->state!=value))entity->publish_state(value);
  };
  binary_value(gateway_binary_[0],true,hub_->is_listen_only());
  binary_value(gateway_binary_[1],true,wedged_);
  binary_value(gateway_binary_[2],true,conflict_);
  binary_value(gateway_binary_[3],true,acquisition_.cache.saturated);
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
