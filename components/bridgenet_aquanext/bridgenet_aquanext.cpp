// SPDX-License-Identifier: GPL-3.0-only
#include "bridgenet_aquanext.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"
namespace esphome::bridgenet {
void AquanextProfile::setup() {
  await_homeassistant_timezone();
  clock_last_valid_=millis();
}
bool AquanextProfile::startup_response(uint8_t dst,uint16_t cmd,const uint8_t *query,unsigned query_len,
                                       const uint8_t *data,unsigned len) {
  if(!allowed_startup_read(dst,cmd,query,query_len))return false;
  if(query_len==2) {
    if(len!=11 || data[0]!=0xff || data[1]!=0)return false;
    auto &record=error_records_[query[1]];
    record.seen=true;record.code=data[2]|(uint16_t(data[3])<<8);
    record.year=data[4];record.month=data[5];record.day=data[6];
    size_t used=0;
    for(unsigned i=0;i<10;i++) {
      const auto &r=error_records_[i];char code[8]="?",date[16]="";
      if(r.seen) {
        // Only these three identifiers have local Aquanext IHM correlations.
        if(r.code==0x01a1)std::snprintf(code,sizeof(code),"046");
        else if(r.code==0x01b2)std::snprintf(code,sizeof(code),"053");
        else if(r.code==0x01af)std::snprintf(code,sizeof(code),"334");
        else std::snprintf(code,sizeof(code),"0x%04x",unsigned(r.code));
        if(valid_date(2000+r.year,r.month,r.day))
          std::snprintf(date,sizeof(date)," (%04u-%02u-%02u)",2000u+r.year,unsigned(r.month),unsigned(r.day));
      }
      // Ten entries including their dates fit in HA's 255-character state limit.
      used+=std::snprintf(error_history_value_+used,sizeof(error_history_value_)-used,
                          "%s%u:%s%s",i?" | ":"",i,code,date);
    }
    publish();return true;
  }
  if(len!=16 || data[0]!=0 || data[1]!=0x22 || data[2]!=0)return false;
  std::snprintf(main_board_version_value_,sizeof(main_board_version_value_),"%02u.%02u.%02u",
                unsigned(data[3]),unsigned(data[4]),unsigned(data[5]));
  publish();return true;
}
namespace {
std::string schedule_time(unsigned half_hour) {
  return std::to_string(half_hour/2)+(half_hour%2?"h30":"h");
}
std::string schedule_periods(uint64_t bits) {
  std::string text;
  for(unsigned i=0;i<48;) {
    if(!(bits&(uint64_t(1)<<i))){i++;continue;}
    const unsigned start=i++;
    while(i<48 && (bits&(uint64_t(1)<<i)))i++;
    if(!text.empty())text+=", ";
    text+=schedule_time(start)+"-"+schedule_time(i);
  }
  return text.empty()?"None":text;
}
}
void AquanextProfile::observe_schedule(const uint8_t *data,unsigned len) {
  if(len!=14 || data[1]!=7)return;
  const unsigned day=data[0]&15,half=data[0]>>4;
  if(day>6 || half>1)return;
  uint64_t bits=0;
  for(unsigned i=0;i<24;i++) {
    const unsigned value=(data[2+i/2]>>(4*(i%2)))&15;
    if(value!=0 && value!=5)return;
    if(value==5)bits|=uint64_t(1)<<(half*24+i);
  }
  const uint64_t mask=((uint64_t(1)<<24)-1)<<(half*24);
  schedule_pending_[day]=(schedule_pending_[day]&~mask)|bits;
  schedule_seen_|=uint16_t(1)<<(half*7+day);
  if(schedule_seen_!=0x3fff)return;
  std::string text;bool used[7]{};
  const char *names[]={"Mon","Tue","Wed","Thu","Fri","Sat","Sun"};
  bool identical=true;
  for(unsigned day=1;day<7;day++)if(schedule_pending_[day]!=schedule_pending_[0])identical=false;
  if(identical)text="All days: "+schedule_periods(schedule_pending_[0]);
  else for(unsigned first=0;first<7;first++) {
    if(used[first])continue;
    const uint64_t value=schedule_pending_[(first+1)%7];
    std::string days;
    for(unsigned i=first;i<7;) {
      if(used[i] || schedule_pending_[(i+1)%7]!=value){i++;continue;}
      unsigned end=i;used[i]=true;
      while(end+1<7 && !used[end+1] && schedule_pending_[(end+2)%7]==value)used[++end]=true;
      if(!days.empty())days+=",";
      days+=names[i];if(end>i)days+=std::string("-")+names[end];
      i=end+1;
    }
    if(!text.empty())text+="; ";
    text+=days+": "+schedule_periods(value);
  }
  if(text.size()>255){text.resize(252);text+="...";}
  schedule_value_=text;schedule_seen_=0;publish();
}
void AquanextProfile::frame(const ebus::EBUSDecodedFrame &f,bool response,uint32_t observation) {
  if(f.src==0x77 || f.src==0x7c) {
    equipment_seen_=true;equipment_received_=millis();
  }
  const uint16_t cmd=(f.pb<<8)|f.sb;
  if(!response && f.src==0x77 && f.dst==0xfe && cmd==0x2051) {
    observe_schedule(f.data,f.data_len);return;
  }
  if(response || f.src!=0x77 || f.dst!=0xfe || (cmd!=0x2004 && cmd!=0x2070 && cmd!=0x2071))return;
  // Retain the last usable holiday observation for rollback, including during optimism.
  if(cmd==0x2071 && (f.data_len!=7 || (f.data[0]!=0 && f.data[0]!=3) ||
     (f.data[0]==3 && (!valid_date(2000+f.data[5],f.data[4],f.data[3]) || f.data[2]>23 || f.data[1]>59))))return;
  auto &state=broadcast_state_[cmd==0x2004?0:cmd==0x2070?1:2];
  state.seen=true;state.received=millis();state.observation=observation;
  state.size=f.data_len<=sizeof(state.data)?f.data_len:0;
  std::copy_n(f.data,state.size,state.data);publish();
  if(cmd==0x2070 && state.size>=6 && state.data[0]<60 && state.data[1]<24 &&
     state.data[4]<=7 && valid_date(2000+state.data[5],state.data[3],state.data[2]))
    clock_last_valid_=state.received;
}
void AquanextProfile::write_sent(const WriteCommand &w) {
  if(!w.raw && w.width==1 && w.len==3 && (w.command==0x200e || w.command==0x2020))
    for(auto reg:OPTIMISTIC_CONTROL_IDS)if(w.reg==reg) {
      optimistic_register_=reg;optimistic_value_=w.data[2];publish();return;
    }
  if(w.raw || w.command!=0x2071 || w.len!=7)return;
  std::copy_n(w.data,7,holiday_requested_);holiday_optimistic_=true;publish();
}
void AquanextProfile::write_finished(const WriteCommand &w) {
  if(!w.raw && w.reg && w.reg==optimistic_register_) {
    optimistic_register_=0;publish();
  }
  if(w.raw || w.command!=0x2071)return;
  holiday_optimistic_=false;publish();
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
  if(f.src!=0x77 || f.dst!=0xfe || ((f.pb<<8)|f.sb)!=w.command)return false;
  if(w.command==0x2071) {
    if(w.len!=7 || f.data_len!=7)return false;
    if(w.data[0]==0) {
      const bool zeros=std::all_of(f.data,f.data+7,[](uint8_t v){return v==0;});
      const bool stopped=f.data[0]==0 && std::all_of(f.data+1,f.data+7,[](uint8_t v){return v==0xff;});
      return zeros || stopped;
    }
    return std::equal(w.data,w.data+7,f.data);
  }
  return w.command==0x2070 && f.data_len>=w.len && std::equal(w.data,w.data+w.len,f.data);
}
#ifdef USE_TIME
static constexpr int64_t CLOCK_SYNC_TOLERANCE_SECONDS=120;
bool AquanextProfile::clock_drift(const ESPTime &now,int64_t &drift) const {
  const auto &clock=broadcast_state_[1];
  if(!now.is_valid() || !clock.fresh(millis(),120000) || clock.size<6 ||
     clock.data[4]>7)return false;
  time_t observed{};
  if(!local_epoch(2000+clock.data[5],clock.data[3],clock.data[2],clock.data[1],clock.data[0],observed))return false;
  drift=int64_t(now.timestamp)-observed-uint32_t(millis()-clock.received)/1000;
  return true;
}
#ifdef USE_SENSOR
void AquanextProfile::publish_clock_status(const ESPTime &now) {
  if(!clock_out_of_sync_)return;
  int64_t drift{};
  const bool missing=elapsed(millis(),clock_last_valid_,300000);
  if(!missing && !clock_drift(now,drift))return;
  const bool problem=missing || drift<=-CLOCK_SYNC_TOLERANCE_SECONDS || drift>=CLOCK_SYNC_TOLERANCE_SECONDS;
  if(!clock_out_of_sync_->has_state() || clock_out_of_sync_->state!=problem)
    clock_out_of_sync_->publish_state(problem);
}
#endif
void AquanextProfile::sync_clock(const ESPTime &now) {
  if(!now.is_valid())return;
  if(clock_attempted_ && !elapsed(millis(),clock_attempt_,300000))return;
  if(elapsed(millis(),clock_last_valid_,300000) && clock_missing_attempted_ &&
     !elapsed(millis(),clock_missing_attempt_,3600000))return;
  if(!clock_correction_needed(now))return;
  // Always derive the local fields from the UTC epoch under the current rules.
  const auto local=ESPTime::from_epoch_local(now.timestamp);
  clock_requested_epoch_=now.timestamp;clock_requested_at_=millis();
  int64_t drift{};clock_drift(now,drift);
  const bool missing=elapsed(millis(),clock_last_valid_,300000);
  if(core_->submit_control(this,encode_clock(local.year,local.month,local.day_of_month,local.hour,local.minute))) {
    const std::string reason=missing?"no valid device clock for at least 5 minutes":
      "clock drift (HA - device): "+std::to_string(drift)+" s";
    ESP_LOGI("bridgenet_aquanext","Clock synchronization queued: %04d-%02d-%02d %02d:%02d local; %s",
             local.year,local.month,local.day_of_month,local.hour,local.minute,reason.c_str());
    clock_attempted_=true;clock_attempt_=millis();
    if(missing){clock_missing_attempted_=true;clock_missing_attempt_=millis();}
  }
}
bool AquanextProfile::clock_correction_needed(const ESPTime &now) const {
  if(!now.is_valid() || !local_timezone_ready())return false;
  int64_t drift{};
  const bool missing=elapsed(millis(),clock_last_valid_,300000);
  if(missing) {
    if(!equipment_seen_ || elapsed(millis(),equipment_received_,120000))return false;
  } else if(!clock_drift(now,drift) ||
            (drift>-CLOCK_SYNC_TOLERANCE_SECONDS && drift<CLOCK_SYNC_TOLERANCE_SECONDS))return false;
  const auto local=ESPTime::from_epoch_local(now.timestamp);
  return !local_timestamp(local.year,local.month,local.day_of_month,local.hour,local.minute).empty();
}
bool AquanextProfile::prepare_control(WriteCommand &command) {
  if(command.command!=0x2070)return true;
  // YAML supplies the live HA clock. Native callers without one use the epoch
  // given at admission, advanced only by monotonic elapsed time.
  const auto now=clock_source_?clock_source_->now():
    ESPTime::from_epoch_local(clock_requested_epoch_+uint32_t(millis()-clock_requested_at_)/1000);
  if(!clock_correction_needed(now))return false;
  const auto local=ESPTime::from_epoch_local(now.timestamp);
  command=encode_clock(local.year,local.month,local.day_of_month,local.hour,local.minute);
  return command.valid;
}
#endif
#ifndef USE_SENSOR
void AquanextProfile::publish() {}
#endif
}
