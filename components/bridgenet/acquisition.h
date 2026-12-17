// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "decoder.h"
#include "research_core.h"
#include "profile.h"
#include <cstring>
#include <algorithm>

namespace esphome::bridgenet {
constexpr unsigned MAX_POLLS=96, MAX_CACHE_ENTRIES=128, MAX_STARTUP_READS=16;
inline bool due(uint32_t now,uint32_t deadline) {return int32_t(now-deadline)>=0;}
struct RegisterState {
  bool used{},seen{},available{},has_limits{};
  uint8_t owner{},source{},width{},raw[2]{},limits[4]{},flag{};
  bool has_flag{};
  uint16_t id{},command{};
  uint32_t observation{},revision{},received{},limits_received{},last_attempt{},last_failure{},failures{};
  const char *error{"never_received"};
  bool fresh(uint32_t now,uint32_t age) const {return seen && available && !elapsed(now,received,age);}
};
class RegisterCache {
 public:
  DeviceProfile *profile{nullptr};
  RegisterState *get(uint8_t owner,uint16_t id,bool create=false) {
    for(auto &s:states)if(s.used && s.owner==owner && s.id==id)return &s;
    if(create)for(auto &s:states)if(!s.used){s.used=true;s.owner=owner;s.id=id;return &s;}
    if(create)saturated=true;
    return nullptr;
  }
  bool observe(uint8_t owner,uint8_t source,uint16_t command,const Decoded &decoded,
               const uint8_t *body,uint32_t now,uint32_t observation=0) {
    if(std::strcmp(decoded.status,"ok")!=0)return false;
    for(unsigned i=0;i<decoded.count;i++) {
      const auto &r=decoded.registers[i];
      if(r.request || r.width>2 || (profile && !profile->accepts(owner,source,command,r.id)))continue;
      auto *s=get(owner,r.id,true);if(!s)continue;
      s->observation=observation;s->revision=++revision;s->source=source;s->command=command;s->available=r.available;
      if(!r.available){s->error="unavailable";continue;}
      if(profile && !profile->valid_value(owner,r.id,body+r.offset,r.width)){s->available=false;s->error="invalid_value";continue;}
      s->seen=true;s->width=r.width;std::copy_n(body+r.offset,r.width,s->raw);
      s->received=now;s->error="ok";s->failures=0;
      s->flag=r.flag;s->has_flag=r.has_flag;
      if(r.limits){std::copy_n(body+r.offset+r.width,2*r.width,s->limits);s->has_limits=true;s->limits_received=now;}
    }
    return true;
  }
  uint32_t revision{};
  bool saturated{};
  std::array<RegisterState,MAX_CACHE_ENTRIES> states{};
};
struct Poll {
  uint8_t dst{},count{1};uint16_t command{},reg{},second{};
  uint32_t interval{},max_age{},timeout{10000},next{};
  uint8_t retries{};bool prefer_broadcast{true},used{},scheduled{},after_startup{};
};
struct StartupRead {
  uint8_t dst{},len{},data[32]{};uint16_t command{};
  bool used{},scheduled{},done{};
};
struct ReadJob {
  bool used{},periodic{},started{},candidate{},paired{};
  uint8_t dst{},count{1},waiter_count{},attempt{},retries{};
  uint16_t command{},ids[8]{};
  int32_t waiters[4]{};
  uint32_t created{},ready{},deadline{},timeout{10000};
  int poll_index{-1},startup_index{-1};
};
class Acquisition {
 public:
  DeviceProfile *profile{nullptr};
  uint8_t owner_for(uint8_t dst,uint16_t cmd) const {return profile?profile->owner_for(dst,cmd):dst;}
  RegisterCache cache;
  std::array<Poll,MAX_POLLS> polls{};
  std::array<ReadJob,16> jobs{};
  std::array<StartupRead,MAX_STARTUP_READS> startup_reads{};
  uint32_t min_interval{5000},queue_timeout{30000};
  bool grouping{false};
  bool add_poll(uint8_t dst,uint16_t command,uint16_t reg,uint32_t interval,uint32_t age,
                uint32_t timeout,uint8_t retries,bool prefer,bool after_startup=false) {
    return add_pair_poll(dst,command,reg,reg,interval,age,timeout,retries,prefer,after_startup);
  }
  bool add_pair_poll(uint8_t dst,uint16_t command,uint16_t reg,uint16_t second,uint32_t interval,
                     uint32_t age,uint32_t timeout,uint8_t retries,bool prefer,bool after_startup=false) {
    if(!structured_read(dst,command,reg) || !structured_read(dst,command,second) ||
       (reg!=second && command!=0x2000))return false;
    for(const auto &p:polls)if(p.used && p.dst==dst && p.command==command &&
      (p.reg==reg || p.reg==second || (p.count==2 && (p.second==reg || p.second==second))))return false;
    for(auto &p:polls)if(!p.used){p.used=true;p.dst=dst;p.command=command;p.reg=reg;
      p.second=second;p.count=reg==second?1:2;
      p.interval=interval;p.max_age=age;p.timeout=timeout;p.retries=retries;p.prefer_broadcast=prefer;p.after_startup=after_startup;return true;}
    return false;
  }
  bool add_startup_read(uint8_t dst,uint16_t command,const uint8_t *data,unsigned len) {
    if(!valid_destination(dst) || dst==0xfe || !len || len>32)return false;
    for(const auto &s:startup_reads)if(s.used && s.dst==dst && s.command==command &&
      s.len==len && std::equal(data,data+len,s.data))return false;
    for(auto &s:startup_reads)if(!s.used) {
      s.used=true;s.dst=dst;s.command=command;s.len=len;std::copy_n(data,len,s.data);return true;
    }
    return false;
  }
  bool fresh_poll(const Poll &p,uint32_t now,uint32_t &next) {
    auto *low=cache.get(owner_for(p.dst,p.command),p.reg);
    if(!low || !low->fresh(now,p.max_age))return false;
    next=low->received+p.max_age;
    if(p.count==1)return true;
    auto *high=cache.get(owner_for(p.dst,p.command),p.second);
    if(!high || !high->fresh(now,p.max_age) || !low->observation || low->observation!=high->observation)return false;
    if(due(next,high->received+p.max_age))next=high->received+p.max_age;
    return true;
  }
  // Includes in-flight deduplication. No allocation, no hidden transport queue.
  const char *request(int32_t id,uint8_t dst,uint16_t cmd,uint16_t reg,uint32_t now,
                      uint32_t max_age=0,bool force=true) {
    if(!structured_read(dst,cmd,reg) || id<0)return "rejected";
    for(const auto &j:jobs)if(j.used)for(unsigned i=0;i<j.waiter_count;i++)if(j.waiters[i]==id)return "duplicate_id";
    auto *s=cache.get(owner_for(dst,cmd),reg);
    if(!force && s && s->fresh(now,max_age))return "cached";
    for(auto &j:jobs)if(j.used && j.dst==dst && j.command==cmd) {
      for(unsigned i=0;i<j.count;i++)if(j.ids[i]==reg) {
        if(j.waiter_count==4)return "waiters_full";
        j.waiters[j.waiter_count++]=id;return "accepted";
      }
    }
    for(auto &j:jobs)if(!j.used){j=ReadJob{};j.used=true;j.dst=dst;j.command=cmd;j.ids[0]=reg;
      j.created=j.ready=now;j.deadline=now+queue_timeout;j.waiters[0]=id;j.waiter_count=1;
      for(const auto &p:polls)if(p.used && p.dst==dst && p.command==cmd && (p.reg==reg || (p.count==2 && p.second==reg))){j.timeout=p.timeout;j.retries=p.retries;}
      return "accepted";}
    return "queue_full";
  }
  void schedule(uint32_t now,bool include_startup=false) {
    bool startup_pending=false;
    if(include_startup)for(const auto &s:startup_reads)if(s.used && !s.done)startup_pending=true;
    for(unsigned i=0;i<polls.size();i++) {
      auto &p=polls[i];if(!p.used || !p.interval || p.scheduled || !due(now,p.next) ||
                           (p.after_startup && startup_pending))continue;
      uint32_t next{};
      if(p.prefer_broadcast && fresh_poll(p,now,next)) {p.next=next;continue;}
      bool duplicate=false;
      for(const auto &j:jobs)if(j.used && j.dst==p.dst && j.command==p.command)
        for(unsigned n=0;n<j.count;n++)if(j.ids[n]==p.reg || (p.count==2 && j.ids[n]==p.second))duplicate=true;
      if(duplicate)continue;
      for(auto &j:jobs)if(!j.used) {
        j=ReadJob{};j.used=true;j.periodic=true;j.dst=p.dst;j.command=p.command;j.ids[0]=p.reg;
        j.count=p.count;j.paired=p.count==2;j.ids[1]=p.second;
        j.created=j.ready=now;j.deadline=now+queue_timeout;j.timeout=p.timeout;j.retries=p.retries;
        j.poll_index=i;p.scheduled=true;break;
      }
    }
    // Admit normal measurements before one-time identity/history diagnostics.
    if(include_startup)for(unsigned i=0;i<startup_reads.size();i++) {
      auto &s=startup_reads[i];if(!s.used || s.scheduled || s.done)continue;
      for(auto &j:jobs)if(!j.used) {
        j=ReadJob{};j.used=j.periodic=true;j.count=0;j.dst=s.dst;j.command=s.command;
        j.created=j.ready=now;j.deadline=now+queue_timeout;j.startup_index=i;
        s.scheduled=true;break;
      }
    }
  }
  int select(uint32_t now) {
    int explicit_job=-1,periodic_job=-1;
    for(unsigned i=0;i<jobs.size();i++) {
      const auto &j=jobs[i];if(!j.used || j.started || !due(now,j.ready) || due(now,j.deadline))continue;
      int &slot=j.waiter_count?explicit_job:periodic_job;
      // Preserve admission order when jobs share a creation timestamp.
      if(slot<0 || int32_t(jobs[slot].created-j.created)>0)slot=i;
    }
    if(explicit_job>=0 && (periodic_job<0 || streak_<3)){streak_++;return explicit_job;}
    if(periodic_job>=0){streak_=0;return periodic_job;}
    return explicit_job;
  }
  void release(unsigned index,uint32_t now,bool failed) {
    auto &j=jobs[index];
    if(j.startup_index>=0) {
      auto &s=startup_reads[j.startup_index];s.scheduled=false;s.done=j.started || failed;
    }
    if(j.poll_index>=0){auto &p=polls[j.poll_index];p.scheduled=false;p.next=now+p.interval;}
    for(unsigned i=0;i<j.count;i++)if(failed) {
      auto *s=cache.get(owner_for(j.dst,j.command),j.ids[i],true);
      if(s){s->last_failure=now;s->failures++;s->error="read_failed";}
    }
    j=ReadJob{};
  }
  bool retry(unsigned index,uint32_t now) {
    auto &j=jobs[index];
    if(j.attempt>=j.retries || due(now,j.deadline))return false;
    j.attempt++;j.started=false;j.candidate=false;
    j.ready=now+std::min<uint32_t>(60000,1000u<<std::min<unsigned>(j.attempt,5));return true;
  }
  void group(unsigned index) {
    auto &j=jobs[index];if(!grouping || j.paired || j.command!=0x2000 || j.attempt || j.waiter_count)return;
    // Periodic jobs only: no merging of caller deadlines or request IDs.
    for(unsigned i=0;i<jobs.size() && j.count<8;i++) {
      auto &other=jobs[i];
      if(i==index || !other.used || other.started || other.waiter_count || other.paired || other.count!=1 ||
         other.command!=j.command || other.dst!=j.dst || other.timeout!=j.timeout || other.retries!=j.retries ||
         other.attempt || other.ready!=j.ready)continue;
      j.ids[j.count++]=other.ids[0];
      // Each grouped poll is released using its ID, not only the first poll index.
      other=ReadJob{};
    }
  }
  void complete_group(unsigned index,uint32_t now) {
    const auto &j=jobs[index];
    for(auto &p:polls)if(p.used && p.dst==j.dst && p.command==j.command)
      for(unsigned n=0;n<j.count;n++)if(p.reg==j.ids[n]){p.scheduled=false;p.next=now+p.interval;}
  }
 private:
  unsigned streak_{};
};
}
