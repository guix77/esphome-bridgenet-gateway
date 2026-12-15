#pragma once
#include "esphome/core/component.h"
#include "esphome/components/ebus/ebus.h"
#include "research_core.h"
#include "decoder.h"

namespace esphome::bridgenet {
class Research : public Component {
 public:
  void set_hub(ebus::EBUSHub *hub) { hub_ = hub; }
  float get_setup_priority() const override { return setup_priority::BUS - 1; }
  void setup() override;
  void loop() override;
  void capture(bool tx, const std::vector<uint8_t> &bytes);
  void session(int seconds);
  void read_register(int request_id, int destination, int command, int reg);
  void stats();
  void hardware(int uart_num);
  void set_allow_active_reads(bool value) { allow_active_reads_ = value; }
 protected:
  struct Event {
    const char *kind{""};
    const char *status{""};
    uint32_t seq{0}, ms{0};
    int32_t request_id{-1};
    uint8_t src{0}, dst{0}, pb{0}, sb{0}, len{0};
    uint8_t data[32]{};
    uint8_t query[32]{}, query_len{0};
    bool reply{false};
  };
  void event(const char *kind, const char *status, int32_t request_id = -1);
  void frame(const ebus::EBUSDecodedFrame &frame, bool response);
  void enqueue(Event &event);
  void emit_stats(const Event &event);
  ebus::EBUSHub *hub_{nullptr};
  ebus::EBUSDecodedFrame last_frame_{};
  bool have_frame_{false};
  BoundedQueue<Event, 64> events_;
  uint32_t boot_{0}, seq_{0}, session_start_{0}, session_ms_{0}, last_read_{0}, started_{0}, last_stats_{0};
  bool allow_active_reads_{false};
  bool busy_{false}, pending_transport_{false}, conflict_{false}, wedged_{false};
  int32_t request_id_{-1};
  int command_{0}, reg_{0};
};
}
