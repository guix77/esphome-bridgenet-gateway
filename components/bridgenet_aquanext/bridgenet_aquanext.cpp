// SPDX-License-Identifier: GPL-3.0-only
#include "bridgenet_aquanext.h"
#include "esphome/core/hal.h"
namespace esphome::bridgenet {
void AquanextProfile::frame(const ebus::EBUSDecodedFrame &f,bool response,uint32_t observation) {
  const uint16_t cmd=(f.pb<<8)|f.sb;
  if(response || f.src!=0x77 || f.dst!=0xfe || (cmd!=0x2004 && cmd!=0x2070 && cmd!=0x2071))return;
  auto &state=broadcast_state_[cmd==0x2004?0:cmd==0x2070?1:2];
  state.seen=true;state.received=millis();state.observation=observation;
  state.size=f.data_len<=sizeof(state.data)?f.data_len:0;
  std::copy_n(f.data,state.size,state.data);publish();
}
void AquanextProfile::write_setting(int id,int reg,int value) {
  auto w=encode_setting(reg,value);
  if(reg<0 || reg>65535)w.valid=false;
  if(w.valid && w.width==2) {
    auto *s=core_->cache().get(w.verify_owner,w.reg);
    if(s && s->has_limits && !elapsed(millis(),s->limits_received,60000)) {
      const int low=int16_t(s->limits[0]|(s->limits[1]<<8)), high=int16_t(s->limits[2]|(s->limits[3]<<8));
      if(value<low || value>high){w.valid=false;w.rejection="outside_reported_limits";}
    }
  }
  core_->submit_write(id,w);
}
#ifndef USE_SENSOR
void AquanextProfile::publish() {}
#endif
}
