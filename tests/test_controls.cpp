#include "../components/bridgenet_aquanext/bridgenet_aquanext.h"
#include "esphome/core/hal.h"
#include <cassert>
#include <cstdlib>
using namespace esphome;
using namespace esphome::bridgenet;
struct End : HolidayEnd {using HolidayEnd::HolidayEnd;using HolidayEnd::control;};
struct Gateway : Research {bool pending() const {return write_.used;}bool research() const {return armed();}};
ebus::EBUSDecodedFrame message(uint8_t command,std::initializer_list<uint8_t> data) {
  ebus::EBUSDecodedFrame f;f.src=0x77;f.dst=0xfe;f.pb=0x20;f.sb=command;f.data_len=data.size();
  std::copy(data.begin(),data.end(),f.data);return f;
}
int main() {
  setenv("TZ","CET-1CEST,M3.5.0,M10.5.0/3",1);tzset();test_now=100;
  ebus::EBUSHub h;Gateway g;AquanextProfile p;p.set_core(&g);
  g.set_hub(&h);g.set_allow_active_reads(true);g.set_continuous_acquisition(true);g.set_allow_writes(true);g.setup();
#ifdef BRIDGENET_REAL_TIMEZONE
  setenv("TZ","UTC0",1);tzset();
  p.setup();
  assert(!local_timezone_ready());
  ESPTime premature{};premature.year=2026;premature.month=12;premature.day_of_month=15;
  premature.hour=11;premature.minute=34;premature.recalc_timestamp_utc(false);
  premature=ESPTime::from_epoch_local(premature.timestamp);
  {
    ebus::EBUSHub hub;Gateway gateway;AquanextProfile profile;profile.set_core(&gateway);
    gateway.set_hub(&hub);gateway.set_allow_active_reads(true);gateway.set_continuous_acquisition(true);
    gateway.set_allow_writes(true);gateway.setup();
    hub.on_frame(message(0x70,{30,12,15,12,2,26}));profile.sync_clock(premature);
    assert(hub.sends==0);
  }
  assert(h.sends==0 && local_timestamp(2026,12,18,14,37).empty());
  time::set_global_tz(time::ParsedTimezone{}); // Genuine UTC must count as received.
  assert(local_timezone_ready());
  assert(local_timestamp(2026,7,10,12,0)=="2026-07-10T12:00:00Z");
  time::ParsedTimezone paris{};paris.std_offset_seconds=-3600;paris.dst_offset_seconds=-7200;
  paris.dst_start={7200,0,time::DSTRuleType::MONTH_WEEK_DAY,3,5,0};
  paris.dst_end={10800,0,time::DSTRuleType::MONTH_WEEK_DAY,10,5,0};
  time::set_global_tz(paris);
#endif
  End end(&p);p.set_holiday_end(&end);
  datetime::DateTimeCall call;call.y=2026;call.m=12;call.d=18;call.h=14;call.mi=37;
  end.control(call);assert(h.sends==1 && !end.has_state()); // no optimistic state
  assert(h.last_command==0x2071 && h.last_data==std::vector<uint8_t>({3,37,14,18,12,26,0}));
  h.done(true,{});h.on_frame(message(0x71,{3,37,14,18,12,26,0}));assert(end.has_state() && !g.pending());
  h.on_frame(message(0x71,{0,255,255,255,255,255,255}));assert(!end.has_state());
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
    profile.sync_clock(current);assert(hub.sends==unsigned(correction));
  };
  drift_trial(12,31,59,0,false);
  drift_trial(12,32,0,0,true);
  drift_trial(12,28,1,0,false);
  drift_trial(12,28,0,0,true);
  drift_trial(12,32,0,60000,false);
  drift_trial(7,32,0,0,true);
}
