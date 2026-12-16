// SPDX-License-Identifier: GPL-3.0-only
#include "bridgenet_aquanext.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"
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
bool AquanextProfile::control_setting(int reg,int value) {
  // Installer-only controls remain available solely through the bounded research API.
  if(reg!=0x0220 && reg!=0x6126 && reg!=0x6226 && reg!=0xde89 && reg!=0x1a21 && reg!=0x0c88 && reg!=0x0b21 && reg!=0xc028 && reg!=0x0b20)return false;
  auto w=encode_setting(reg,value);
  auto *s=core_->cache().get(broadcast_owner(reg),reg);
  if(s && s->has_limits && !elapsed(millis(),s->limits_received,60000) && w.width==2) {
    const int low=int16_t(s->limits[0]|(s->limits[1]<<8)), high=int16_t(s->limits[2]|(s->limits[3]<<8));
    if(value<low || value>high)return false;
  }
  return core_->submit_control(this,w);
}
bool AquanextProfile::control_holidays(bool active,int year,int month,int day,int hour,int minute) {
  if(active && local_timestamp(year,month,day,hour,minute).empty())return false;
  return core_->submit_control(this,encode_holidays(active,year,month,day,hour,minute,0));
}
bool AquanextProfile::confirms(const WriteCommand &w,const ebus::EBUSDecodedFrame &f) const {
  return (w.command==0x2070 || w.command==0x2071) && f.src==0x77 && f.dst==0xfe &&
    ((f.pb<<8)|f.sb)==w.command && f.data_len>=w.len && std::equal(w.data,w.data+w.len,f.data);
}
#ifdef USE_TIME
void AquanextProfile::sync_clock(const ESPTime &now) {
  const auto &clock=broadcast_state_[1];
  if(!now.is_valid() || !clock.fresh(millis(),120000) || clock.size<6 ||
     (clock_attempted_ && !elapsed(millis(),clock_attempt_,300000)))return;
  const auto stamp=local_timestamp(2000+clock.data[5],clock.data[3],clock.data[2],clock.data[1],clock.data[0]);
  if(stamp.empty())return;
  ESPTime observed{};int y,m,d,h,mi;
  if(std::sscanf(stamp.c_str(),"%d-%d-%dT%d:%d",&y,&m,&d,&h,&mi)!=5)return;
  observed.year=y;observed.month=m;observed.day_of_month=d;observed.hour=h;observed.minute=mi;
  observed.recalc_timestamp_utc(false);
  const int64_t drift=int64_t(now.timestamp)-observed.timestamp-uint32_t(millis()-clock.received)/1000;
  if(drift>-120 && drift<120)return;
  if(local_timestamp(now.year,now.month,now.day_of_month,now.hour,now.minute).empty())return;
  if(core_->submit_control(this,encode_clock(now.year,now.month,now.day_of_month,now.hour,now.minute))) {
    clock_attempted_=true;clock_attempt_=millis();
  }
}
#endif
#ifndef USE_SENSOR
void AquanextProfile::publish() {}
#endif
}
