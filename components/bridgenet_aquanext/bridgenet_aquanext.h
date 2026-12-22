// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../bridgenet/bridgenet.h"
#include "aquanext.h"
#include "publication.h"
#include <vector>
#ifdef USE_SENSOR
#include "esphome/components/switch/switch.h"
#include "esphome/components/select/select.h"
#endif
#ifdef USE_TIME
#include "esphome/core/time.h"
#include "esphome/components/time/real_time_clock.h"
#endif
#ifdef USE_DATETIME_DATETIME
#include "holiday_end.h"
#endif
namespace esphome::bridgenet {
constexpr uint16_t OPTIMISTIC_CONTROL_IDS[]={0x0220,0x0c88,0x0b20,0x0b21,0x1a21,0xde89,0xc028};
class AquanextProfile : public Component, public DeviceProfile {
 public:
  void setup() override;
  void set_core(Research *core) {core_=core;core_->set_profile(this);
    for(auto reg:{0x6147,0xd69a,0xc29a})core_->cache().get(0x77,reg,true);
  }
  float get_setup_priority() const override {return setup_priority::BUS-2;}
  // Declarative read-only extensions do not change identity, value or write policy.
  void add_read_register(uint16_t reg) {extra_read_registers_.push_back(reg);}
  bool allowed_read(int dst,int cmd,int reg) const override {
    if(bridgenet::allowed_read(dst,cmd,reg))return true;
    if(dst==0x7c && cmd==0x2000)
      for(auto extra:extra_read_registers_)if(reg==extra)return true;
    return false;
  }
  uint8_t owner_for(uint8_t dst,uint16_t cmd) const override {return bridgenet::owner_for(dst,cmd);}
  uint8_t observation_owner(uint8_t src,uint16_t cmd,uint16_t id) const override {
    return src==0x77 && (cmd==0x2010 || cmd==0x200f || cmd==0x200e) && profile_register(id)?broadcast_owner(id):src;
  }
  bool accepts(uint8_t owner,uint8_t src,uint16_t cmd,uint16_t id) const override {
    return !profile_register(id) || (owner==broadcast_owner(id) &&
      ((src==0x77 && (cmd==0x2010 || cmd==0x200f || cmd==0x200e)) || (src==0x7c && cmd==0x2000)));
  }
  bool valid_value(uint8_t owner,uint16_t id,const uint8_t *raw,unsigned width) const override {
    return !profile_register(id) || owner!=broadcast_owner(id) || valid_profile_value(id,raw,width);
  }
  void frame(const ebus::EBUSDecodedFrame &f,bool response,uint32_t observation) override;
  void publish() override;
  void write_sent(const WriteCommand &w) override;
  void write_finished(const WriteCommand &w) override;
  void write_setting(int id,int reg,int value);
  bool control_setting(int reg,int value);
  bool control_holidays(bool active,int year=0,int month=0,int day=0,int hour=0,int minute=0);
  float value(uint16_t reg) {
    auto *s=core_->cache().get(broadcast_owner(reg),reg);
    if(!s || !s->seen)return NAN;
    return s->width==2?int16_t(s->raw[0]|(s->raw[1]<<8)):s->raw[0];
  }
  float control_value(uint16_t reg) {
    return optimistic_register_==reg?optimistic_value_:value(reg);
  }
  bool allowed_startup_read(uint8_t dst,uint16_t cmd,const uint8_t *data,unsigned len) const override {
    if(dst!=0x7c || cmd!=0x2002)return false;
    return (len==3 && data[0]==0 && data[1]==0 && data[2]==0) ||
           (len==2 && data[0]==4 && data[1]<10);
  }
  bool startup_response(uint8_t dst,uint16_t cmd,const uint8_t *query,unsigned query_len,
                        const uint8_t *data,unsigned len) override;
  bool confirms(const WriteCommand &w,const ebus::EBUSDecodedFrame &f) const override;
#ifdef USE_TIME
  void set_clock_source(time::RealTimeClock *source) {clock_source_=source;}
  bool prepare_control(WriteCommand &command) override;
  void sync_clock(const ESPTime &now);
#ifdef USE_SENSOR
  void publish_clock_status(const ESPTime &now);
#endif
#endif
  void write_clock(int id,int year,int month,int day,int hour,int minute) {core_->submit_write(id,encode_clock(year,month,day,hour,minute));}
  void write_holidays(int id,bool active,int year,int month,int day,int hour,int minute,int flag) {core_->submit_write(id,encode_holidays(active,year,month,day,hour,minute,flag));}
#ifdef USE_SENSOR
  void set_control_switch(unsigned index,switch_::Switch *entity) {control_switches_[index]=entity;}
  void set_control_select(unsigned index,select::Select *entity) {control_selects_[index]=entity;}
  void set_temperature(unsigned index,sensor::Sensor *entity) {temperatures_[index]=entity;}
  void set_business_text(unsigned index,text_sensor::TextSensor *entity) {business_text_[index]=entity;}
  void set_holidays(binary_sensor::BinarySensor *entity) {holidays_=entity;}
  void set_clock_out_of_sync(binary_sensor::BinarySensor *entity) {clock_out_of_sync_=entity;}
  void set_energy(unsigned index,sensor::Sensor *entity) {energy_[index]=entity;}
  void set_weekly_schedule(text_sensor::TextSensor *entity) {weekly_schedule_=entity;}
  void set_error_history(text_sensor::TextSensor *entity) {error_history_=entity;}
  void set_main_board_version(text_sensor::TextSensor *entity) {main_board_version_=entity;}
  void set_installer(unsigned index,sensor::Sensor *entity) {installer_[index]=entity;}
#ifdef USE_DATETIME_DATETIME
  void set_holiday_end(HolidayEnd *entity) {holiday_end_=entity;}
  bool program_holidays() {return holiday_end_ && holiday_end_->program();}
#endif
#endif
 protected:
  // Presentation only; the common write slot permits one pending setting.
  uint16_t optimistic_register_{};
  uint8_t optimistic_value_{};
  std::vector<uint16_t> extra_read_registers_;
  Research *core_{};
  BroadcastState broadcast_state_[3]{};
  void observe_schedule(const uint8_t *data,unsigned len);
  uint64_t schedule_pending_[7]{};
  uint16_t schedule_seen_{};
  std::string schedule_value_;
  char main_board_version_value_[12]{};
  struct ErrorRecord {bool seen{};uint16_t code{};uint8_t year{},month{},day{};};
  ErrorRecord error_records_[10]{};
  char error_history_value_[256]{};
  // HA presentation only. Never insert requested values into observed protocol state.
  bool holiday_optimistic_{};
  uint8_t holiday_requested_[7]{};
  uint32_t clock_attempt_{};bool clock_attempted_{};
  uint32_t clock_last_valid_{},equipment_received_{},clock_missing_attempt_{};
  bool equipment_seen_{},clock_missing_attempted_{};
#ifdef USE_TIME
  time::RealTimeClock *clock_source_{};
  time_t clock_requested_epoch_{};
  uint32_t clock_requested_at_{};
  bool clock_correction_needed(const ESPTime &now) const;
  bool clock_drift(const ESPTime &now,int64_t &drift) const;
#endif
#ifdef USE_SENSOR
  switch_::Switch *control_switches_[5]{};
  select::Select *control_selects_[2]{};
  sensor::Sensor *temperatures_[14]{};
  uint32_t temperature_published_[14]{};
  text_sensor::TextSensor *business_text_[4]{};
  uint32_t clock_published_observation_{};
  binary_sensor::BinarySensor *holidays_{};
  binary_sensor::BinarySensor *clock_out_of_sync_{};
  text_sensor::TextSensor *main_board_version_{};
  text_sensor::TextSensor *error_history_{};
  text_sensor::TextSensor *weekly_schedule_{};
  sensor::Sensor *installer_[5]{};
  sensor::Sensor *energy_[3]{};
  uint32_t energy_raw_[3]{};
  bool energy_seen_[3]{};
#ifdef USE_DATETIME_DATETIME
  HolidayEnd *holiday_end_{};
#endif
#endif
};
}
