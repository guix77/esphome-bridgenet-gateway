#include "bridgenet.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#include "esp_heap_caps.h"

#ifdef USE_ESP32
#include "driver/gpio.h"
#include "driver/uart.h"
#endif

namespace esphome::bridgenet {
void Research::enqueue(Event &e) { e.seq = ++seq_; e.ms = millis(); events_.push(e); }
void Research::event(const char *kind, const char *status, int32_t id) {
  Event e; e.kind = kind; e.status = status; e.request_id = id; enqueue(e);
}
void Research::setup() {
  boot_ = random_uint32();
  hub_->set_listen_only(true);
  hub_->add_on_frame_callback([this](const auto &f) { frame(f, false); });
  hub_->add_on_response_callback([this](const auto &f) { frame(f, true); });
  event("boot", "passive");
}
void Research::capture(bool tx, const std::vector<uint8_t> &bytes) {
  for (size_t offset = 0; offset < bytes.size(); offset += 32) {
    Event e; e.kind = "uart"; e.status = tx ? "tx" : "rx";
    e.len = std::min<size_t>(32, bytes.size() - offset);
    std::copy_n(bytes.data() + offset, e.len, e.data); enqueue(e);
  }
}
void Research::frame(const ebus::EBUSDecodedFrame &f, bool response) {
  if (!response && f.src == hub_->get_address()) {
    conflict_ = true; session_ms_ = 0; hub_->set_listen_only(true);
    event("session", "address_conflict");
  }
  Event e; e.kind = response ? "response" : "frame"; e.status = "crc_valid";
  e.src=f.src; e.dst=f.dst; e.pb=f.pb; e.sb=f.sb; e.len=f.data_len;
  std::copy_n(f.data, e.len, e.data);
  if (busy_ && !pending_transport_ && !response && f.dst == 0xfe &&
      broadcast_candidate(command_, reg_, f.pb, f.sb, f.data, f.data_len)) {
    e.request_id = request_id_; e.status = "broadcast_candidate";
    // Keep window open: multiple candidates must remain visible.
  }
  if (response) {
    e.reply=true;
    if(have_frame_ && last_frame_.src==f.dst && last_frame_.dst==f.src &&
       last_frame_.pb==f.pb && last_frame_.sb==f.sb) {
      e.query_len=last_frame_.data_len;
      std::copy_n(last_frame_.data,e.query_len,e.query);
    }
    have_frame_=false;
  } else { last_frame_=f; have_frame_=true; }
  enqueue(e);
}
void Research::session(int seconds) {
  if (seconds == 0) {
    session_ms_=0; hub_->set_listen_only(true);
    // Upstream has no queue cancellation. A queued request locks rearming.
    if (pending_transport_) wedged_=true;
    event("session", "disabled"); return;
  }
  if (!allow_active_reads_ || seconds < 1 || seconds > 300 || conflict_ || wedged_ || busy_) {
    event("session", "rejected"); return;
  }
  session_start_=millis(); session_ms_=uint32_t(seconds)*1000;
  hub_->set_listen_only(false); event("session", "armed");
}
void Research::read_register(int id, int dst, int cmd, int reg) {
  const uint32_t now=millis();
  if (id < 0 || !allowed_read(dst,cmd,reg) || !session_ms_ ||
      elapsed(now,session_start_,session_ms_) || hub_->is_listen_only() ||
      busy_ || wedged_ || !elapsed(now,last_read_,5000)) {
    event("request", "rejected", id); return;
  }
  busy_=true; pending_transport_=true; request_id_=id; command_=cmd; reg_=reg;
  started_=last_read_=now;
  std::vector<uint8_t> data{uint8_t(reg>>8),uint8_t(reg)};
  event("request", "accepted", id);
  if (!hub_->send_request(dst,cmd>>8,cmd&255,data,[this,dst](bool success,const ebus::EBUSResponse &r) {
    pending_transport_=false;
    if (!success || dst != 0xfe) {
      Event e; e.kind="result"; e.status=success ? "ok" : "transport_failed";
      e.request_id=request_id_; e.src=r.src; e.dst=r.dst; e.pb=r.pb; e.sb=r.sb;
      e.len=std::min<size_t>(32,r.data.size()); std::copy_n(r.data.data(),e.len,e.data);
      if(success) {
        e.reply=true;e.query_len=2;e.query[0]=uint8_t(reg_>>8);e.query[1]=uint8_t(reg_);
        e.pb=uint8_t(command_>>8);e.sb=uint8_t(command_);
      }
      enqueue(e); busy_=false;
    } else { event("result","broadcast_sent",request_id_); }
  })) {
    busy_=pending_transport_=false; event("result","queue_rejected",id);
  }
}
void Research::stats() { event("stats", "snapshot"); }
void Research::emit_stats(const Event &e) {
  // Fixed, bounded diagnostic record; no secret values.
  ESP_LOGI("bn", "BN {\"v\":1,\"boot\":%u,\"seq\":%u,\"ms\":%u,\"kind\":\"stats\",\"passive\":%s,\"busy\":%s,\"wedged\":%s,\"dropped\":%u,\"ok\":%u,\"failed\":%u,\"bus_lost\":%u,\"crc_errors\":%u,\"frames\":%u,\"responses\":%u,\"rx_bytes\":%u,\"peers\":%u,\"heap\":%u,\"heap_min\":%u,\"largest_block\":%u}",
    (unsigned)boot_,(unsigned)e.seq,(unsigned)e.ms,hub_->is_listen_only()?"true":"false",busy_?"true":"false",wedged_?"true":"false",
    (unsigned)events_.dropped(),(unsigned)hub_->get_stat_success(),(unsigned)hub_->get_stat_failed(),
    (unsigned)hub_->get_stat_bus_lost(),(unsigned)hub_->get_stat_crc_errors(),(unsigned)hub_->get_stat_frames_seen(),
    (unsigned)hub_->get_stat_responses_seen(),(unsigned)hub_->get_stat_rx_bytes(),(unsigned)hub_->get_peer_count(),
    (unsigned)heap_caps_get_free_size(MALLOC_CAP_8BIT),(unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT),
    (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
}
void Research::loop() {
  const uint32_t now=millis();
  if (session_ms_ && elapsed(now,session_start_,session_ms_)) session(0);
  if (busy_ && elapsed(now,started_,10000)) {
    if (pending_transport_) { wedged_=true; session_ms_=0; hub_->set_listen_only(true); }
    event("result",pending_transport_?"transport_deadline_reboot_required":"broadcast_window_closed",request_id_);
    busy_=false;
  }
  // One short flush per iteration; never log or delay inside UART callbacks.
  Event e;
  if (events_.pop(e)) {
    if (std::strcmp(e.kind, "stats") == 0) { emit_stats(e); return; }
    char hex[65]; for (size_t i=0;i<e.len;i++) std::snprintf(hex+2*i,3,"%02x",e.data[i]); hex[2*e.len]=0;
    char decoded[700]="null";
    if(std::strcmp(e.kind,"frame")==0 || e.reply) {
      const auto d=decode((e.pb<<8)|e.sb,e.reply?e.query:e.data,e.reply?e.query_len:e.len,
                          e.data,e.len,e.reply);
      size_t used=std::snprintf(decoded,sizeof(decoded),"{\"status\":\"%s\",\"consumed\":%u,\"entries\":[",d.status,d.consumed);
      for(unsigned i=0;i<d.count;i++) {
        const auto &r=d.registers[i];
        used+=std::snprintf(decoded+used,sizeof(decoded)-used,"%s[%u,%u,%u,%d,%u,%u,%u]",i?",":"",
          r.id,r.offset,r.width,r.has_flag?int(r.flag):-1,unsigned(r.limits),unsigned(r.available),unsigned(r.request));
      }
      std::snprintf(decoded+used,sizeof(decoded)-used,"]}");
    }
    char query[65];for(size_t i=0;i<e.query_len;i++)std::snprintf(query+2*i,3,"%02x",e.query[i]);query[2*e.query_len]=0;
    ESP_LOGI("bn", "BN {\"v\":1,\"boot\":%u,\"seq\":%u,\"ms\":%u,\"kind\":\"%s\",\"status\":\"%s\",\"request_id\":%d,\"src\":%u,\"dst\":%u,\"pb\":%u,\"sb\":%u,\"hex\":\"%s\",\"query\":\"%s\",\"decoded\":%s}",
      (unsigned)boot_,(unsigned)e.seq,(unsigned)e.ms,e.kind,e.status,(int)e.request_id,e.src,e.dst,e.pb,e.sb,hex,query,decoded);
  }
  if (elapsed(now,last_stats_,10000)) { last_stats_=now; stats(); }
}
}

namespace esphome::bridgenet {
void Research::hardware(int uart_num) {
#ifdef USE_ESP32
  uint32_t baud=0; uart_word_length_t bits; uart_parity_t parity; uart_stop_bits_t stop;
  const auto port=static_cast<uart_port_t>(uart_num);
  if (uart_get_baudrate(port,&baud)!=ESP_OK || uart_get_word_length(port,&bits)!=ESP_OK ||
      uart_get_parity(port,&parity)!=ESP_OK || uart_get_stop_bits(port,&stop)!=ESP_OK) {
    event("hardware","driver_read_failed"); return;
  }
  // Enable only the input observation path: output/UART routing stays unchanged.
  gpio_input_enable(GPIO_NUM_15);
  Event e; e.kind="hardware"; e.status="driver_and_digital_pad_sample"; e.len=8;
  for(int i=0;i<4;i++) e.data[i]=uint8_t(baud>>(8*i));
  e.data[4]=uint8_t(bits);e.data[5]=uint8_t(parity);e.data[6]=uint8_t(stop);
  e.data[7]=uint8_t(gpio_get_level(GPIO_NUM_15));enqueue(e);
#else
  (void)uart_num;
#endif
}
}
