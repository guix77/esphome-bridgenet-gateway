#include "../components/bridgenet_aquanext/bridgenet_aquanext.h"
#include "esphome/core/hal.h"
#include <cassert>
#include <cstdlib>
using namespace esphome;
using namespace esphome::bridgenet;
struct End : HolidayEnd {
  using HolidayEnd::HolidayEnd;using HolidayEnd::control;
  std::vector<int> prepared() const {return {year_,month_,day_,hour_,minute_};}
};
struct Gateway : Research {bool pending() const {return write_.used || confirmation_.used;}bool research() const {return armed();}
  bool confirming() const {return confirmation_.used;}
  bool outcome(const char *status) {Event e;bool found=false;while(events_.pop(e))if(std::string(e.kind)=="write_result" && std::string(e.status)==status)found=true;return found;}
};
ebus::EBUSDecodedFrame message(uint8_t command,std::initializer_list<uint8_t> data) {
  ebus::EBUSDecodedFrame f;f.src=0x77;f.dst=0xfe;f.pb=0x20;f.sb=command;f.data_len=data.size();
  std::copy(data.begin(),data.end(),f.data);return f;
}
struct ObservedProfile : AquanextProfile {
  const BroadcastState &real_holidays() const {return broadcast_state_[2];}
};
void setting_optimism() {
  for(unsigned index=0;index<7;index++)for(int direction=0;direction<2;direction++)for(int outcome=0;outcome<5;outcome++) {
    test_now=100;ebus::EBUSHub h;Gateway g;AquanextProfile p;p.set_core(&g);
    g.set_hub(&h);g.set_allow_active_reads(true);g.set_continuous_acquisition(true);
    g.set_allow_writes(true);g.setup();g.set_min_request_interval(1);
    switch_::Switch sw;select::Select sel;
    if(index<5)p.set_control_switch(index,&sw);else p.set_control_select(index-5,&sel);
    const auto reg=OPTIMISTIC_CONTROL_IDS[index];
    const uint8_t low=index==6?1:0,high=index>=5?2:1;
    const uint8_t old=direction?high:low,requested=direction?low:high;
    auto sample=[&](uint8_t value) {
      return message(0x0f,{uint8_t(reg>>8),uint8_t(reg),value,0});
    };
    auto shown=[&](int value) {
      if(index<5)return sw.has_state() && sw.state==bool(value);
      return sel.has_state() && sel.active_index().value_or(99)==unsigned(value)-(index==6?1:0);
    };
    auto unknown=[&]() {return index<5?!sw.has_state():!sel.has_state();};
    const bool observed=outcome!=3;
    if(observed){h.on_frame(sample(old));p.publish();assert(shown(old));}
    else assert(unknown());
    g.set_allow_writes(false);assert(!p.control_setting(reg,requested));
    assert(observed?shown(old):unknown());assert(h.sends==0);g.set_allow_writes(true);
    assert(!p.control_setting(reg,9));assert(h.sends==0); // Keep wire validation.
    assert(p.control_setting(reg,requested));assert(h.sends==1);
    assert(observed?shown(old):unknown()); // Admission alone never publishes intent.
    const auto revision=g.cache().revision;
    if(outcome==2) {
      h.done(false,{});assert(shown(old) && !g.pending());
      test_now+=30000;g.loop();assert(h.sends==1);continue;
    }
    h.done(true,{});assert(shown(requested));
    assert(g.cache().revision==revision);
    assert(observed?p.value(reg)==old:std::isnan(p.value(reg)));
    assert(!p.control_setting(reg,old) && h.sends==1); // No replacement/retry queue.
    if(outcome==3) {
      // With no real state, expiration must withdraw the optimistic publication.
      g.set_min_request_interval(60000);test_now+=30000;g.loop();
      assert(unknown() && !g.pending() && std::isnan(p.control_value(reg)));
      assert(h.sends==1);continue;
    }
    // Run the existing verification once. Its old device value must not flash in HA.
    test_now+=1;g.loop();assert(h.sends==2);
    if(h.last_dst==0xfe) {h.done(true,{});h.on_frame(sample(old));}
    else {
      ebus::EBUSResponse response;response.src=0x7c;response.dst=0x31;
      response.data={1,old};h.done(true,response);
    }
    for(int n=0;n<3;n++){test_now+=1;g.loop();assert(shown(requested));}
    assert(p.value(reg)==old && g.pending());
    // Invalid source/value cannot confirm or replace the real value.
    auto bad=sample(requested);bad.src=0x70;h.on_frame(bad);p.publish();assert(g.pending());
    h.on_frame(sample(9));p.publish();assert(shown(requested) && g.pending());
    h.on_frame(sample(old));p.publish();assert(shown(requested) && g.pending());
    if(outcome==0) {
      h.on_frame(sample(requested));assert(!g.pending() && shown(requested));
      assert(p.value(reg)==requested && g.outcome("confirmed"));
      h.on_frame(sample(old));p.publish();assert(shown(old)); // Optimism really ended.
    } else if(outcome==4) {
      g.session(0);assert(!g.pending() && shown(old));g.resume_acquisition();
    } else {
      test_now+=30000;g.loop();assert(!g.pending() && shown(old));
      assert(g.outcome("unconfirmed"));
      h.on_frame(sample(requested));p.publish();assert(shown(requested)); // Late truth accepted.
    }
    const auto sends=h.sends;
    test_now+=60000;g.loop();g.loop();assert(h.sends==sends); // No command resend.
  }
  // Admission failure and an unexpected slave response never publish intent.
  for(bool admit:{false,true}) {
    test_now=100;ebus::EBUSHub h;Gateway g;AquanextProfile p;p.set_core(&g);
    switch_::Switch sw;p.set_control_switch(1,&sw);
    g.set_hub(&h);g.set_allow_active_reads(true);g.set_continuous_acquisition(true);
    g.set_allow_writes(true);g.setup();h.admit=admit;
    assert(p.control_setting(0x0c88,1));
    if(admit){ebus::EBUSResponse response;response.data={1};h.done(true,response);}
    assert(!sw.has_state() && !g.pending());
  }
  // A queued request that expires has never been displayed optimistically.
  test_now=100;ebus::EBUSHub h;Gateway g;AquanextProfile p;p.set_core(&g);
  switch_::Switch sw;p.set_control_switch(0,&sw);
  g.set_hub(&h);g.set_allow_active_reads(true);g.set_continuous_acquisition(true);
  g.set_allow_writes(true);g.setup();g.set_min_request_interval(60000);
  assert(p.control_setting(0x0220,1));h.done(true,{});g.session(0);g.resume_acquisition();
  assert(p.control_setting(0x0220,0));assert(!sw.has_state());
  test_now+=30000;g.loop();assert(!sw.has_state() && h.sends==1 && !g.pending());
}
void holiday_optimism() {
  test_now=100;ebus::EBUSHub h;Gateway g;ObservedProfile p;p.set_core(&g);
  g.set_hub(&h);g.set_allow_active_reads(true);g.set_continuous_acquisition(true);g.set_allow_writes(true);g.setup();
  g.set_min_request_interval(1);
  End draft(&p);p.set_holiday_end(&draft);
  text_sensor::TextSensor actual;binary_sensor::BinarySensor active;
  p.set_business_text(3,&actual);p.set_holidays(&active);
  datetime::DateTimeCall date;date.y=2026;date.m=12;date.d=29;date.h=18;date.mi=30;draft.control(date);
  h.admit=false;assert(p.program_holidays());assert(!g.pending() && !active.has_state());
  h.admit=true;test_now+=1;assert(p.program_holidays());
  assert(!active.has_state() && !actual.has_state()); // Admission does not publish optimism.
  h.done(false,{});assert(!active.has_state() && !g.pending()); // Failed emission does not either.
  test_now+=1;assert(p.program_holidays());h.done(true,{});
  assert(active.state && actual.state=="2026-12-29T17:30:00Z" && g.confirming());
  assert(!p.real_holidays().seen && p.real_holidays().observation==0); // No synthetic protocol sample.
  auto sends=h.sends;
  test_now+=359999;g.loop();assert(active.has_state() && active.state && g.confirming());
  test_now+=1;g.loop();assert(!g.pending() && !active.has_state() && !actual.has_state());
  assert(!p.real_holidays().seen && h.sends==sends && g.outcome("unconfirmed"));
  // Late device adoption is processed normally after rollback, with no retry.
  h.on_frame(message(0x71,{3,30,18,29,12,26,0}));
  assert(active.state && actual.state=="2026-12-29T17:30:00Z" && h.sends==sends);
  auto observed=p.real_holidays();
  test_now+=1;assert(p.control_holidays(false));
  assert(active.state && actual.has_state());h.done(true,{});
  assert(active.has_state() && !active.state && !actual.has_state());
  assert(p.real_holidays().observation==observed.observation && p.real_holidays().data[0]==3);
  // A contradictory CET date updates rollback state without replacing pending optimism.
  h.on_frame(message(0x71,{3,45,19,30,12,26,0}));
  assert(!active.state && !actual.has_state() && p.real_holidays().data[3]==30);
  observed=p.real_holidays();
  h.on_frame(message(0x71,{3,45,19,31,2,26,0})); // Invalid date cannot destroy the rollback sample.
  h.on_frame(message(0x71,{0,0,0}));
  assert(p.real_holidays().observation==observed.observation);
  test_now+=360000;g.loop();
  assert(!g.pending() && active.state && actual.state=="2026-12-30T18:45:00Z");
  assert(draft.prepared()==std::vector<int>({2026,12,29,18,30}));
  h.on_frame(message(0x71,{0,0,0,0,0,0,0}));
  assert(!active.state && !actual.has_state() && draft.has_state());
  // A newer explicit send supersedes presentation; an older reply cannot confirm it.
  test_now+=1;assert(p.program_holidays());h.done(true,{});assert(active.state);
  test_now+=1;assert(p.control_holidays(false));h.done(true,{});
  assert(!active.state && !actual.has_state() && g.outcome("unconfirmed_superseded"));
  h.on_frame(message(0x71,{3,30,18,29,12,26,0}));assert(!active.state && g.confirming());
  h.on_frame(message(0x71,{0,255,255,255,255,255,255}));
  assert(!active.state && !actual.has_state() && !g.pending() && g.outcome("confirmed"));
  // Ending authorization also rolls back optimistic state without touching the draft.
  test_now+=1;assert(p.program_holidays());h.done(true,{});assert(active.state);
  g.session(0);assert(!active.state && !g.pending() && draft.has_state());
}
void holiday_controls() {
  test_now=100;
  ebus::EBUSHub h;Gateway g;AquanextProfile p;p.set_core(&g);
  g.set_hub(&h);g.set_allow_active_reads(true);g.set_continuous_acquisition(true);g.set_allow_writes(true);g.setup();
  g.set_min_request_interval(1);
  End end(&p);p.set_holiday_end(&end);
  text_sensor::TextSensor actual;binary_sensor::BinarySensor active;
  p.set_business_text(3,&actual);p.set_holidays(&active);
  assert(!p.program_holidays() && h.sends==0); // No invented date.
  h.on_frame(message(0x71,{3,0,12,20,12,26,0}));
  assert(end.prepared()==std::vector<int>({2026,12,20,12,0})); // Unedited input may follow the device.
  h.on_frame(message(0x71,{0,0,0,0,0,0,0}));assert(!end.has_state());
  const auto initial_publishes=end.publishes;
  g.set_allow_writes(false);
  datetime::DateTimeCall date;date.y=2026;date.m=12;date.d=29;
  end.control(date);assert(h.sends==0 && end.has_state() && !g.pending());
  assert(end.prepared()==std::vector<int>({2026,12,29,12,0}));
  // HA reconstructs each full call from the immediately published draft.
  datetime::DateTimeCall time=date;time.h=18;time.mi=30;end.control(time);
  time.mi=35;end.control(time);
  assert(end.publishes==initial_publishes+3 && end.prepared()==std::vector<int>({2026,12,29,18,35}));
  assert(h.sends==0 && !actual.has_state() && active.has_state() && !active.state);
  h.on_frame(message(0x71,{3,0,0,29,12,26,0}));
  assert(actual.state=="2026-12-28T23:00:00Z" && active.state);
  assert(end.prepared()==std::vector<int>({2026,12,29,18,35})); // Observations never overwrite an edited draft.
  assert(!p.program_holidays() && h.sends==0); // Applying still requires write capability.
  g.set_allow_writes(true);
  assert(p.program_holidays());assert(h.sends==1);
  assert(!p.program_holidays() && h.sends==1); // No coalescing/retry queue for button presses.
  assert(h.last_data==std::vector<uint8_t>({3,35,18,29,12,26,0}));
  h.done(true,{});assert(g.confirming());
  // Editing while a command waits only changes the draft, never the sent snapshot.
  time.d=30;time.h=19;time.mi=45;end.control(time);assert(h.sends==1);
  h.on_frame(message(0x71,{3,0,0,29,12,26,0}));assert(g.confirming());
  // A setting can be sent and confirmed during the 360-second holiday wait.
  test_now+=1;assert(p.control_setting(0x0220,1));assert(h.last_command==0x200e);h.done(true,{});
  test_now+=1;g.loop();assert(h.last_command==0x2001);h.done(true,{});
  auto adopted=message(0x0e,{2,0x20,1,0,1});h.on_frame(adopted);assert(g.confirming());
  test_now+=214129;g.loop();assert(g.confirming());
  h.on_frame(message(0x71,{3,35,18,29,12,26,0}));assert(!g.pending() && g.outcome("confirmed"));
  assert(actual.state=="2026-12-29T17:35:00Z");
  assert(end.prepared()==std::vector<int>({2026,12,30,19,45}));
  auto writes=h.sends;g.loop();assert(h.sends==writes); // New draft is never applied automatically.
  // Both established stop replies confirm, but malformed/mixed payloads do not.
  for(bool zeros:{false,true}) {
    assert(p.control_holidays(false));h.done(true,{});
    auto f=message(0x71,{0,255,255,255,255,255,255});
    if(zeros)std::fill(f.data,f.data+7,0);
    auto wrong=f;wrong.src=0x70;h.on_frame(wrong);assert(g.confirming());
    wrong=f;wrong.dst=0x7c;h.on_frame(wrong);assert(g.confirming());
    wrong=f;wrong.data_len=6;h.on_frame(wrong);assert(g.confirming());
    wrong=f;wrong.data_len=8;h.on_frame(wrong);assert(g.confirming());
    wrong=f;wrong.data[2]=1;h.on_frame(wrong);assert(g.confirming());
    test_now+=269531;g.loop();h.on_frame(f);assert(!g.pending());
    assert(!active.state && !actual.has_state());
    assert(end.has_state() && end.prepared()==std::vector<int>({2026,12,30,19,45}));
    test_now+=1;
  }
  assert(p.control_holidays(false));h.done(true,{});auto sends=h.sends;
  test_now+=359999;g.loop();assert(g.confirming());
  test_now+=1;g.loop();assert(!g.pending() && g.outcome("unconfirmed") && h.sends==sends);
  h.on_frame(message(0x71,{0,0,0,0,0,0,0}));assert(!g.pending()); // late adoption never retries
  // Other commands retain the configured 30-second confirmation deadline.
  assert(p.control_setting(0x0220,0));h.done(true,{});sends=h.sends;
  test_now+=30000;g.loop();assert(!g.pending()); // no scheduled read before timeout
  assert(h.sends==sends && g.outcome("unconfirmed"));
  // Native holiday confirmation survives research expiry but an advanced one does not.
  g.session(1);assert(p.control_holidays(false));test_now+=1;g.loop();h.done(true,{});
  test_now+=1000;g.loop();assert(g.confirming() && !g.research());
  g.session(0);assert(!g.pending());g.resume_acquisition();
  g.session(200);g.write_session(200);g.submit_write(42,encode_holidays(false,0,0,0,0,0,0));
  h.done(true,{});assert(g.confirming());g.write_session(0);assert(!g.pending());
  g.session(0);g.resume_acquisition();
}
void clock_diagnostic() {
  test_now=100;ebus::EBUSHub hub;Gateway gateway;AquanextProfile profile;
  profile.set_core(&gateway);gateway.set_hub(&hub);
  gateway.set_allow_active_reads(true);gateway.set_continuous_acquisition(true);
  gateway.set_allow_writes(true);gateway.setup();
  binary_sensor::BinarySensor problem;profile.set_clock_out_of_sync(&problem);
  profile.publish_clock_status(ESPTime{});assert(!problem.has_state());
  time_t observed{};assert(local_epoch(2026,12,15,12,30,observed));
  auto reference=[&](int seconds){return ESPTime::from_epoch_local(observed+seconds);};
  profile.publish_clock_status(reference(0));assert(!problem.has_state());
  hub.on_frame(message(0x70,{30,12}));
  profile.publish_clock_status(reference(0));assert(!problem.has_state());
  hub.on_frame(message(0x70,{30,12,15,12,2,26}));
  // The diagnostic works with Sync clock off and never transmits anything.
  profile.publish_clock_status(reference(119));
  assert(problem.has_state() && !problem.state && problem.publishes==1);
  profile.publish_clock_status(reference(-119));assert(problem.publishes==1);
  profile.publish_clock_status(reference(120));assert(problem.state && problem.publishes==2);
  profile.publish_clock_status(reference(-120));assert(problem.state && problem.publishes==2);
  profile.publish_clock_status(reference(121));assert(problem.publishes==2);
  profile.publish_clock_status(ESPTime{});assert(problem.state && problem.publishes==2);
  // Stale observations and malformed replacements retain the last valid state.
  test_now+=120000;profile.publish_clock_status(reference(120));
  assert(problem.state && problem.publishes==2);
  hub.on_frame(message(0x70,{30,12,30,2,2,26}));
  profile.publish_clock_status(reference(0));assert(problem.state && problem.publishes==2);
  hub.on_frame(message(0x70,{30,12,15,12,8,26}));
  profile.publish_clock_status(reference(0));assert(problem.state && problem.publishes==2);
  hub.on_frame(message(0x70,{30,12,15,12,2,26}));
  test_now+=60000;profile.publish_clock_status(reference(60));
  assert(!problem.state && problem.publishes==3); // Include observation age.
  profile.publish_clock_status(reference(60));assert(problem.publishes==3);
  hub.on_frame(message(0x70,{30,12}));
  profile.publish_clock_status(reference(600));assert(!problem.state && problem.publishes==3);
  for(auto invalid:{message(0x70,{30,2,29,3,7,26}),message(0x70,{30,2,25,10,7,26})}) {
    hub.on_frame(invalid);profile.publish_clock_status(reference(600));
    assert(!problem.state && problem.publishes==3); // Reject DST gaps and folds.
  }
  assert(hub.sends==0 && !gateway.research() && !gateway.pending());
  // A fresh device sample remains usable across monotonic-millisecond wraparound.
  test_now=UINT32_MAX-1000;hub.on_frame(message(0x70,{30,12,15,12,2,26}));
  test_now+=60000;profile.publish_clock_status(reference(179));
  assert(!problem.state && problem.publishes==3);
  profile.publish_clock_status(reference(180));assert(problem.state && problem.publishes==4);
}
void sunday_clock_sync() {
  test_now=100;ebus::EBUSHub hub;Gateway gateway;AquanextProfile profile;
  profile.set_core(&gateway);gateway.set_hub(&hub);gateway.set_allow_active_reads(true);
  gateway.set_continuous_acquisition(true);gateway.set_allow_writes(true);gateway.setup();
  binary_sensor::BinarySensor problem;text_sensor::TextSensor clock;
  profile.set_clock_out_of_sync(&problem);profile.set_business_text(2,&clock);
  time_t target{};assert(local_epoch(2026,12,20,17,32,target));
  const auto now=ESPTime::from_epoch_local(target);
  hub.on_frame(message(0x70,{25,17,20,12,0,26,0}));
  assert(clock.state=="2026-12-20T16:25:00Z");
  profile.publish_clock_status(now);assert(problem.state);
  profile.sync_clock(now);assert(hub.sends==1 && hub.last_command==0x2070);
  assert(hub.last_data==std::vector<uint8_t>({32,17,20,12,0,26}));
  hub.done(true,{});hub.on_frame(message(0x70,{32,17,20,12,0,26,0}));
  assert(!gateway.pending() && gateway.outcome("confirmed"));
  profile.publish_clock_status(now);assert(!problem.state);
  assert(clock.state=="2026-12-20T16:32:00Z");
  // Sunday 0 refreshes acquisition state as well as the published timestamp.
  test_now+=299999;hub.on_frame(message(0x70,{32,17,20,12,0,26,0}));
  test_now+=1;profile.publish_clock_status(now);profile.sync_clock(now);
  assert(!problem.state && hub.sends==1);
}
void missing_clock_sync() {
  for(uint32_t start:{100u,0xffff0000u}) {
    test_now=start;ebus::EBUSHub hub;Gateway gateway;AquanextProfile profile;
    profile.set_core(&gateway);gateway.set_hub(&hub);gateway.set_allow_active_reads(true);
    gateway.set_continuous_acquisition(true);gateway.set_allow_writes(true);gateway.setup();
#ifdef BRIDGENET_REAL_TIMEZONE
    const auto timezone=time::get_global_tz();
#endif
    profile.setup();
#ifdef BRIDGENET_REAL_TIMEZONE
    time::set_global_tz(timezone);
#endif
    ESPTime now{};now.year=2026;now.month=12;now.day_of_month=15;
    now.hour=12;now.minute=34;now.recalc_timestamp_local();now=ESPTime::from_epoch_local(now.timestamp);
    auto traffic=[&]() {hub.on_frame(message(0x04,{0,0,0}));};
    binary_sensor::BinarySensor problem;profile.set_clock_out_of_sync(&problem);
    profile.publish_clock_status(ESPTime{});assert(!problem.has_state());
    test_now=start+299999;traffic();profile.sync_clock(now);assert(hub.sends==0);
    profile.publish_clock_status(now);assert(!problem.has_state());
    test_now=start+300000;profile.sync_clock(ESPTime{});assert(hub.sends==0);
    profile.publish_clock_status(ESPTime{});assert(problem.has_state() && problem.state);
    // Unrelated bus traffic does not establish equipment presence.
    test_now=start+420000;auto unrelated=message(0x04,{0,0,0});unrelated.src=0x10;
    hub.on_frame(unrelated);profile.sync_clock(now);assert(hub.sends==0);
    traffic();profile.sync_clock(now);assert(hub.sends==1 && hub.last_command==0x2070);
    profile.publish_clock_status(now);assert(problem.state); // A queued correction is not confirmation.
    hub.done(true,{});test_now+=30001;gateway.loop();
    test_now=start+420000+3599999;traffic();profile.sync_clock(now);assert(hub.sends==1);
    test_now++;hub.on_frame(message(0x70,{255,255,0,0,0,0}));
    profile.sync_clock(now);assert(hub.sends==2); // Invalid broadcasts do not reset absence.
    hub.done(true,{});hub.on_frame(message(0x70,{34,12,15,12,2,26}));assert(!gateway.pending());
    profile.publish_clock_status(ESPTime{});assert(problem.state); // HA time is needed to clear.
    profile.publish_clock_status(now);assert(!problem.state);
    test_now+=299999;profile.publish_clock_status(now);assert(!problem.state);
    test_now++;profile.publish_clock_status(now);assert(problem.state);
    traffic();profile.sync_clock(now);assert(hub.sends==2);
    // Fresh valid time restores the ordinary drift path and its five-minute spacing.
    hub.on_frame(message(0x70,{30,12,15,12,2,26}));profile.sync_clock(now);assert(hub.sends==3);
  }
}
void queued_clock_sync() {
  for(int scenario=0;scenario<4;scenario++) {
    test_now=100;ebus::EBUSHub hub;Gateway gateway;AquanextProfile profile;
    profile.set_core(&gateway);gateway.set_hub(&hub);gateway.set_allow_active_reads(true);
    gateway.set_continuous_acquisition(true);gateway.set_allow_writes(true);
    time::RealTimeClock source;profile.set_clock_source(&source);
    time_t epoch{};assert(local_epoch(2026,12,22,8,23,epoch));
    source.current=ESPTime::from_epoch_local(epoch);
    gateway.add_poll(0x7c,0x2000,0x6713,60000,60000,10000,0,true);
    gateway.setup();gateway.loop();assert(hub.sends==1);
    hub.on_frame(message(0x70,{22,7,22,12,2,26,0}));
    // Admission must use the epoch even if the caller retained old local fields.
    auto mixed=source.current;mixed.hour=7;profile.sync_clock(mixed);
    assert(gateway.pending() && hub.sends==1);
    test_now+=5000;
    if(scenario==0)hub.on_frame(message(0x70,{23,8,22,12,2,26,0}));
    if(scenario==1)source.current=ESPTime{};
    if(scenario==2)source.current=ESPTime::from_epoch_local(epoch+60);
    hub.done(true,{0x7c,0x31,0x20,0,{1,0x5e,1}});gateway.loop();
    if(scenario<2)assert(hub.sends==1 && !gateway.pending());
    else {
      assert(hub.sends==2 && hub.last_command==0x2070);
      assert(hub.last_data==std::vector<uint8_t>({uint8_t(scenario==2?24:23),8,22,12,2,26}));
    }
  }
}
int main() {
  setting_optimism();
  setenv("TZ","CET-1CEST,M3.5.0,M10.5.0/3",1);tzset();test_now=100;
  ebus::EBUSHub h;Gateway g;AquanextProfile p;p.set_core(&g);
  g.set_hub(&h);g.set_allow_active_reads(true);g.set_continuous_acquisition(true);g.set_allow_writes(true);g.setup();
#ifdef BRIDGENET_REAL_TIMEZONE
  setenv("TZ","UTC0",1);tzset();
#ifdef USE_HOMEASSISTANT_TIMEZONE
  p.setup();
  assert(!local_timezone_ready());
  ESPTime premature{};premature.year=2026;premature.month=12;premature.day_of_month=15;
  premature.hour=11;premature.minute=34;premature.recalc_timestamp_utc(false);
  premature=ESPTime::from_epoch_local(premature.timestamp);
  {
    ebus::EBUSHub hub;Gateway gateway;AquanextProfile profile;profile.set_core(&gateway);
    gateway.set_hub(&hub);gateway.set_allow_active_reads(true);gateway.set_continuous_acquisition(true);
    gateway.set_allow_writes(true);gateway.setup();
    binary_sensor::BinarySensor problem;profile.set_clock_out_of_sync(&problem);
    hub.on_frame(message(0x70,{30,12,15,12,2,26}));profile.sync_clock(premature);
    profile.publish_clock_status(premature);assert(!problem.has_state());
    assert(hub.sends==0);
  }
  assert(h.sends==0 && local_timestamp(2026,12,18,14,37).empty());
  time::set_global_tz(time::ParsedTimezone{}); // Genuine UTC must count as received.
  assert(local_timezone_ready());
  assert(local_timestamp(2026,7,10,12,0)=="2026-07-10T12:00:00Z");
#endif
  time::ParsedTimezone paris{};paris.std_offset_seconds=-3600;paris.dst_offset_seconds=-7200;
  paris.dst_start={7200,0,time::DSTRuleType::MONTH_WEEK_DAY,3,5,0};
  paris.dst_end={10800,0,time::DSTRuleType::MONTH_WEEK_DAY,10,5,0};
  time::set_global_tz(paris);
#ifndef USE_HOMEASSISTANT_TIMEZONE
  p.setup();assert(local_timezone_ready());
  assert(local_timestamp(2026,12,22,7,22)=="2026-12-22T06:22:00Z");
#endif
#endif
  queued_clock_sync();
  holiday_optimism();
  holiday_controls();
  clock_diagnostic();
  sunday_clock_sync();
  missing_clock_sync();
  test_now=100;
  End end(&p);p.set_holiday_end(&end);
  datetime::DateTimeCall call;call.y=2026;call.m=12;call.d=18;call.h=14;call.mi=37;
  end.control(call);assert(h.sends==0 && end.has_state());
  assert(p.program_holidays() && h.sends==1);
  assert(h.last_command==0x2071 && h.last_data==std::vector<uint8_t>({3,37,14,18,12,26,0}));
  h.done(true,{});h.on_frame(message(0x71,{3,37,14,18,12,26,0}));assert(end.has_state() && !g.pending());
  h.on_frame(message(0x71,{0,255,255,255,255,255,255}));assert(end.has_state()); // Prepared date survives stop.
  auto sent=h.sends;call.m=3;call.d=29;call.h=2;end.control(call);assert(h.sends==sent); // DST gap
  call.m=10;call.d=25;end.control(call);assert(h.sends==sent); // ambiguous hour
  call.m=12;call.d=18;call.s=1;end.control(call);assert(h.sends==sent); // minute resolution
  // Automatic synchronization requires valid HA time and fresh passive device time.
  ESPTime now{};p.sync_clock(now);assert(h.sends==sent);
  now.year=2026;now.month=12;now.day_of_month=15;now.hour=11;now.minute=34;now.recalc_timestamp_utc(false);
  now=ESPTime::from_epoch_local(now.timestamp);
  p.sync_clock(now);assert(h.sends==sent); // no observed device clock
  // Compare actual epoch seconds rather than formatted calendar strings.
  time_t observed{};assert(local_epoch(2026,12,15,12,33,observed));
  assert(observed==now.timestamp-60);
  test_now+=5000;h.on_frame(message(0x70,{33,12,15,12,2,26}));p.sync_clock(now);assert(h.sends==sent); // <2 minutes
  h.on_frame(message(0x70,{30,12,15,12,2,26}));p.sync_clock(now);assert(h.sends==sent+1);
  assert(h.last_command==0x2070 && !g.research());h.done(true,{});
  h.on_frame(message(0x70,{34,12,15,12,2,26}));assert(!g.pending());
  h.on_frame(message(0x70,{30,12,15,12,2,26}));p.sync_clock(now);assert(h.sends==sent+1); // backoff
  test_now+=300000;p.sync_clock(now);assert(h.sends==sent+1); // stale observation
  // Thresholds use epoch seconds in both seasons and include observation age.
  auto drift_trial=[](int month,int minute,int second,uint32_t age,bool correction) {
    test_now=100;ebus::EBUSHub hub;Gateway gateway;AquanextProfile profile;
    profile.set_core(&gateway);gateway.set_hub(&hub);gateway.set_allow_active_reads(true);
    gateway.set_continuous_acquisition(true);gateway.set_allow_writes(true);gateway.setup();
    hub.on_frame(message(0x70,{30,12,15,uint8_t(month),2,26}));
    ESPTime current{};current.year=2026;current.month=month;current.day_of_month=15;
    current.hour=12;current.minute=minute;current.second=second;current.recalc_timestamp_local();
    current=ESPTime::from_epoch_local(current.timestamp);test_now+=age;
    binary_sensor::BinarySensor problem;profile.set_clock_out_of_sync(&problem);
    profile.publish_clock_status(current);
    assert(problem.has_state() && problem.state==correction && hub.sends==0);
    profile.sync_clock(current);assert(hub.sends==unsigned(correction));
  };
  drift_trial(12,31,59,0,false);
  drift_trial(12,32,0,0,true);
  drift_trial(12,28,1,0,false);
  drift_trial(12,28,0,0,true);
  drift_trial(12,32,0,60000,false);
  drift_trial(7,32,0,0,true);
}
