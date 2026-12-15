#pragma once
#include "esphome/core/component.h"
#include "esphome/components/ebus/ebus.h"
#include "research_core.h"
#include "decoder.h"
#include "acquisition.h"
#include "publication.h"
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
  void write_setting(int id,int reg,int value);
  void write_clock(int id,int year,int month,int day,int hour,int minute);
  void write_holidays(int id,bool active,int year,int month,int day,int hour,int minute,int flag);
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
  void add_poll(int dst,int cmd,int reg,uint32_t interval,uint32_t max_age,uint32_t timeout,int retries,bool prefer) {
    if(!acquisition_.add_poll(dst,cmd,reg,interval,max_age,timeout,retries,prefer))config_valid_=false;
  }
#ifdef USE_SENSOR
  void set_temperature(unsigned index,sensor::Sensor *entity) {temperatures_[index]=entity;}
  void set_business_text(unsigned index,text_sensor::TextSensor *entity) {business_text_[index]=entity;}
  void set_holidays(binary_sensor::BinarySensor *entity) {holidays_=entity;}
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
  void dispatch();
  void finish_read(const char *status,bool failed);
  void observe(uint8_t owner,uint8_t source,uint16_t cmd,const Decoded &decoded,const uint8_t *body,uint32_t observation=0);
  void submit_write(int id,const WriteCommand &command);
  void finish_write(const char *status);
  void check_write_confirmation(uint16_t cmd);
  void publish_entities();
  BroadcastState broadcast_state_[3]{}; // 2004 error, 2070 clock, 2071 holidays.
#ifdef USE_SENSOR
  sensor::Sensor *temperatures_[14]{};
  uint32_t temperature_published_[14]{};
  text_sensor::TextSensor *business_text_[4]{}; // mode, raw error, clock, holiday end.
  uint32_t clock_published_observation_{};
  binary_sensor::BinarySensor *holidays_{};
  uint32_t gateway_published_{};
  bool gateway_seen_{};
  sensor::Sensor *gateway_sensors_[7]{};
  binary_sensor::BinarySensor *gateway_binary_[3]{};
#endif
  uint32_t observation_id_{};
  Acquisition acquisition_;
  int active_job_{-1};
  uint32_t transport_timeout_{10000},write_confirmation_timeout_{30000},last_sent_{0};
  bool sent_{false},allow_writes_{false},config_valid_{true};
  uint32_t write_session_start_{0},write_session_ms_{0},write_sent_{0};
  struct PendingWrite {WriteCommand command{};int id{-1};bool used{},started{},awaiting{};uint32_t queued{},baseline_revision{};} write_;
  unsigned explicit_streak_{0};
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
