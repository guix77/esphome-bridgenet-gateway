#pragma once
#include "esphome/core/component.h"
#include "esphome/components/ebus/ebus.h"
#include "research_core.h"
#include "decoder.h"
#include "acquisition.h"
#include "profile.h"
#include <string>
#ifdef USE_SENSOR
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#endif

namespace esphome::bridgenet {
class Research : public Component {
 public:
  void set_hub(ebus::EBUSHub *hub) { hub_ = hub; }
  float get_setup_priority() const override { return setup_priority::BUS - 1; }
  void setup() override;
  void loop() override;
  void capture(bool tx, const std::vector<uint8_t> &bytes);
  void session(int seconds);
  void resume_acquisition();
  void read_register(int request_id, int destination, int command, int reg);
  void read_cached(int id,int destination,int command,int reg,int max_age_ms,bool force);
  void write_session(int seconds);
  void submit_write(int id,const WriteCommand &command);
  bool submit_control(const DeviceProfile *profile,const WriteCommand &command);
  void transaction(int id,int destination,int command,const std::string &payload,
                   int response_source,int response_command,const std::string &prefix,int response_timeout_ms);
  void set_profile(DeviceProfile *profile) {profile_=profile;acquisition_.profile=profile;acquisition_.cache.profile=profile;}
  RegisterCache &cache() {return acquisition_.cache;}
  void add_startup_read(int dst,int command,const std::string &payload);
  bool startup_reads_complete() const {
    for(const auto &read:acquisition_.startup_reads)if(read.used && !read.done)return false;
    return true;
  }
  void cache_snapshot(int max_age_ms=60000);
  void set_min_request_interval(uint32_t value) {
    if(value<1 || value>3600000){config_valid_=false;return;}
    acquisition_.min_interval=value;
    if(hub_)hub_->set_rate_limit(1000.0f/value,1000.0f/value,60000);
  }
  void set_transport_timeout(uint32_t value) { transport_timeout_=value; }
  void set_queue_timeout(uint32_t value) { acquisition_.queue_timeout=value; }
  void set_write_confirmation_timeout(uint32_t value) { write_confirmation_timeout_=value; }
  void set_allow_writes(bool value) { allow_writes_=value; }
  void set_group_reads(bool value) { acquisition_.grouping=value; }
  void add_poll(int dst,int cmd,int reg,uint32_t interval,uint32_t max_age,uint32_t timeout,int retries,bool prefer,bool after_startup=false) {
    if(!acquisition_.add_poll(dst,cmd,reg,interval,max_age,timeout,retries,prefer,after_startup))config_valid_=false;
  }
  void add_pair_poll(int dst,int cmd,int reg,int second,uint32_t interval,uint32_t max_age,uint32_t timeout,int retries,bool prefer,bool after_startup=false) {
    if(!acquisition_.add_pair_poll(dst,cmd,reg,second,interval,max_age,timeout,retries,prefer,after_startup))config_valid_=false;
  }
#ifdef USE_SENSOR
  void set_gateway_sensor(unsigned index,sensor::Sensor *entity) {gateway_sensors_[index]=entity;}
  void set_gateway_binary(unsigned index,binary_sensor::BinarySensor *entity) {gateway_binary_[index]=entity;}
#endif
  void stats();
  void hardware(int uart_num);
  void set_allow_active_reads(bool value) { allow_active_reads_ = value; }
  void set_continuous_acquisition(bool value) { continuous_acquisition_ = value; }
 protected:
  struct Event {
    const char *kind{""};
    const char *status{""};
    const char *detail{""};
    int16_t flag{-1};
    bool seen{},available{},limits{};
    uint32_t seq{0}, ms{0};
    int32_t request_id{-1};
    uint8_t src{0}, dst{0}, pb{0}, sb{0}, len{0};
    uint8_t data[32]{};
    uint8_t query[32]{}, query_len{0};
    bool reply{false};
    uint32_t observed{},limits_observed{},attempted{},failed_at{},failures{};
  };
  void event(const char *kind, const char *status, int32_t request_id = -1);
  void frame(const ebus::EBUSDecodedFrame &frame, bool response);
  void enqueue(Event &event);
  bool armed() const;
  bool normal_acquisition() const;
  bool acquiring() const;
  void close_session(bool pause_normal);
  bool control_verification(int index) const;
  void dispatch();
  void finish_read(const char *status,bool failed);
  void observe(uint8_t owner,uint8_t source,uint16_t cmd,const Decoded &decoded,const uint8_t *body,uint32_t observation=0);
  void finish_write(const char *status);
  void finish_confirmation(const char *status);
  void write_event(const char *kind,const char *status,int id,const WriteCommand &command,const char *detail="");
  void check_write_confirmation(uint16_t cmd);
  void publish_entities();
  DeviceProfile *profile_{nullptr};
#ifdef USE_SENSOR
  uint32_t gateway_published_{};
  bool gateway_seen_{};
  sensor::Sensor *gateway_sensors_[7]{};
  binary_sensor::BinarySensor *gateway_binary_[4]{};
#endif
  uint32_t observation_id_{};
  Acquisition acquisition_;
  unsigned cache_cursor_{MAX_CACHE_ENTRIES+1};
  uint32_t cache_max_age_{60000};
  void emit_cache_entry();
  int active_job_{-1};
  uint32_t transport_timeout_{10000},write_confirmation_timeout_{30000},last_sent_{0};
  bool sent_{false},allow_writes_{false},config_valid_{true};
  uint32_t write_session_start_{0},write_session_ms_{0},write_sent_{0};
  struct PendingWrite {WriteCommand command{};int id{-1};bool used{},started{},awaiting{},candidate{},control{};uint32_t queued{},baseline_revision{};} write_, confirmation_;
  uint32_t confirmation_sent_{};
  unsigned explicit_streak_{0};
  int control_id_{0x70000000};
  void emit_stats(const Event &event);
  ebus::EBUSHub *hub_{nullptr};
  ebus::EBUSDecodedFrame last_frame_{};
  bool have_frame_{false};
  BoundedQueue<Event, 64> events_;
  uint32_t boot_{0}, seq_{0}, session_start_{0}, session_ms_{0}, started_{0}, last_stats_{0};
  bool allow_active_reads_{false};
  bool continuous_acquisition_{false},normal_paused_{false};
  bool busy_{false}, pending_transport_{false}, conflict_{false}, wedged_{false};
};
}
