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
  if(continuous_acquisition_ && !allow_active_reads_)config_valid_=false;
  if(!config_valid_){ESP_LOGE("bn","%s","Invalid or duplicate poll tuple");mark_failed();return;}
  for(const auto &p:acquisition_.polls)if(p.used) {
    for(unsigned n=0;n<p.count;n++) {
      const auto reg=n?p.second:p.reg;
      if((profile_ && !profile_->allowed_read(p.dst,p.command,reg)) ||
         !acquisition_.cache.get(acquisition_.owner_for(p.dst,p.command),reg,true)) {
        config_valid_=false;mark_failed();return;
      }
    }
  }
  for(const auto &s:acquisition_.startup_reads)if(s.used &&
    (!profile_ || s.dst==hub_->get_address() || !profile_->allowed_startup_read(s.dst,s.command,s.data,s.len))) {
    config_valid_=false;ESP_LOGE("bn","%s","Unapproved startup read");mark_failed();return;
  }
  const float rate=1000.0f/acquisition_.min_interval;
  hub_->set_rate_limit(rate,rate,60000);
  float requested_rate=0;
  for(const auto &p:acquisition_.polls)if(p.used && p.interval)requested_rate+=1000.0f/p.interval;
  if(requested_rate>rate)ESP_LOGW("bn","%s","Polling intervals exceed request budget; deadlines may slip");
  hub_->add_on_frame_callback([this](const auto &f) { frame(f, false); });
  hub_->add_on_response_callback([this](const auto &f) { frame(f, true); });
  hub_->set_listen_only(!normal_acquisition());
  event("boot", normal_acquisition()?"continuous":"passive");
}
void Research::capture(bool tx, const std::vector<uint8_t> &bytes) {
  for (size_t offset = 0; offset < bytes.size(); offset += 32) {
    Event e; e.kind = "uart"; e.status = tx ? "tx" : "rx";
    e.len = std::min<size_t>(32, bytes.size() - offset);
    std::copy_n(bytes.data() + offset, e.len, e.data); enqueue(e);
  }
}
void Research::frame(const ebus::EBUSDecodedFrame &f, bool response) {
  const uint32_t observation=++observation_id_;
  if (!response && f.src == hub_->get_address()) {
    conflict_ = true; session(0);
    event("session", "address_conflict");
  }
  Event e; e.kind = response ? "response" : "frame"; e.status = "crc_valid";
  e.src=f.src; e.dst=f.dst; e.pb=f.pb; e.sb=f.sb; e.len=f.data_len;
  std::copy_n(f.data, e.len, e.data);
  const uint16_t cmd=(f.pb<<8)|f.sb;
  // Raw/frame logging is unconditional; profile policy only affects semantic state.
  if(!response && (cmd==0x2010 || cmd==0x200f || cmd==0x200e)) {
    const auto decoded=decode(cmd,f.data,f.data_len);
    if(std::strcmp(decoded.status,"ok")==0)for(unsigned i=0;i<decoded.count;i++) {
      Decoded one;one.count=1;one.registers[0]=decoded.registers[i];
      const auto id=one.registers[0].id;
      observe(profile_?profile_->observation_owner(f.src,cmd,id):f.src,f.src,cmd,one,f.data,observation);
    }
    if(active_job_>=0 && !pending_transport_) {
      auto &job=acquisition_.jobs[active_job_];
      const bool usable=std::strcmp(decoded.status,"ok")==0 ||
                        (std::strcmp(decoded.status,"unknown_width")==0 && f.data_len>2);
      if(!elapsed(millis(),started_,job.timeout) && usable &&
         broadcast_candidate(job.command,job.ids[0],f.pb,f.sb,f.data,f.data_len)) {
        job.candidate=true;
        for(unsigned i=0;i<job.waiter_count;i++) {
          if(i==0){e.request_id=job.waiters[i];e.status="broadcast_candidate";}
          else {Event candidate=e;candidate.kind="candidate";candidate.request_id=job.waiters[i];enqueue(candidate);}
        }
      }
    }
  }
  if(write_.used && write_.awaiting && write_.command.raw) {
    const auto &w=write_.command;
    if(w.response_command>=0 && cmd==w.response_command &&
       (w.response_source<0 || f.src==w.response_source) && f.src!=hub_->get_address() &&
       !elapsed(millis(),write_sent_,w.response_timeout) && f.data_len>=w.response_prefix_len &&
       std::equal(w.response_prefix,w.response_prefix+w.response_prefix_len,f.data)) {
      write_.candidate=true;
      Event match=e;match.kind="transaction_result";match.status="candidate";match.request_id=write_.id;enqueue(match);
    }
  }
  if (response) {
    e.reply=true;
    if(have_frame_ && last_frame_.src==f.dst && last_frame_.dst==f.src &&
       last_frame_.pb==f.pb && last_frame_.sb==f.sb) {
      e.query_len=last_frame_.data_len;
      std::copy_n(last_frame_.data,e.query_len,e.query);
      const auto decoded=decode(cmd,e.query,e.query_len,f.data,f.data_len,true);
      if(cmd==0x2000 || cmd==0x2001)observe(f.src,f.src,cmd,decoded,f.data,observation);
    }
    have_frame_=false;
  } else { last_frame_=f; have_frame_=true; }
  enqueue(e);
  if(profile_)profile_->frame(f,response,observation);
  if(!response && profile_ && confirmation_.used &&
     !elapsed(millis(),confirmation_sent_,confirmation_.command.confirmation_timeout) &&
     profile_->confirms(confirmation_.command,f))finish_confirmation("confirmed");
  if(!response && profile_ && write_.used && write_.awaiting && !write_.command.raw &&
     !elapsed(millis(),write_sent_,write_confirmation_timeout_) && profile_->confirms(write_.command,f))finish_write("confirmed");
}
void Research::session(int seconds) {
  if (seconds == 0) {
    close_session(true);return;
  }
  const bool normal_pending=normal_acquisition() && active_job_>=0 && acquisition_.jobs[active_job_].periodic;
  if (!config_valid_ || !allow_active_reads_ || seconds < 1 || seconds > 300 || conflict_ || wedged_ || (busy_ && !normal_pending)) {
    event("session", "rejected"); return;
  }
  session_start_=millis(); session_ms_=uint32_t(seconds)*1000;
  hub_->set_listen_only(false); event("session", "armed");
}
bool Research::control_verification(int index) const {
  if(index<0 || !write_.used || !write_.control)return false;
  const auto &job=acquisition_.jobs[index];
  for(unsigned n=0;n<job.waiter_count;n++)if(job.waiters[n]==write_.id)return true;
  return false;
}
void Research::close_session(bool pause_normal) {
    // A normal poll can finish while pausing; explicit transactions retain the
    // existing conservative no-cancellation rule for the upstream queue.
    const bool normal_pending=normal_acquisition() && ((active_job_>=0 && acquisition_.jobs[active_job_].periodic) ||
      (!pause_normal && write_.used && write_.control && (active_job_<0 || control_verification(active_job_))));
    if(pause_normal)normal_paused_=true;
    session_ms_=0;
    if(pending_transport_ && !normal_pending)wedged_=true;
    const bool keep_normal=normal_acquisition();
    hub_->set_listen_only(!keep_normal && !(normal_pending && pending_transport_));
    write_session_ms_=0;
    if(confirmation_.used && (pause_normal || !confirmation_.control))finish_confirmation("unconfirmed");
    if(write_.used && !(keep_normal && write_.control) && !(pending_transport_ && active_job_<0))finish_write(write_.started?"unconfirmed":"cancelled");
    for(unsigned i=0;i<acquisition_.jobs.size();i++)if(acquisition_.jobs[i].used) {
      auto &job=acquisition_.jobs[i];
      if(keep_normal && control_verification(i)) {
        for(unsigned n=0;n<job.waiter_count;n++)if(job.waiters[n]!=write_.id)event("result","cancelled",job.waiters[n]);
        job.waiters[0]=write_.id;job.waiter_count=1;continue;
      }
      if(keep_normal && job.periodic) {
        for(unsigned n=0;n<job.waiter_count;n++)event("result","cancelled",job.waiters[n]);
        job.waiter_count=0;continue;
      }
      if(int(i)==active_job_)continue;
      for(unsigned n=0;n<job.waiter_count;n++)event("result","cancelled",job.waiters[n]);
      const int poll_index=job.poll_index;
      const uint32_t next=poll_index>=0?acquisition_.polls[poll_index].next:0;
      acquisition_.complete_group(i,millis());acquisition_.release(i,millis(),false);
      // Pausing an unsent poll must not postpone it by a full interval.
      if(pause_normal && poll_index>=0)acquisition_.polls[poll_index].next=next;
    }
    if(active_job_>=0 && !pending_transport_ && !(keep_normal && (acquisition_.jobs[active_job_].periodic ||
       control_verification(active_job_))))finish_read("cancelled",false);
    event("session", "disabled");
}
void Research::resume_acquisition() {
  if(!config_valid_ || !allow_active_reads_ || !continuous_acquisition_ || conflict_ || wedged_ || busy_) {
    event("acquisition","rejected");return;
  }
  normal_paused_=false;hub_->set_listen_only(false);event("acquisition","resumed");
}
bool Research::normal_acquisition() const {
  return config_valid_ && allow_active_reads_ && continuous_acquisition_ && !normal_paused_ && !wedged_ && !conflict_;
}
bool Research::acquiring() const {
  return (normal_acquisition() || armed()) && !hub_->is_listen_only();
}
bool Research::armed() const {
  return config_valid_ && allow_active_reads_ && session_ms_ && !elapsed(millis(),session_start_,session_ms_) &&
         !hub_->is_listen_only() && !wedged_ && !conflict_;
}
void Research::read_register(int id,int dst,int cmd,int reg) { read_cached(id,dst,cmd,reg,0,true); }
void Research::read_cached(int id,int dst,int cmd,int reg,int age,bool force) {
  if((write_.used && write_.id==id) || !armed() || age<0 || age>3600000 || !structured_read(dst,cmd,reg) || dst==hub_->get_address()) {event("request","rejected",id);return;}
  const char *status=acquisition_.request(id,dst,cmd,reg,millis(),age,force);
  event("request",status,id);
  if(std::strcmp(status,"cached")==0){event("result","cached",id);cache_snapshot();}
  dispatch();
}
void Research::observe(uint8_t owner,uint8_t source,uint16_t cmd,const Decoded &decoded,const uint8_t *body,uint32_t observation) {
  acquisition_.cache.observe(owner,source,cmd,decoded,body,millis(),observation?observation:++observation_id_);
  check_write_confirmation(cmd);
}
void Research::finish_read(const char *status,bool failed) {
  if(active_job_<0)return;
  auto &job=acquisition_.jobs[active_job_];
  if(failed)for(unsigned i=0;i<job.count;i++) {
    auto *state=acquisition_.cache.get(acquisition_.owner_for(job.dst,job.command),job.ids[i],true);
    if(state){state->last_failure=millis();state->failures++;state->error=status;}
  }
  if(failed && job.count>1 && !job.paired){acquisition_.grouping=false;job.retries=0;event("scheduler","grouping_disabled");}
  if(failed && acquiring() && acquisition_.retry(active_job_,millis())) {
    event("scheduler","retry_scheduled");active_job_=-1;busy_=false;return;
  }
  for(unsigned i=0;i<std::max<unsigned>(1,job.waiter_count);i++)event("result",status,job.waiter_count?job.waiters[i]:-1);
  acquisition_.complete_group(active_job_,millis());
  acquisition_.release(active_job_,millis(),false);active_job_=-1;busy_=false;
}
void Research::dispatch() {
  const uint32_t now=millis();
  if(!acquiring())return;
  // Expire only application jobs, never pretend to cancel the upstream queue.
  for(unsigned i=0;i<acquisition_.jobs.size();i++) {
    auto &j=acquisition_.jobs[i];if(!j.used || j.started || !due(now,j.deadline))continue;
    for(unsigned n=0;n<j.waiter_count;n++)event("result","queue_deadline",j.waiters[n]);
    acquisition_.complete_group(i,now);acquisition_.release(i,now,true);
  }
  if(write_.used && !write_.started && elapsed(now,write_.queued,write_.control?30000:acquisition_.queue_timeout))finish_write("queue_deadline");
  if(busy_ || pending_transport_ || (sent_ && !elapsed(now,last_sent_,acquisition_.min_interval)))return;
  // Prune every queued periodic job before grouping, including fresh group members.
  for(unsigned i=0;i<acquisition_.jobs.size();i++) {
    const auto &j=acquisition_.jobs[i];
    if(!j.used || j.started || !j.periodic || j.poll_index<0 || j.waiter_count || (j.count!=1 && !j.paired))continue;
    auto &poll=acquisition_.polls[j.poll_index];
    uint32_t next{};
    if(poll.prefer_broadcast && acquisition_.fresh_poll(poll,now,next)) {
      const int poll_index=j.poll_index;
      acquisition_.complete_group(i,now);acquisition_.release(i,now,false);
      acquisition_.polls[poll_index].next=next;
    }
  }
  int selected=acquisition_.select(now);
  if(write_.used && !write_.started && (selected<0 || explicit_streak_<3)) {
    if(!write_.control && (!armed() || (write_.command.requires_write && (!write_session_ms_ || elapsed(now,write_session_start_,write_session_ms_))))) {finish_write("authorization_expired");return;}
    if(elapsed(now,write_.queued,acquisition_.queue_timeout)){finish_write("queue_deadline");return;}
    if(write_.control && profile_ && !profile_->prepare_control(write_.command)) {
      finish_write("cancelled");return;
    }
    explicit_streak_++;write_.started=true;busy_=pending_transport_=true;started_=last_sent_=now;sent_=true;
    const auto &w=write_.command;
    if(!hub_->send_request(w.dst,w.command>>8,w.command&255,std::vector<uint8_t>(w.data,w.data+w.len),
      [this](bool success,const ebus::EBUSResponse &response) {
        pending_transport_=false;busy_=false;
        if(!write_.used)return;
        if(wedged_ || (!write_.control && !armed())){finish_write("unconfirmed");return;}
        if(!success){finish_write("transport_failed");return;}
        write_event(write_.command.raw?"transaction_result":"write_result","sent",write_.id,write_.command);
        if(write_.command.confirmation_timeout && !write_.command.raw) {
          if(confirmation_.used)finish_confirmation("unconfirmed_superseded");
          confirmation_=write_;confirmation_.awaiting=true;confirmation_sent_=millis();write_=PendingWrite{};
          if(profile_)profile_->write_sent(confirmation_.command);
          return;
        }
        if(write_.command.raw) {
          // Broadcast/master ACK completion has no response object in the pinned transport.
          const bool has_reply=response.src!=0 || response.dst!=0 || !response.data.empty();
          if(has_reply) {
            if(response.src!=write_.command.dst || response.dst!=hub_->get_address()) {
              finish_write("unexpected_source");return;
            }
            Event result;result.kind="transaction_result";result.status="response";result.request_id=write_.id;
            result.src=response.src;result.dst=response.dst;result.pb=write_.command.command>>8;result.sb=write_.command.command;
            result.len=std::min<size_t>(32,response.data.size());std::copy_n(response.data.data(),result.len,result.data);enqueue(result);
          }
          if(write_.command.response_command<0){finish_write("completed");return;}
          write_.awaiting=true;write_sent_=millis();return;
        }
        if(write_.command.dst!=0xfe && !response.data.empty()){finish_write("unexpected_reply");return;}
        write_.awaiting=true;write_sent_=millis();write_.baseline_revision=acquisition_.cache.revision;
        if(write_.command.reg) {
          if(profile_)profile_->write_sent(write_.command);
          const auto &w=write_.command;
          const int cmd=w.verify_command;
          const int dst=w.verify_destination;
          const char *admission=acquisition_.request(write_.id,dst,cmd,w.reg,millis());
          if(std::strcmp(admission,"accepted")!=0)finish_write("unconfirmed");
        }
      })) {pending_transport_=busy_=false;finish_write("queue_rejected");}
    return;
  }
  explicit_streak_=0;
  if(selected<0)return;
  active_job_=selected;acquisition_.group(selected);
  auto &job=acquisition_.jobs[selected];
  job.started=true;busy_=pending_transport_=true;started_=last_sent_=now;sent_=true;
  std::vector<uint8_t> data;
  if(job.startup_index>=0) {
    const auto &s=acquisition_.startup_reads[job.startup_index];
    data.assign(s.data,s.data+s.len);
  }
  for(unsigned i=0;i<job.count;i++) {
    data.push_back(job.ids[i]>>8);data.push_back(job.ids[i]);
    auto *state=acquisition_.cache.get(acquisition_.owner_for(job.dst,job.command),job.ids[i],true);
    if(state)state->last_attempt=now;
  }
  Event intent;intent.kind="request";intent.status="started";
  intent.request_id=job.waiter_count?job.waiters[0]:-1;intent.dst=job.dst;
  intent.pb=job.command>>8;intent.sb=job.command;intent.len=data.size();
  std::copy(data.begin(),data.end(),intent.data);enqueue(intent);
  for(unsigned i=1;i<job.waiter_count;i++)event("request","started",job.waiters[i]);
  if(!hub_->send_request(job.dst,job.command>>8,job.command&255,data,
    [this](bool success,const ebus::EBUSResponse &r) {
      pending_transport_=false;
      if(active_job_<0){busy_=false;return;}
      auto &j=acquisition_.jobs[active_job_];
      if(wedged_ || !acquiring()){finish_read("cancelled",false);return;}
      if(!success){finish_read("transport_failed",true);return;}
      if(j.dst==0xfe) {
        started_=millis();
        for(unsigned i=0;i<std::max<unsigned>(1,j.waiter_count);i++)event("result","broadcast_sent",j.waiter_count?j.waiters[i]:-1);
        return;
      }
      uint8_t query[32];unsigned query_len=2*j.count;
      if(j.startup_index>=0) {
        const auto &s=acquisition_.startup_reads[j.startup_index];
        query_len=s.len;std::copy_n(s.data,s.len,query);
      } else for(unsigned i=0;i<j.count;i++){query[2*i]=j.ids[i]>>8;query[2*i+1]=j.ids[i];}
      if(r.src!=j.dst || r.dst!=hub_->get_address()){finish_read("unexpected_source",true);return;}
      for(unsigned i=0;i<std::max<unsigned>(1,j.waiter_count);i++) {
        Event e;e.kind="result";e.status="data";
        e.request_id=j.waiter_count?j.waiters[i]:-1;e.src=r.src;e.dst=r.dst;e.pb=j.command>>8;e.sb=j.command;
        e.len=std::min<size_t>(32,r.data.size());std::copy_n(r.data.data(),e.len,e.data);
        e.reply=true;e.query_len=query_len;std::copy_n(query,e.query_len,e.query);enqueue(e);
      }
      if(j.startup_index>=0) {
        const bool valid=profile_ && profile_->startup_response(j.dst,j.command,query,query_len,r.data.data(),r.data.size());
        finish_read(valid?"ok":"malformed_reply",!valid);return;
      }
      const auto d=decode(j.command,query,query_len,r.data.data(),r.data.size(),true);
      observe(j.dst,r.src,j.command,d,r.data.data());
      // Decoding is advisory for research: unknown formats must remain readable.
      const bool decoded_ok=std::strcmp(d.status,"ok")==0;
      finish_read(decoded_ok || j.waiter_count?"ok":"malformed_reply",!decoded_ok && !j.waiter_count);
    })) {pending_transport_=false;finish_read("queue_rejected",true);}
}
void Research::write_session(int seconds) {
  if(seconds==0){
    write_session_ms_=0;
    if(confirmation_.used && !confirmation_.control)finish_confirmation("unconfirmed");
    if(write_.used && !write_.control && write_.command.requires_write && pending_transport_ && active_job_<0){wedged_=true;session(0);}
    else if(write_.used && !write_.control && write_.command.requires_write)finish_write(write_.started?"unconfirmed":"cancelled");
    event("write_session","disabled");return;
  }
  if(!armed() || !allow_writes_ || seconds<1 || seconds>300 || write_.used){event("write_session","rejected");return;}
  write_session_start_=millis();write_session_ms_=uint32_t(seconds)*1000;event("write_session","armed");
}
// A native entity authorizes one typed operation, never a generic research window.
bool Research::submit_control(const DeviceProfile *profile,const WriteCommand &w) {
  if(!profile || profile!=profile_ || w.raw || !w.valid || w.len>32 || !allow_writes_ ||
     !normal_acquisition() || !acquiring() || !valid_destination(w.dst) || w.dst==hub_->get_address() || write_.used) {
    const char *reason=(!profile || profile!=profile_)?"invalid_profile":
      (w.raw || !w.valid || w.len>32)?"invalid_command":!allow_writes_?"writes_disabled":
      (!normal_acquisition() || !acquiring())?"acquisition_inactive":
      (!valid_destination(w.dst) || w.dst==hub_->get_address())?"invalid_destination":"write_busy";
    write_event("control_result", "rejected",-1,w,reason);return false;
  }
  write_=PendingWrite{};write_.command=w;write_.id=control_id_++;write_.used=true;write_.control=true;write_.queued=millis();
  write_event("control_result","accepted",write_.id,w);dispatch();return true;
}
void Research::submit_write(int id,const WriteCommand &w) {
  const char *kind=w.raw?"transaction_result":"write_result";
  if(id<0 || !w.valid || w.len>32 || !valid_destination(w.dst) || w.dst==hub_->get_address() || !armed() ||
     (w.requires_write && (!allow_writes_ || !write_session_ms_ || elapsed(millis(),write_session_start_,write_session_ms_))) || write_.used) {
    event(kind,w.valid?"rejected":w.rejection,id);return;
  }
  for(const auto &job:acquisition_.jobs)if(job.used)for(unsigned n=0;n<job.waiter_count;n++)
    if(job.waiters[n]==id){event(kind,"duplicate_id",id);return;}
  write_.command=w;write_.id=id;write_.used=true;write_.queued=millis();
  Event intent;intent.kind=w.raw?"transaction_request":"write_request";intent.status="queued";intent.request_id=id;
  intent.dst=w.dst;intent.pb=w.command>>8;intent.sb=w.command;intent.len=w.len;
  std::copy_n(w.data,w.len,intent.data);enqueue(intent);
  event(kind,"accepted",id);dispatch();
}
namespace {
bool unhex(const std::string &text,uint8_t *out,uint8_t &size) {
  if(text.size()>64 || text.size()%2)return false;
  size=text.size()/2;
  auto digit=[](char c)->int {if(c>='0' && c<='9')return c-'0';if(c>='a' && c<='f')return c-'a'+10;if(c>='A' && c<='F')return c-'A'+10;return -1;};
  for(unsigned i=0;i<size;i++) {
    int a=digit(text[2*i]),b=digit(text[2*i+1]);if(a<0 || b<0)return false;out[i]=a*16+b;
  }
  return true;
}
}
void Research::add_startup_read(int dst,int command,const std::string &payload) {
  uint8_t data[32],len{};
  if(dst<0 || dst>255 || command<0 || command>65535 || !unhex(payload,data,len) ||
     !acquisition_.add_startup_read(dst,command,data,len))config_valid_=false;
}
void Research::transaction(int id,int dst,int cmd,const std::string &payload,
                           int source,int reply_command,const std::string &prefix,int timeout) {
  WriteCommand w;w.raw=true;
  w.valid=valid_destination(dst) && cmd>=0 && cmd<=65535 &&
    source>=-1 && source<=255 && reply_command>=-1 && reply_command<=65535 &&
    timeout>=0 && timeout<=60000 && (reply_command<0 || timeout>0) &&
    (reply_command>=0 || (prefix.empty() && source==-1 && timeout==0)) &&
    unhex(payload,w.data,w.len) && unhex(prefix,w.response_prefix,w.response_prefix_len);
  w.dst=dst;w.command=cmd;w.response_source=source;w.response_command=reply_command;w.response_timeout=timeout;
  // Only established register-list read syntax is non-modifying. Client claims cannot waive the write gate.
  w.requires_write=!((cmd==0x2000 && w.len>=2 && w.len<=16 && w.len%2==0) || (cmd==0x2001 && w.len==2));
  submit_write(id,w);
}
void Research::write_event(const char *kind,const char *status,int id,const WriteCommand &w,const char *detail) {
  Event e;e.kind=kind;e.status=status;e.detail=detail;e.request_id=id;e.dst=w.dst;e.pb=w.command>>8;e.sb=w.command;
  e.len=std::min<unsigned>(w.len,sizeof(e.data));std::copy_n(w.data,e.len,e.data);enqueue(e);
}
void Research::finish_confirmation(const char *status) {
  write_event("write_result",status,confirmation_.id,confirmation_.command);
  const auto command=confirmation_.command;confirmation_=PendingWrite{};
  if(profile_)profile_->write_finished(command);
}
void Research::finish_write(const char *status) {
  write_event(write_.command.raw?"transaction_result":"write_result",status,write_.id,write_.command);
  const auto command=write_.command;write_=PendingWrite{};
  if(profile_ && command.reg)profile_->write_finished(command);
}
void Research::check_write_confirmation(uint16_t cmd) {
  if(!write_.used || !write_.awaiting || write_.command.raw ||
     (cmd!=0x2000 && cmd!=0x200e && cmd!=0x2010 && cmd!=0x200f))return;
  const auto &w=write_.command;if(!w.reg || w.verify_owner<0)return;
  auto *s=acquisition_.cache.get(w.verify_owner,w.reg);
  if(s && s->seen && s->available && int32_t(s->revision-write_.baseline_revision)>0 && due(s->received,write_sent_) && s->width==w.width &&
     std::equal(s->raw,s->raw+w.width,w.data+2))finish_write("confirmed");
}
void Research::cache_snapshot(int max_age_ms) {
  if(max_age_ms<1 || max_age_ms>3600000)return;
  cache_cursor_=0;cache_max_age_=max_age_ms;
}
void Research::emit_cache_entry() {
  if(events_.full() || cache_cursor_>acquisition_.cache.states.size())return;
  while(cache_cursor_<acquisition_.cache.states.size()) {
    const auto &s=acquisition_.cache.states[cache_cursor_++];
    if(!s.used)continue;
    Event e;e.kind="cache";e.status=(s.revision && !s.available)?s.error:s.seen?(s.available?(s.fresh(millis(),cache_max_age_)?"fresh":"stale"):"unavailable"):"never_received";
    e.src=s.owner;e.dst=s.source;e.detail=s.error;e.flag=s.has_flag?s.flag:-1;
    e.seen=s.seen;e.available=s.available;e.limits=s.has_limits;e.pb=s.command>>8;e.sb=s.command;e.query_len=2;e.query[0]=s.id>>8;e.query[1]=s.id;
    e.len=s.width;std::copy_n(s.raw,e.len,e.data);
    if(s.has_limits){std::copy_n(s.limits,2*s.width,e.data+e.len);e.len+=2*s.width;}
    e.observed=s.received;e.limits_observed=s.limits_received;e.attempted=s.last_attempt;
    e.failed_at=s.last_failure;e.failures=s.failures;enqueue(e);return;
  }
  event("cache_result","completed");cache_cursor_++;
}
void Research::stats() { event("stats", "snapshot"); }
void Research::emit_stats(const Event &e) {
  // Fixed, bounded diagnostic record; no secret values.
  ESP_LOGI("bn", "BN {\"v\":1,\"boot\":%u,\"seq\":%u,\"ms\":%u,\"kind\":\"stats\",\"passive\":%s,\"busy\":%s,\"wedged\":%s,\"normal_acquisition\":%s,\"read_session\":%s,\"write_session\":%s,\"dropped\":%u,\"ok\":%u,\"failed\":%u,\"bus_lost\":%u,\"crc_errors\":%u,\"frames\":%u,\"responses\":%u,\"rx_bytes\":%u,\"peers\":%u,\"heap\":%u,\"heap_min\":%u,\"largest_block\":%u}",
    (unsigned)boot_,(unsigned)e.seq,(unsigned)e.ms,hub_->is_listen_only()?"true":"false",busy_?"true":"false",wedged_?"true":"false",
    normal_acquisition()?"true":"false",armed()?"true":"false",
    armed() && allow_writes_ && write_session_ms_ && !elapsed(millis(),write_session_start_,write_session_ms_)?"true":"false",
    (unsigned)events_.dropped(),(unsigned)hub_->get_stat_success(),(unsigned)hub_->get_stat_failed(),
    (unsigned)hub_->get_stat_bus_lost(),(unsigned)hub_->get_stat_crc_errors(),(unsigned)hub_->get_stat_frames_seen(),
    (unsigned)hub_->get_stat_responses_seen(),(unsigned)hub_->get_stat_rx_bytes(),(unsigned)hub_->get_peer_count(),
    (unsigned)heap_caps_get_free_size(MALLOC_CAP_8BIT),(unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT),
    (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
}
void Research::loop() {
  const uint32_t now=millis();
  publish_entities();
  if(profile_)profile_->publish();
  if (session_ms_ && elapsed(now,session_start_,session_ms_)) close_session(false);
  if(write_session_ms_ && elapsed(now,write_session_start_,write_session_ms_))write_session(0);
  const uint32_t pending_timeout=active_job_>=0?std::min(transport_timeout_,acquisition_.jobs[active_job_].timeout):transport_timeout_;
  // Normal periodic reads remain authorized while the pinned transport waits
  // for the bus or retries arbitration (each retry obeys the rate ceiling).
  // Switching to listen-only on an application deadline would strand its queue.
  // Keep the single pending job until its callback; never admit a replacement.
  const bool draining_normal_read=continuous_acquisition_ && active_job_>=0 &&
                                 acquisition_.jobs[active_job_].periodic;
  if(pending_transport_ && !draining_normal_read && !wedged_ && elapsed(now,started_,pending_timeout)) {
    wedged_=true;session(0);
    if(active_job_>=0)finish_read("transport_deadline_reboot_required",true);
    if(write_.used)finish_write("unconfirmed_reboot_required");
    // Remain busy until the upstream callback returns; it cannot be cancelled.
    busy_=true;
  }
  if(active_job_>=0 && !pending_transport_) {
    const auto &job=acquisition_.jobs[active_job_];
    if(job.dst==0xfe && elapsed(now,started_,job.timeout))finish_read(job.candidate?"ok":"response_timeout",!job.candidate);
  }
  if(confirmation_.used && elapsed(now,confirmation_sent_,confirmation_.command.confirmation_timeout))finish_confirmation("unconfirmed");
  if(write_.used && write_.awaiting) {
    if(write_.command.raw) {
      if(elapsed(now,write_sent_,write_.command.response_timeout))finish_write(write_.candidate?"observed":"response_timeout");
    } else if(elapsed(now,write_sent_,write_confirmation_timeout_))finish_write("unconfirmed");
  }
  if(!acquiring() && !pending_transport_)hub_->set_listen_only(true);
  if(acquiring()) {
    if(normal_acquisition() || !continuous_acquisition_)acquisition_.schedule(now,normal_acquisition());
    dispatch();
  }
  emit_cache_entry();
  // One short flush per iteration; never log or delay inside UART callbacks.
  Event e;
  if (events_.pop(e)) {
    if(std::strcmp(e.kind,"control_result")==0 || std::strcmp(e.kind,"write_result")==0)
      ESP_LOGI("bridgenet.control","Command 0x%04x request %d: %s %s",unsigned((e.pb<<8)|e.sb),
               int(e.request_id),e.status,e.detail);
    if (std::strcmp(e.kind, "stats") == 0) { emit_stats(e); return; }
    char hex[65]; for (size_t i=0;i<e.len;i++) std::snprintf(hex+2*i,3,"%02x",e.data[i]); hex[2*e.len]=0;
    if(std::strcmp(e.kind,"cache")==0) {
      ESP_LOGI("bn","BN {\"v\":1,\"kind\":\"cache\",\"boot\":%u,\"seq\":%u,\"ms\":%u,\"device\":%u,\"source\":%u,\"command\":%u,\"id\":%u,\"status\":\"%s\",\"detail\":\"%s\",\"flag\":%d,\"seen\":%s,\"available\":%s,\"has_limits\":%s,\"hex\":\"%s\",\"observed_ms\":%u,\"limits_ms\":%u,\"attempt_ms\":%u,\"failure_ms\":%u,\"failures\":%u}",
        (unsigned)boot_,(unsigned)e.seq,(unsigned)e.ms,e.src,e.dst,unsigned((e.pb<<8)|e.sb),unsigned((e.query[0]<<8)|e.query[1]),e.status,e.detail,e.flag,
        e.seen?"true":"false",e.available?"true":"false",e.limits?"true":"false",hex,
        (unsigned)e.observed,(unsigned)e.limits_observed,(unsigned)e.attempted,(unsigned)e.failed_at,(unsigned)e.failures);
      return;
    }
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
    ESP_LOGI("bn", "BN {\"v\":1,\"boot\":%u,\"seq\":%u,\"ms\":%u,\"kind\":\"%s\",\"status\":\"%s\",\"detail\":\"%s\",\"request_id\":%d,\"src\":%u,\"dst\":%u,\"pb\":%u,\"sb\":%u,\"hex\":\"%s\",\"query\":\"%s\",\"decoded\":%s}",
      (unsigned)boot_,(unsigned)e.seq,(unsigned)e.ms,e.kind,e.status,e.detail,(int)e.request_id,e.src,e.dst,e.pb,e.sb,hex,query,decoded);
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

#ifndef USE_SENSOR
namespace esphome::bridgenet { void Research::publish_entities() {} }
#endif
