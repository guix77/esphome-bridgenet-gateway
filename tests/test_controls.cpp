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
  now.hour=12; // local Paris fields, UTC timestamp above
  p.sync_clock(now);assert(h.sends==sent); // no observed device clock
  test_now+=5000;h.on_frame(message(0x70,{33,12,15,12,2,26}));p.sync_clock(now);assert(h.sends==sent); // <2 minutes
  h.on_frame(message(0x70,{30,12,15,12,2,26}));p.sync_clock(now);assert(h.sends==sent+1);
  assert(h.last_command==0x2070 && !g.research());h.done(true,{});
  h.on_frame(message(0x70,{34,12,15,12,2,26}));assert(!g.pending());
  h.on_frame(message(0x70,{30,12,15,12,2,26}));p.sync_clock(now);assert(h.sends==sent+1); // backoff
  test_now+=300000;p.sync_clock(now);assert(h.sends==sent+1); // stale observation
}
