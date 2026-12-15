#include "bridgenet.h"
#include "esphome/core/hal.h"
#include <cassert>
#include <cstdlib>
using namespace esphome;
struct View : bridgenet::Research {
 bridgenet::Acquisition &engine(){return acquisition_;}
 void publish(){publish_entities();}
};
ebus::EBUSDecodedFrame frame(uint8_t command,std::initializer_list<uint8_t> bytes) {
 ebus::EBUSDecodedFrame f;f.src=0x77;f.dst=0xfe;f.pb=0x20;f.sb=command;f.data_len=bytes.size();
 std::copy(bytes.begin(),bytes.end(),f.data);return f;
}
int main() {
 setenv("TZ","CET-1CEST,M3.5.0,M10.5.0/3",1);tzset();
 assert(bridgenet::local_timestamp(2026,12,15,12,34)=="2026-12-15T11:34:00Z");
 assert(bridgenet::local_timestamp(2026,7,15,12,34)=="2026-07-15T10:34:00Z");
 assert(bridgenet::local_timestamp(2026,10,25,2,30).empty()); // ambiguous autumn hour
 assert(bridgenet::local_timestamp(2026,3,29,2,30).empty()); // nonexistent spring hour
 assert(bridgenet::local_timestamp(2026,2,30,12,0).empty());
 test_now=100;ebus::EBUSHub h;View r;r.set_hub(&h);r.setup();
 sensor::Sensor target; text_sensor::TextSensor mode,error,clock,end;binary_sensor::BinarySensor holiday;
 r.set_temperature(3,&target,180000);r.set_business_text(0,&mode,120000);
 r.set_business_text(1,&error,7200000);r.set_business_text(2,&clock,120000);
 r.set_business_text(3,&end,600000);r.set_holidays(&holiday,600000);
 r.publish();assert(!target.has_state() && !holiday.has_state() && !clock.has_state());assert(h.sends==0);
 h.on_frame(frame(0x10,{0x61,0x47,0x26,2,0}));r.publish();assert(target.state==55 && target.publishes==1);
 test_now=101;h.on_frame(frame(0x10,{0x61,0x47,0x30,2,0}));r.publish();
 assert(target.state==55 && target.publishes==1); // cache updates retain full resolution
 assert(r.engine().cache.get(0x77,0x6147)->raw[0]==0x30);
 test_now=60100;r.publish();assert(target.state==56 && target.publishes==2);
 h.on_frame(frame(0x10,{0xd6,0x9a,1,0,0xc2,0x9a,2,0}));r.publish();
 assert(mode.state=="heat_pump_and_element_1");auto count=mode.publishes;
 r.publish();assert(mode.publishes==count);
 // Different frames can have the same software millisecond: never combine them.
 h.on_frame(frame(0x10,{0xd6,0x9a,1,0}));r.publish();assert(!mode.has_state());
 h.on_frame(frame(0x10,{0xc2,0x9a,2,0}));r.publish();assert(!mode.has_state());
 h.on_frame(frame(0x10,{0xd6,0x9a,1,0,0xc2,0x9a,2,0}));r.publish();assert(mode.has_state());
 h.on_frame(frame(0x04,{121,1,0}));r.publish();assert(error.state.find("121:")==0);
 h.on_frame(frame(0x04,{255,1,0}));r.publish();assert(!error.has_state()); // UCH replacement
 h.on_frame(frame(0x04,{254,1,0}));r.publish();assert(error.state=="254");
 h.on_frame(frame(0x70,{34,12,15,12,2,26,0x11}));r.publish();assert(clock.state=="2026-12-15T11:34:00Z");
 h.on_frame(frame(0x71,{3,0,12,20,12,26,1}));r.publish();assert(holiday.state && end.has_state());
 h.on_frame(frame(0x71,{0,255,255,255,255,255,255}));r.publish();assert(!holiday.state && !end.has_state());
 test_now+=180001;r.publish();assert(!target.has_state() && !mode.has_state() && !clock.has_state());
 // The cache keeps the last raw value; stale data cannot become fresh by publication.
 assert(r.engine().cache.get(0x77,0x6147)->raw[0]==0x30);
 test_now+=600001;r.publish();assert(!holiday.has_state());assert(h.sends==0 && h.passive);
}
