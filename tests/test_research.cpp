#include "bridgenet.h"
#include "../components/bridgenet_aquanext/bridgenet_aquanext.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#include <cassert>
using namespace esphome;
using namespace esphome::bridgenet;
struct Probe : Research {
  AquanextProfile device;
  Probe(){set_allow_active_reads(true);device.set_core(this);}
  void write_setting(int id,int reg,int value){device.write_setting(id,reg,value);}
  void write_clock(int id,int y,int m,int d,int h,int minute){device.write_clock(id,y,m,d,h,minute);}
  void write_holidays(int id,bool on,int y,int m,int d,int h,int minute,int flag){device.write_holidays(id,on,y,m,d,h,minute,flag);}
  bool busy(){return busy_;}bool wedged(){return wedged_;}
  unsigned dropped(){return events_.dropped();}
  bool normal(){return normal_acquisition();}bool research(){return armed();}
  bool writing(){return write_.used || confirmation_.used;}
  Acquisition &engine(){return acquisition_;}
};
void flush(Research &r){for(int i=0;i<100;i++)r.loop();}
bool logged(const char *text){for(const auto &s:test_logs)if(s.find(text)!=std::string::npos)return true;return false;}
ebus::EBUSResponse answer(std::initializer_list<uint8_t> data) {
  ebus::EBUSResponse r;r.src=0x7c;r.dst=0x31;r.data=data;return r;
}
ebus::EBUSDecodedFrame broadcast(uint8_t command,std::initializer_list<uint8_t> data) {
  ebus::EBUSDecodedFrame f;f.src=0x77;f.dst=0xfe;f.pb=0x20;f.sb=command;f.data_len=data.size();
  std::copy(data.begin(),data.end(),f.data);return f;
}
void cache_and_scheduler() {
  AquanextProfile policy;Acquisition a;a.profile=&policy;a.cache.profile=&policy;uint8_t payload[]={0x61,0x26,0x26,2,0x90,1,0xbc,2};
  auto d=decode(0x200e,payload,8);
  assert(a.cache.observe(0x77,0x77,0x200e,d,payload,0xfffffff0));
  auto *s=a.cache.get(0x77,0x6126);assert(s && s->fresh(10,100));
  assert(!s->fresh(200,100));assert(s->has_limits);
  assert(a.add_poll(0xfe,0x2001,0x6126,200,100,10,1,true));
  assert(!a.add_poll(0xfe,0x2001,0x6126,200,100,10,1,true));
  a.schedule(10);assert(a.select(10)<0); // unchanged broadcast suppresses a poll
  a.schedule(100);assert(a.select(100)>=0);
  assert(std::string(a.request(1,0xfe,0x2001,0x6126,100))=="accepted");
  auto i=a.select(100);assert(a.jobs[i].waiter_count==1); // deduplicates periodic + explicit
  assert(std::string(a.request(1,0xfe,0x2001,0x6126,100))=="duplicate_id");
  assert(a.retry(i,100));assert(a.select(101)<0);
  assert(a.select(2100)==i);assert(!a.retry(i,2100));
  a.complete_group(i,2100);a.release(i,2100,true);
  assert(s->failures==1 && s->seen && s->raw[0]==0x26);
  uint8_t value[]={0x61,0x26,0x26,2,0};
  a.cache.observe(0x77,0x77,0x2010,decode(0x2010,value,5),value,2200);
  assert(s->limits_received==0xfffffff0 && s->received==2200); // limits do not become fresh
  auto revision=s->revision;
  a.cache.observe(0x77,0x77,0x200e,decode(0x200e,payload,4),payload,2300);
  assert(s->revision==revision); // malformed observations never refresh
  Acquisition g;g.grouping=true;
  for(int id:{0x6313,0x6413})assert(g.add_poll(0x7c,0x2000,id,100,100,10,0,true));
  g.schedule(0);i=g.select(0);g.group(i);assert(g.jobs[i].count==2);
  g.complete_group(i,10);g.release(i,10,false);
  for(const auto &p:g.polls)if(p.used)assert(!p.scheduled && p.next==110);
  Acquisition fair;fair.add_poll(0x7c,0x2000,0x6313,100,100,10,0,true);fair.schedule(0);
  for(int n=0;n<4;n++)fair.request(n,0x7c,0x2000,0x6413+n*0x100,0);
  // Use distinct allowed IDs, with explicit work continuously present.
  for(int n=0;n<3;n++){auto pick=fair.select(0);assert(fair.jobs[pick].waiter_count);fair.release(pick,0,false);}
  assert(fair.jobs[fair.select(0)].periodic);
  // Equal-time jobs follow configuration order; startup diagnostics wait behind polls.
  Acquisition ordered;
  ordered.add_poll(0x7c,0x2000,0x1a21,300000,300000,10000,0,true);
  ordered.add_pair_poll(0x7c,0x2000,0x40da,0x41da,300000,300000,10000,0,true);
  const uint8_t identity[]={0,0,0};ordered.add_startup_read(0x7c,0x2002,identity,3);
  ordered.schedule(0,true);
  auto selected=ordered.select(0);assert(ordered.jobs[selected].ids[0]==0x1a21);
  ordered.release(selected,1,false);
  selected=ordered.select(1);assert(ordered.jobs[selected].ids[0]==0x40da);
  ordered.release(selected,2,false);
  selected=ordered.select(2);assert(ordered.jobs[selected].startup_index==0);

  // Experimental reads wait for startup diagnostics, even if an attempt fails.
  Acquisition deferred;
  deferred.add_poll(0x7c,0x2000,0x1a21,300000,300000,10000,0,true);
  deferred.add_poll(0x7c,0x2000,0x60a0,900000,900000,10000,0,true,true);
  deferred.add_startup_read(0x7c,0x2002,identity,3);
  deferred.schedule(0,true);
  selected=deferred.select(0);assert(deferred.jobs[selected].ids[0]==0x1a21);
  deferred.release(selected,1,false);deferred.schedule(1,true);
  selected=deferred.select(1);assert(deferred.jobs[selected].startup_index==0);
  assert(!deferred.polls[1].scheduled);
  deferred.release(selected,2,true);deferred.schedule(2,true);
  selected=deferred.select(2);assert(deferred.jobs[selected].ids[0]==0x60a0);
  // Profile-free Developer without startup reads must still acquire experiments.
  Acquisition generic;
  generic.add_poll(0x7c,0x2000,0x60a0,900000,900000,10000,0,true,true);
  generic.schedule(0,true);assert(generic.select(0)>=0);

}
void encoders() {
  auto w=encode_setting(0x6126,550);assert(w.valid && w.command==0x200e && w.len==4);
  assert(w.data[2]==0x26 && w.data[3]==2);assert(!encode_setting(0x6126,751).valid);
  assert(!encode_setting(0x6313,20).valid);assert(!encode_setting(0xde89,3).valid);
  for(int id:{0x0220,0x0b20,0x1a21,0x0c88})assert(encode_setting(id,1).valid);
  assert(encode_setting(0xc028,2).valid);assert(!encode_setting(0xc028,0).valid);
  assert(encode_setting(0x6226,160).valid && encode_setting(0x7d26,700).valid);
  w=encode_clock(2026,12,15,12,34);assert(w.valid && w.len==6 && w.data[4]==2);
  w=encode_clock(2026,12,20,17,32);assert(w.valid && w.len==6 && w.data[4]==0);
  w=encode_clock(2000,1,1,12,0);assert(w.valid && w.data[4]==6);
  assert(!encode_clock(2025,2,29,12,0).valid);assert(encode_clock(2024,2,29,12,0).valid);
  w=encode_holidays(false,0,0,0,0,0,0);assert(w.valid && w.len==7 && w.data[0]==0 && w.data[6]==255);
  w=encode_holidays(true,2026,12,20,12,30,1);assert(w.valid && w.data[0]==3 && w.data[6]==1);
}
void bounded_jobs_and_failures() {
  Acquisition a;
  for(int n=0;n<4;n++)assert(std::string(a.request(n,0x7c,0x2000,0x6313,0))=="accepted");
  assert(std::string(a.request(4,0x7c,0x2000,0x6313,0))=="waiters_full");
  unsigned used=0;for(auto &j:a.jobs)used+=j.used;assert(used==1);
  test_now=5000;ebus::EBUSHub h;Probe r;r.set_hub(&h);r.setup();
  r.add_poll(0xfe,0x2001,0x6126,200,100,100,1,true);
  h.on_frame(broadcast(0x0e,{0x61,0x26,0x26,2,0x90,1,0xbc,2}));
  flush(r);assert(h.sends==0);r.session(60);flush(r);assert(h.sends==0);
  test_now+=100;r.loop();assert(h.sends==1);h.done(false,{});
  assert(r.engine().cache.get(0x77,0x6126)->failures==1);
  test_now+=2000;r.loop();assert(h.sends==1);test_now+=3000;r.loop();assert(h.sends==2);
  h.done(true,{});test_now+=101;
  h.on_frame(broadcast(0x0e,{0x61,0x26,0x26,2,0x90,1,0xbc,2})); // late: cache update, not correlated success
  r.loop();assert(!r.busy());
  ebus::EBUSHub grouped;Probe g;g.set_hub(&grouped);g.set_group_reads(true);
  g.add_poll(0x7c,0x2000,0x6313,60000,100,10000,0,true);
  g.add_poll(0x7c,0x2000,0x6413,60000,100,10000,0,true);
  g.setup();g.session(60);g.loop();assert(grouped.last_data==std::vector<uint8_t>({0x63,0x13,0x64,0x13}) ||
    grouped.last_data==std::vector<uint8_t>({0x64,0x13,0x63,0x13}));
  grouped.done(true,answer({1,0,1}));assert(!g.engine().grouping);
  for(const auto &p:g.engine().polls)if(p.used)assert(!p.scheduled);
  ebus::EBUSHub limits;Probe w;w.set_hub(&limits);w.set_allow_writes(true);w.setup();w.session(60);w.write_session(60);
  limits.on_frame(broadcast(0x0e,{0x61,0x26,0x26,2,0x90,1,0xbc,2}));
  w.write_setting(101,0x6126,750);assert(limits.sends==0); // current reported upper limit is 70 C
  w.write_setting(102,0x6126,550);assert(limits.sends==1);
  w.write_session(0);assert(w.wedged() && limits.passive);limits.done(true,{});
  w.session(60);assert(limits.passive);
}
void continuous_sessions() {
  test_now=1000;ebus::EBUSHub h;Probe r;r.set_hub(&h);
  r.set_continuous_acquisition(true);r.set_allow_writes(true);
  r.add_poll(0x7c,0x2000,0x6313,60000,60000,10000,0,true);r.setup();r.loop();
  assert(r.normal() && !r.research() && h.sends==1 && !h.passive);
  r.write_session(60);r.write_setting(501,0x0220,1);r.read_register(502,0x7c,0x2000,0x6413);
  assert(h.sends==1 && !r.writing()); // Capability alone never opens either research gate.
  h.done(true,answer({1,0xca,0}));
  test_now=301001;r.loop();assert(h.sends==2 && r.normal()); // No five-minute renewal.
  r.session(1);assert(r.research()); // May arm alongside an in-flight normal poll.
  r.read_register(503,0x7c,0x2000,0x6313); // Shares that normal poll.
  test_now=302002;r.loop();assert(!r.research() && r.normal() && !r.wedged());
  h.done(true,answer({1,0xcb,0}));assert(!r.busy() && r.normal());
  r.write_setting(504,0x0220,1);assert(!r.writing() && h.sends==2);

  // Pausing a pending normal poll drains it, then becomes passive without wedging.
  test_now=362003;r.loop();assert(h.sends==3);
  r.session(0);assert(!r.normal() && !r.research() && !r.wedged() && r.busy());
  r.resume_acquisition();assert(!r.normal()); // Cannot resume before the drain.
  h.done(true,answer({1,0xcc,0}));r.loop();assert(h.passive && !r.wedged());
  test_now+=70000;r.loop();assert(h.sends==3);
  // A bounded experiment while paused sends its explicit read only.
  r.session(10);r.loop();assert(h.sends==3);
  r.read_register(505,0x7c,0x2000,0x6413);assert(h.sends==4);
  h.done(true,answer({1,0xcd,0}));r.session(0);assert(h.passive);
  r.resume_acquisition();r.loop();assert(r.normal() && !r.research() && h.sends==4);
  test_now+=5000;r.loop();assert(h.sends==5); // Resume preserves the common rate limit.
  h.done(true,answer({1,0xce,0}));
  auto conflict=broadcast(0x10,{0x61,0x47,0,0,0});conflict.src=0x31;
  h.on_frame(conflict);r.resume_acquisition();r.session(60);
  assert(h.passive && !r.normal() && !r.research());

  // Write confirmation shares the same scheduler; closing its window preserves normal reads.
  test_now=5000;ebus::EBUSHub wh;Probe w;w.set_hub(&wh);
  w.set_continuous_acquisition(true);w.set_allow_writes(true);
  w.add_poll(0x7c,0x2000,0x6313,60000,60000,10000,0,true);w.setup();w.loop();
  wh.done(true,answer({1,0xca,0}));w.session(60);w.write_session(60);w.write_setting(601,0xde89,1);
  test_now=10000;w.loop();assert(wh.sends==2 && wh.last_command==0x2020);
  wh.done(true,answer({}));test_now=15000;w.loop();assert(wh.sends==3 && wh.last_command==0x2000);
  wh.done(true,answer({1,1}));assert(!w.writing());
  w.write_session(0);assert(w.normal() && !wh.passive);
  // Expiry of a write window rejects later writes while reads continue.
  w.write_session(1);test_now=16001;w.loop();w.write_setting(602,0xde89,0);assert(!w.writing());
  test_now=65001;w.loop();assert(!w.research() && w.normal() && wh.sends==4);
  wh.done(true,answer({1,0xcb,0}));

  test_now=1000;ebus::EBUSHub stuck;Probe fault;fault.set_hub(&stuck);fault.set_continuous_acquisition(true);
  fault.add_poll(0x7c,0x2000,0x6313,60000,60000,10000,0,true);fault.setup();fault.loop();
  // Arbitration retries are rate-limited to five seconds each upstream. A
  // legitimate callback after the application deadline must not strand them.
  test_now+=10001;fault.loop();assert(!fault.wedged() && !stuck.passive && fault.busy());
  test_now+=5000;fault.loop();assert(stuck.sends==1);
  stuck.done(true,answer({1,0xca,0}));fault.loop();
  assert(stuck.sends==1 && fault.normal() && !fault.busy());
  test_now+=60000;fault.loop();assert(stuck.sends==2);
  test_now+=15001;fault.loop();assert(!fault.wedged() && stuck.sends==2);
  stuck.done(false,{});fault.loop();assert(fault.normal() && !fault.busy());
  test_now+=60000;fault.loop();assert(stuck.sends==3);
  // A deliberate pause still drains the admitted read and never resumes itself.
  fault.session(0);test_now+=15001;fault.loop();assert(!fault.wedged() && stuck.sends==3);
  stuck.done(true,answer({1,0xcb,0}));fault.loop();assert(stuck.passive && !fault.normal());
}
void native_controls() {
  test_now=100;ebus::EBUSHub h;Probe r;r.set_hub(&h);r.set_allow_writes(true);
  r.set_continuous_acquisition(true);r.setup();
  assert(!r.research());
  assert(!r.device.control_setting(0x7d26,640));
  assert(!r.device.control_setting(0x6126,751));
  assert(r.device.control_setting(0x0b21,1));assert(h.sends==1);
  assert(h.last_data==std::vector<uint8_t>({0x0b,0x21,1}));
  assert(!r.device.control_setting(0x0220,0)); // one bounded command at a time
  r.write_session(0);assert(r.writing()); // research window cannot revoke a native control
  h.done(true,answer({}));test_now+=5000;r.loop();
  assert(h.last_data==std::vector<uint8_t>({0x0b,0x21}));
  h.done(true,answer({1,1}));assert(!r.writing() && !r.research());
  r.write_setting(101,0x0220,0);assert(!r.writing()); // native authorization did not open research
  assert(r.device.control_holidays(true,2026,12,18,14,37));
  test_now+=5000;r.loop();h.done(true,{});
  auto wrong=broadcast(0x71,{3,37,14,18,12,26,0});wrong.src=0x70;
  h.on_frame(wrong);assert(r.writing());
  h.on_frame(broadcast(0x71,{3,37,14,18,12,26,0}));assert(!r.writing());
  assert(r.device.control_holidays(false));
  test_now+=5000;r.loop();h.done(true,{});
  h.on_frame(broadcast(0x71,{0,255,255,255,255,255,255}));assert(!r.writing());
  assert(r.device.control_setting(0x0b20,1));
  test_now+=5000;r.loop();assert(h.last_data==std::vector<uint8_t>({0x0b,0x20,1}));h.done(true,{});
  test_now+=5000;r.loop();assert(h.last_command==0x2001 && h.last_data==std::vector<uint8_t>({0x0b,0x20}));
  h.done(true,{});h.on_frame(broadcast(0x0e,{0x0b,0x20,1,0,1}));assert(!r.writing() && !r.research());
  // Queue authorization expires after 30 seconds; it never arms a research session.
  r.set_min_request_interval(60000);
  assert(r.device.control_setting(0x0220,0));auto sent=h.sends;
  test_now+=30000;r.loop();assert(!r.writing() && h.sends==sent);
  r.session(0);assert(!r.device.control_setting(0x0220,1));
  r.resume_acquisition();assert(r.normal() && !r.research());
  // Research expiry leaves an admitted native command and its confirmation running.
  r.set_min_request_interval(1);r.session(1);
  assert(r.device.control_holidays(false));h.done(true,{});
  test_now+=1000;r.loop();assert(r.writing() && !r.research() && !r.wedged());
  h.on_frame(broadcast(0x71,{0,255,255,255,255,255,255}));assert(!r.writing());
  // A queued native command cannot keep an unrelated research transport alive.
  ebus::EBUSHub rh;Probe q;q.set_hub(&rh);q.set_allow_writes(true);q.set_continuous_acquisition(true);q.setup();
  q.session(1);q.read_register(201,0x7c,0x2000,0x6313);
  assert(q.device.control_setting(0x0220,0));test_now+=1000;q.loop();assert(q.wedged());

}
void paired_energy_and_capacity() {
  test_now=100;ebus::EBUSHub hub;Probe core;core.set_hub(&hub);
  core.set_continuous_acquisition(true);
  core.add_pair_poll(0x7c,0x2000,0x40da,0x41da,300000,300000,10000,0,true);
  core.setup();
  assert(core.cache().get(0x7c,0x40da) && !core.cache().get(0x7c,0x40da)->seen);
  assert(core.cache().get(0x77,0x6147));
  for(int id=0;id<200;id++)core.cache().get(0x52,id,true);
  assert(core.cache().saturated && core.cache().get(0x7c,0x40da));
  core.loop();assert(hub.last_data==std::vector<uint8_t>({0x40,0xda,0x41,0xda}));
  hub.done(true,answer({3,0x72,0x40,0x17,0}));
  auto *low=core.cache().get(0x7c,0x40da),*high=core.cache().get(0x7c,0x41da);
  assert(low->seen && high->seen && low->observation==high->observation);
  core.loop();assert(hub.sends==1);
  // Export beyond the 64-event queue without a bulk snapshot allocation or drops.
  for(int n=0;n<200;n++)core.loop();
  const auto drops=core.dropped();test_logs.clear();core.cache_snapshot();
  for(int n=0;n<200;n++)core.loop();
  unsigned records=0;for(const auto &line:test_logs)if(line.find("\"kind\":\"cache\"")!=std::string::npos)records++;
  assert(records==128 && core.dropped()==drops && logged("cache_result"));
  // Explicit pairs never fall back to separate words after failure.
  test_now+=300000;core.loop();assert(hub.sends==2);hub.done(false,{});
  test_now+=300000;core.loop();assert(hub.sends==3);
  assert(hub.last_data==std::vector<uint8_t>({0x40,0xda,0x41,0xda}));hub.done(true,answer({0}));
  Acquisition acquisition;
  assert(acquisition.add_pair_poll(0x7c,0x2000,0x40da,0x41da,100,100,10,0,true));
  assert(!acquisition.add_poll(0x7c,0x2000,0x41da,100,100,10,0,true));
  assert(!acquisition.add_pair_poll(0xfe,0x2001,0x40da,0x41da,100,100,10,0,true));
  acquisition.grouping=true;acquisition.schedule(0);auto index=acquisition.select(0);
  acquisition.group(index);assert(acquisition.jobs[index].count==2 && acquisition.jobs[index].paired);
  uint32_t next{};assert(!acquisition.fresh_poll(acquisition.polls[0],0,next));
  auto *l=acquisition.cache.get(0x7c,0x40da,true),*h=acquisition.cache.get(0x7c,0x41da,true);
  l->seen=l->available=h->seen=h->available=true;l->observation=1;h->observation=2;
  assert(!acquisition.fresh_poll(acquisition.polls[0],0,next));
  h->observation=1;assert(acquisition.fresh_poll(acquisition.polls[0],0,next));
  // Opportunistic groups must not be pruned merely because their first word refreshed.
  test_now=100;ebus::EBUSHub grouped_hub;Probe grouped;grouped.set_hub(&grouped_hub);
  grouped.set_continuous_acquisition(true);grouped.set_group_reads(true);
  grouped.add_poll(0x7c,0x2000,0x6313,100,100,10000,1,true);
  grouped.add_poll(0x7c,0x2000,0x6413,100,100,10000,1,true);grouped.setup();
  grouped.loop();assert(grouped_hub.last_data.size()==4);grouped_hub.done(true,answer({3,0,2,0,2}));
  test_now=5100;grouped.engine().schedule(test_now);
  auto selected=grouped.engine().select(test_now);assert(selected>=0);grouped.engine().group(selected);
  auto *fresh=grouped.cache().get(0x7c,0x6313);fresh->received=test_now;
  grouped.loop();assert(grouped_hub.sends==2 && grouped_hub.last_data.size()==4);
  Acquisition capacity;
  for(unsigned n=0;n<MAX_POLLS;n++)assert(capacity.add_poll(0x52,0x2000,n,100,100,10,0,true));
  assert(!capacity.add_poll(0x52,0x2000,200,100,100,10,0,true));
}
void startup_list_lifecycle() {
 Acquisition a;uint8_t one[]={1},two[]={2};
 assert(a.add_startup_read(0x52,0x1234,one,1));assert(a.add_startup_read(0x52,0x1234,two,1));
 assert(!a.add_startup_read(0x52,0x1234,one,1));
 a.schedule(100);assert(a.select(100)<0);
 a.schedule(100,true);auto first=a.select(100);assert(first>=0);
 const int cancelled=a.jobs[first].startup_index;
 assert(cancelled>=0 && a.jobs[first].count==0);
 a.release(first,101,false); // Unsent pause/cancellation preserves the pending initial read.
 a.schedule(102,true);first=a.select(102);
 assert(a.jobs[first].startup_index!=cancelled);
 a.jobs[first].started=true;a.release(first,103,false);
 a.schedule(104,true);auto second=a.select(104);assert(a.jobs[second].startup_index==cancelled);
 a.jobs[second].started=true;a.release(second,105,true);
 a.schedule(100000,true);assert(a.select(100000)<0);
 // Profile-free startup transactions are rejected; research remains separately gated.
 test_now=100;ebus::EBUSHub hub;Research generic;generic.set_hub(&hub);
 generic.set_allow_active_reads(true);generic.set_continuous_acquisition(true);
 generic.add_startup_read(0x7c,0x2002,"000000");generic.setup();generic.loop();assert(hub.sends==0);
}
int main() {
  native_controls();
  continuous_sessions();
  startup_list_lifecycle();paired_energy_and_capacity();cache_and_scheduler();encoders();bounded_jobs_and_failures();
  test_now=6000;ebus::EBUSHub locked;Research passive;passive.set_hub(&locked);passive.setup();
  passive.session(60);passive.read_register(1,0x7c,0x2000,0x6313);passive.write_session(60);
  passive.submit_write(2,encode_setting(0x0220,1));assert(locked.passive && locked.sends==0);
  ebus::EBUSHub h;Probe r;r.set_hub(&h);r.setup();r.session(60);
  r.read_register(3,0x7c,0x2000,0x6313);assert(h.sends==1 && r.busy());
  r.read_register(4,0x7c,0x2000,0x6313); // joins in-flight request
  h.done(true,answer({1,0xca,0}));assert(!r.busy());flush(r);
  assert(logged("[25363,1,2,-1,0,1,0]"));
  r.read_cached(5,0x7c,0x2000,0x6313,1000,false);assert(h.sends==1);flush(r);assert(logged("cached"));
  r.read_register(6,0xfe,0x2001,0x6126);assert(h.sends==1); // queued, not rejected by rate gate
  test_now+=5000;r.loop();assert(h.sends==2);h.done(true,{});
  h.on_frame(broadcast(0x0e,{0x61,0x26}));flush(r); // invalid candidate cannot satisfy read
  auto s=r.engine().cache.get(0x77,0x6126);assert(!s || !s->seen);
  h.on_frame(broadcast(0x0e,{0x61,0x26,0x26,2,0x90,1,0xbc,2}));flush(r);
  assert(logged("broadcast_candidate"));assert(r.busy());
  test_now+=10001;r.loop();assert(!r.busy() && !r.wedged());
  // Broadcasts arriving while grouped polls wait must remove fresh members before dispatch.
  ebus::EBUSHub ph;Probe pr;pr.set_hub(&ph);pr.set_group_reads(true);pr.setup();pr.session(60);
  pr.read_register(70,0x7c,0x2000,0x6313);ph.done(true,answer({1,0xca,0}));
  pr.add_poll(0x7c,0x2000,0x6413,60000,100,10000,0,true);
  pr.loop(); // queues this poll behind the admission interval
  // Simulate a valid foreign synchronous response through the actual callback path.
  ebus::EBUSDecodedFrame pq;pq.src=0x77;pq.dst=0x7c;pq.pb=0x20;pq.sb=0;pq.data_len=2;pq.data[0]=0x64;pq.data[1]=0x13;
  ph.on_frame(pq);auto pa=pq;pa.src=0x7c;pa.dst=0x77;pa.data_len=3;pa.data[0]=1;pa.data[1]=0xca;pa.data[2]=0;
  test_now+=4950;ph.on_response(pa);test_now+=50;pr.loop();assert(ph.sends==1);
  assert(pr.engine().polls[0].next==test_now+50);
  // Configurable spacing also drives the upstream ceiling; a faster local interval is supported.
  r.set_min_request_interval(100);assert(h.rate==10.0f);r.read_register(7,0x7c,0x2000,0x6413);assert(h.sends==3);
  h.done(true,answer({1,0,1}));r.read_register(8,0x7c,0x2000,0x6513);
  test_now+=99;r.loop();assert(h.sends==3);test_now++;r.loop();assert(h.sends==4);
  test_now+=10001;r.loop();assert(h.passive && r.wedged());
  const auto losses=r.dropped();for(int i=0;i<70;i++)r.capture(false,std::vector<uint8_t>(32,0xaa));
  assert(r.dropped()>losses);flush(r);
  r.session(60);assert(h.passive);h.done(true,answer({1,0,1}));assert(r.wedged());
  // Writes require a separate configuration lock and bounded session.
  ebus::EBUSHub wh;Probe writer;writer.set_hub(&wh);writer.setup();writer.session(60);
  writer.write_session(60);writer.write_setting(11,0xde89,1);assert(wh.sends==0);
  writer.set_allow_writes(true);writer.write_session(60);writer.write_setting(12,0xde89,1);
  assert(wh.sends==1);wh.done(true,answer({}));assert(wh.sends==1);
  test_now+=5000;writer.loop();assert(wh.sends==2); // serialized verification read
  wh.done(true,answer({1,1}));flush(writer);assert(logged("confirmed"));
  writer.write_setting(13,0x6126,550);test_now+=5000;writer.loop();wh.done(true,{});
  // Our own echo and external command announcements do not establish adoption.
  auto external=broadcast(0x20,{0x61,0x26,0x26,2});wh.on_frame(external);
  test_now+=30001;writer.loop();flush(writer);assert(logged("unconfirmed"));
  writer.session(0);assert(wh.passive);
  // Queue expiry and session cancellation do not send stale pending jobs.
  ebus::EBUSHub qh;Probe q;q.set_hub(&qh);q.setup();q.session(60);q.set_min_request_interval(60000);
  q.read_register(20,0x7c,0x2000,0x6313);qh.done(true,answer({1,0,0}));
  q.read_register(21,0x7c,0x2000,0x6413);test_now+=31000;q.loop();q.session(0);
  assert(qh.sends==1);
  // Foreign source conflict immediately disables all admission.
  ebus::EBUSHub ch;Probe c;c.set_hub(&ch);c.setup();auto f=broadcast(0x10,{0x61,0x47,0,0,0});f.src=0x31;
  ch.on_frame(f);c.session(60);assert(ch.passive);
  // Session expiry across wrap.
  test_now=0xfffffff0;ebus::EBUSHub wrap;Probe wr;wr.set_hub(&wrap);wr.setup();wr.session(1);
  test_now=1000;wr.loop();assert(wrap.passive);
}
