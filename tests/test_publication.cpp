#include "bridgenet.h"
#include "../components/bridgenet_aquanext/bridgenet_aquanext.h"
#include "esphome/core/hal.h"
#include <cassert>
#include <cstdlib>
using namespace esphome;
struct View : bridgenet::Research {
 bridgenet::AquanextProfile device;
 View(){device.set_core(this);}
 void set_temperature(unsigned i,sensor::Sensor *e){device.set_temperature(i,e);}
 void set_business_text(unsigned i,text_sensor::TextSensor *e){device.set_business_text(i,e);}
 void set_holidays(binary_sensor::BinarySensor *e){device.set_holidays(e);}
 bridgenet::Acquisition &engine(){return acquisition_;}
 void publish(){device.publish();publish_entities();}
};
ebus::EBUSDecodedFrame frame(uint8_t command,std::initializer_list<uint8_t> bytes) {
 ebus::EBUSDecodedFrame f;f.src=0x77;f.dst=0xfe;f.pb=0x20;f.sb=command;f.data_len=bytes.size();
 std::copy(bytes.begin(),bytes.end(),f.data);return f;
}
void weekly_schedule_publication() {
 test_now=100;ebus::EBUSHub hub;View view;view.set_hub(&hub);view.setup();
 text_sensor::TextSensor sensor;view.device.set_weekly_schedule(&sensor);
 auto block=[](unsigned day,unsigned half,uint64_t bits) {
   ebus::EBUSDecodedFrame f;f.src=0x77;f.dst=0xfe;f.pb=0x20;f.sb=0x51;f.data_len=14;
   f.data[0]=day|(half<<4);f.data[1]=7;
   for(unsigned i=0;i<24;i++)if(bits&(uint64_t(1)<<(half*24+i)))f.data[2+i/2]|=5<<(4*(i%2));
   return f;
 };
 auto range=[](unsigned first,unsigned end){return ((uint64_t(1)<<end)-1)^((uint64_t(1)<<first)-1);};
 const auto normal=range(22,40),late=range(23,40);
 auto bad=block(0,0,normal);bad.src=0x31;hub.on_frame(bad);
 bad=block(0,0,normal);bad.data[2]=1;hub.on_frame(bad);
 for(unsigned day=0;day<7;day++)for(unsigned half=0;half<2;half++) {
   if(day==0 && half==0)continue;
   hub.on_frame(block(day,half,normal));view.publish();assert(!sensor.has_state());
 }
 hub.on_frame(block(0,0,normal));assert(sensor.state=="All days: 11h-20h" && sensor.publishes==1);
 hub.on_frame(block(0,0,late));view.publish();assert(sensor.state=="All days: 11h-20h");
 for(unsigned day=0;day<7;day++)for(unsigned half=0;half<2;half++)hub.on_frame(block(day,half,late));
 assert(sensor.state=="All days: 11h30-20h");
 for(unsigned day=0;day<7;day++)for(unsigned half=0;half<2;half++)hub.on_frame(block(day,half,late));
 assert(sensor.publishes==2);
 for(unsigned day=0;day<7;day++)for(unsigned half=0;half<2;half++)hub.on_frame(block(day,half,day==0 || day==6?late:normal));
 assert(sensor.state=="Mon-Fri: 11h-20h; Sat-Sun: 11h30-20h");
 const auto multi=range(12,16)|normal;
 for(unsigned day=0;day<7;day++)for(unsigned half=0;half<2;half++)hub.on_frame(block(day,half,multi));
 assert(sensor.state=="All days: 6h-8h, 11h-20h");
 for(unsigned day=0;day<7;day++)for(unsigned half=0;half<2;half++)hub.on_frame(block(day,half,0));
 assert(sensor.state=="All days: None");
 for(unsigned day=0;day<7;day++)for(unsigned half=0;half<2;half++)hub.on_frame(block(day,half,range(0,48)));
 assert(sensor.state=="All days: 0h-24h");
 for(unsigned day=0;day<7;day++)for(unsigned half=0;half<2;half++)hub.on_frame(block(day,half,0x555555555555ULL^(uint64_t(1)<<(day*2))));
 assert(sensor.state.size()==255 && sensor.state.substr(252)=="...");
 assert(hub.sends==0);
}
void energy_publication() {
 test_now=100;ebus::EBUSHub hub;View view;view.set_hub(&hub);view.setup();
 sensor::Sensor total,one,two;view.device.set_energy(0,&total);view.device.set_energy(1,&one);view.device.set_energy(2,&two);
 view.publish();assert(!total.has_state());
 auto observe=[&](uint16_t low,uint16_t high,uint32_t raw,uint32_t observation,bool available=true) {
   uint8_t query[]={uint8_t(low>>8),uint8_t(low),uint8_t(high>>8),uint8_t(high)};
   uint8_t body[]={uint8_t(available?3:1),uint8_t(raw),uint8_t(raw>>8),uint8_t(raw>>16),uint8_t(raw>>24)};
   auto decoded=bridgenet::decode(0x2000,query,4,body,available?5:3,true);
   view.cache().observe(0x7c,0x7c,0x2000,decoded,body,test_now,observation);view.publish();
 };
 observe(0x40da,0x41da,1523826,1);observe(0x52da,0x53da,914166,2);observe(0x54da,0x55da,609660,3);
 assert(std::abs(total.state-4232.85f)<0.001f && std::abs(one.state-2539.35f)<0.001f && two.state==1693.5f);
 observe(0x40da,0x41da,1523826,4);assert(total.publishes==1);
 observe(0x40da,0x41da,0x18000,5);assert(total.publishes==2); // 8000 is not a signed sentinel.
 observe(0x40da,0x41da,0x28000,6,false);assert(total.publishes==2);
 auto *low=view.cache().get(0x7c,0x40da);low->observation=7;low->available=true;
 view.publish();assert(total.publishes==2); // Never combine distinct observations.
 observe(0x40da,0x41da,0x10000,8);assert(total.publishes==3);
 observe(0x40da,0x41da,0xffffffff,9);assert(total.publishes==4);
 test_now+=3600000;view.publish();assert(total.has_state() && total.publishes==4);
 assert(hub.sends==0);
}
void installer_p6_p12_publication() {
 test_now=100;ebus::EBUSHub hub;View view;view.set_hub(&hub);view.setup();
 sensor::Sensor p6,p12;view.device.set_installer(2,&p6);view.device.set_installer(3,&p12);
 view.publish();assert(!p6.has_state() && !p12.has_state());
 assert(bridgenet::allowed_read(0x7c,0x2000,0x738e) && bridgenet::allowed_read(0x7c,0x2000,0x6e8b));
 assert(!bridgenet::encode_setting(0x738e,500).valid && !bridgenet::encode_setting(0x6e8b,620).valid);
 auto observe=[&](uint16_t reg,uint16_t raw,bool available=true) {
   uint8_t query[]={uint8_t(reg>>8),uint8_t(reg)};
   uint8_t body[]={uint8_t(available),uint8_t(raw),uint8_t(raw>>8)};
   auto decoded=bridgenet::decode(0x2000,query,2,body,available?3:1,true);
   view.cache().observe(0x7c,0x7c,0x2000,decoded,body,test_now,1);view.publish();
 };
 observe(0x738e,500);observe(0x6e8b,620);
 assert(p6.state==50 && p12.state==62 && p6.publishes==1 && p12.publishes==1);
 observe(0x738e,500);observe(0x6e8b,620);assert(p6.publishes==1 && p12.publishes==1);
 observe(0x738e,505);assert(p6.state==50.5f && p6.publishes==2);
 observe(0x738e,0x8000);observe(0x6e8b,0,false);
 test_now+=7200000;view.publish();assert(p6.state==50.5f && p12.state==62);
 assert(p6.publishes==2 && p12.publishes==1 && hub.sends==0);
}
void antibacterial_interval_publication() {
 test_now=100;ebus::EBUSHub hub;View view;view.set_hub(&hub);view.setup();
 sensor::Sensor interval;view.device.set_installer(4,&interval);
 view.publish();assert(!interval.has_state());
 assert(bridgenet::allowed_read(0xfe,0x2001,0x712b));
 assert(!bridgenet::encode_setting(0x712b,1440).valid);
 auto observe=[&](uint16_t raw) {
   hub.on_frame(frame(0x0e,{0x71,0x2b,uint8_t(raw),uint8_t(raw>>8),0xa0,0x05,0xbc,0x70}));view.publish();
 };
 for(unsigned days : {1,2,5,10,15,20}) {
   observe(days*1440);assert(interval.has_state() && interval.state==days);
 }
 observe(28860);assert(interval.state==30);
 auto count=interval.publishes;observe(28860);assert(interval.publishes==count);
 observe(30000);assert(!interval.has_state()); // Never guess an unqualified code.
 observe(28860);assert(interval.has_state() && interval.state==30);
 assert(hub.sends==0);
}
void main_board_version_startup() {
 test_now=100;ebus::EBUSHub hub;View view;view.set_hub(&hub);
 text_sensor::TextSensor version;view.device.set_main_board_version(&version);
 view.set_allow_active_reads(true);view.set_continuous_acquisition(true);
 view.add_startup_read(0x7c,0x2002,"000000");view.setup();view.session(0);view.loop();
 assert(hub.sends==0 && !version.has_state());
 view.resume_acquisition();view.loop();
 assert(hub.sends==1 && hub.last_command==0x2002 && hub.last_data==std::vector<uint8_t>({0,0,0}));
 ebus::EBUSResponse response;response.src=0x7c;response.dst=0x31;
 response.data={0,0x22,0,3,1,2,7,0,1,0,0,0x20,0x20,0,8,0};hub.done(true,response);
 assert(version.state=="03.01.02" && version.publishes==1);
 for(int n=0;n<10;n++){test_now+=3600000;view.loop();view.publish();}
 view.session(0);view.resume_acquisition();view.loop();
 assert(version.state=="03.01.02" && version.publishes==1 && hub.sends==1);
 const uint8_t query[]={0,0,0};
 assert(!view.device.startup_response(0x7c,0x2002,query,3,response.data.data(),5));
 response.data[0]=1;
 assert(!view.device.startup_response(0x7c,0x2002,query,3,response.data.data(),16));
 assert(version.state=="03.01.02" && version.publishes==1);
 // No sensor state or repeat is synthesized after a malformed/failed startup reply.
 for(int failure:{0,1,2}) {
  ebus::EBUSHub h;View v;v.set_hub(&h);text_sensor::TextSensor unknown;v.device.set_main_board_version(&unknown);
  v.set_allow_active_reads(true);v.set_continuous_acquisition(true);v.add_startup_read(0x7c,0x2002,"000000");v.setup();v.loop();
  auto bad_response=response;
  if(failure==2){bad_response.src=0x70;bad_response.data[0]=0;}
  h.done(failure!=1,bad_response);test_now+=3600000;v.loop();
  assert(!unknown.has_state() && h.sends==1);
 }
 // A different source and an unapproved payload cannot publish or broaden 2002 access.
 ebus::EBUSHub bad;View rejected;rejected.set_hub(&bad);rejected.set_allow_active_reads(true);
 rejected.set_continuous_acquisition(true);rejected.add_startup_read(0x7c,0x2002,"000001");rejected.setup();rejected.loop();
 assert(bad.sends==0);
 view.session(60);view.transaction(5,0x7c,0x2002,"000000",-1,-1,"",0);assert(hub.sends==1);
}
void error_history_startup() {
 test_now=100;ebus::EBUSHub hub;View view;view.set_hub(&hub);
 text_sensor::TextSensor history;view.device.set_error_history(&history);
 view.set_queue_timeout(180000); // Match the shared gateway package.
 view.set_allow_active_reads(true);view.set_continuous_acquisition(true);
 for(unsigned i=0;i<10;i++) {
   char payload[5];std::snprintf(payload,sizeof(payload),"04%02x",i);
   view.add_startup_read(0x7c,0x2002,payload);
 }
 const auto revision=view.cache().revision;
 view.setup();view.session(0);view.loop();assert(hub.sends==0 && !history.has_state());
 view.resume_acquisition();view.loop();
 unsigned seen=0;
 for(unsigned n=0;n<10;n++) {
   assert(hub.sends==n+1 && hub.last_dst==0x7c && hub.last_command==0x2002);
   assert(hub.last_data.size()==2 && hub.last_data[0]==4);
   const unsigned slot=hub.last_data[1];assert(slot<10 && !(seen&(1u<<slot)));seen|=1u<<slot;
   ebus::EBUSResponse response;response.src=0x7c;response.dst=0x31;
   const uint8_t code=slot==0 || slot==9?0xa1:slot==1?0xb2:0xaf;
   response.data={0xff,0,code,1,0xff,0xff,0xff,0xff,0xff,0,0x1a};
   if(slot==0){response.data[4]=26;response.data[5]=12;response.data[6]=8;}
   if(slot==4)response.data.pop_back(); // Reject truncated layouts.
   if(slot==5)response.src=0x70; // Reject replies from another device.
   hub.done(slot!=3,response);
   // Even other profile publications must not leak the in-progress aggregate.
   view.publish();
   if(n<9)assert(!history.has_state() && history.publishes==0);
   if(n==3) {
     view.session(0);view.loop();view.publish();assert(!history.has_state());
     view.resume_acquisition();
   }
   test_now+=5000;view.loop();
   if(n<9)assert(!history.has_state() && history.publishes==0);
 }
 assert(seen==1023 && view.cache().revision==revision);
 const std::string expected="0:046 (2026-12-08) | 1:053 | 2:334 | 3:? | 4:? | 5:? | 6:334 | 7:334 | 8:334 | 9:046";
 assert(history.state==expected && hub.sends==10 && history.publishes==1);
 const auto publishes=history.publishes;
 for(int n=0;n<3;n++){test_now+=3600000;view.loop();view.publish();}
 view.session(0);view.resume_acquisition();view.loop();
 assert(history.state==expected && history.publishes==publishes && hub.sends==10);
 history.set_has_state(false);view.publish();assert(history.state==expected && history.has_state() && hub.sends==10);
 const uint8_t query[]={4,0};
 uint8_t data[]={0xff,0,0xff,0xff,99,12,31,0,0,0,0};
 // The longest raw/date rendering fits HA's state limit without truncation.
 for(uint8_t i=0;i<10;i++) {
   const uint8_t request[]={4,i};
   assert(view.device.startup_response(0x7c,0x2002,request,2,data,sizeof(data)));
 }
 assert(history.state.size()<=255 && history.state.find("9:0xffff (2099-12-31)")!=std::string::npos);
 assert(history.state.find("0:0xffff (2099-12-31)")==0);
 data[4]=26;data[5]=2;data[6]=30;
 assert(view.device.startup_response(0x7c,0x2002,query,2,data,sizeof(data)));
 assert(history.state.find("0:0xffff | ")==0); // Invalid date omitted, raw ID retained.
 const auto valid=history.state;
 data[0]=0;
 assert(!view.device.startup_response(0x7c,0x2002,query,2,data,sizeof(data)));
 assert(!view.device.startup_response(0x7c,0x2002,query,2,data,10));
 assert(!view.device.startup_response(0x70,0x2002,query,2,data,sizeof(data)));
 assert(!view.device.startup_response(0x7c,0x2000,query,2,data,sizeof(data)));
 assert(history.state==valid && view.cache().revision==revision);
 const uint8_t extra[]={4,10},other[]={5,0};
 assert(!view.device.allowed_startup_read(0x7c,0x2002,extra,2));
 assert(!view.device.allowed_startup_read(0x7c,0x2002,other,2));
 assert(!view.device.allowed_read(0x7c,0x2002,0));
 // With no usable replies the sensor remains unknown; failure is not empty history.
 test_now=100;ebus::EBUSHub h;View v;v.set_hub(&h);text_sensor::TextSensor unknown;
 v.device.set_error_history(&unknown);v.set_allow_active_reads(true);v.set_continuous_acquisition(true);
 v.add_startup_read(0x7c,0x2002,"0400");v.setup();v.loop();h.done(false,{});
 test_now+=3600000;v.loop();assert(!unknown.has_state() && h.sends==1);
}
void developer_read_extension() {
 test_now=100;ebus::EBUSHub hub;View view;view.set_hub(&hub);
 bridgenet::AquanextProfile standard;
 view.device.add_read_register(0x63a0);
 view.device.add_read_register(0x44d8);view.device.add_read_register(0x45d8);
 for(int reg=0;reg<=65535;reg++) {
   const bool extra=reg==0x63a0 || reg==0x44d8 || reg==0x45d8;
   assert(view.device.allowed_read(0x7c,0x2000,reg)==(standard.allowed_read(0x7c,0x2000,reg)||extra));
   assert(view.device.allowed_read(0xfe,0x2001,reg)==standard.allowed_read(0xfe,0x2001,reg));
   assert(!view.device.allowed_read(0x77,0x2000,reg));
   assert(!view.device.allowed_read(0x7c,0x200e,reg));
 }
 const uint8_t invalid[]={0,0x80};
 assert(!view.device.valid_value(0x7c,0x6713,invalid,2));
 assert(!view.device.accepts(0x7c,0x01,0x2000,0x6713));
 assert(view.device.accepts(0x7c,0x7c,0x2000,0x6713));
 view.add_pair_poll(0x7c,0x2000,0x44d8,0x45d8,900000,900000,10000,0,true);
 view.set_allow_active_reads(true);view.set_continuous_acquisition(true);view.setup();
 view.loop();assert(hub.sends==1);
 ebus::EBUSResponse response;response.src=0x7c;response.dst=0x31;response.data={3,0xff,0xff,1,0};
 hub.done(true,response);
 auto *low=view.cache().get(0x7c,0x44d8), *high=view.cache().get(0x7c,0x45d8);
 assert(low && high && low->available && high->available);
 assert(low->observation && low->observation==high->observation);
 assert(low->raw[0]==0xff && high->raw[0]==1);
 assert(!view.device.control_setting(0x63a0,500));
 assert(hub.sends==1); // The read extension authorizes no write.
 view.session(0);test_now+=900000;view.loop();assert(hub.sends==1);
 view.resume_acquisition();view.loop();assert(hub.sends==2);
}
void retained_dome_temperature() {
 for(uint32_t start:{100u,0xffff0000u}) {
  test_now=start;ebus::EBUSHub hub;View view;view.set_hub(&hub);view.setup();
  sensor::Sensor dome;view.set_temperature(0,&dome);
  auto observe=[&](uint16_t raw,bool available=true) {
    uint8_t query[]={0x67,0x13},body[]={uint8_t(available?1:0),uint8_t(raw),uint8_t(raw>>8)};
    const auto decoded=bridgenet::decode(0x2000,query,2,body,available?3:1,true);
    view.cache().observe(0x7c,0x7c,0x2000,decoded,body,test_now,1);view.publish();
  };
  observe(350);assert(dome.has_state() && dome.state==35 && dome.publishes==1);
  const auto received=view.cache().get(0x7c,0x6713)->received;
  for(unsigned minute=0;minute<300;minute++) {
    test_now+=59999;view.publish();assert(dome.publishes==minute+1);
    test_now++;view.publish();assert(dome.has_state() && dome.state==35 && dome.publishes==minute+2);
  }
  assert(view.cache().get(0x7c,0x6713)->received==received);
  observe(0,false);assert(dome.has_state() && dome.state==35);
  observe(400);assert(dome.state==35); // Preserve the publication interval on recovery.
  test_now+=60000;view.publish();assert(dome.has_state() && dome.state==40);
  assert(hub.sends==0);
 }
}
int main() {
 retained_dome_temperature();
 weekly_schedule_publication();
 error_history_startup();
 developer_read_extension();
 main_board_version_startup();
 installer_p6_p12_publication();
 antibacterial_interval_publication();
 energy_publication();
#ifdef BRIDGENET_REAL_TIMEZONE
 // Match embedded setup: libc stays in UTC, ESPHome owns the Paris timezone.
 setenv("TZ","UTC0",1);tzset();
 time::ParsedTimezone tz{};tz.std_offset_seconds=-3600;tz.dst_offset_seconds=-7200;
 tz.dst_start.time_seconds=7200;tz.dst_start.type=time::DSTRuleType::MONTH_WEEK_DAY;
 tz.dst_start.month=3;tz.dst_start.week=5;
 tz.dst_end.time_seconds=10800;tz.dst_end.type=time::DSTRuleType::MONTH_WEEK_DAY;
 tz.dst_end.month=10;tz.dst_end.week=5;
 time::set_global_tz(tz);
#else
 setenv("TZ","CET-1CEST,M3.5.0,M10.5.0/3",1);tzset();
#endif
 assert(bridgenet::local_timestamp(2026,12,15,12,34)=="2026-12-15T11:34:00Z");
 assert(bridgenet::local_timestamp(2026,7,15,12,34)=="2026-07-15T10:34:00Z");
 assert(bridgenet::local_timestamp(2026,10,25,2,30).empty()); // ambiguous autumn hour
 assert(bridgenet::local_timestamp(2026,3,29,2,30).empty()); // nonexistent spring hour
 assert(bridgenet::local_timestamp(2026,3,29,1,30)=="2026-03-29T00:30:00Z");
 assert(bridgenet::local_timestamp(2026,3,29,3,30)=="2026-03-29T01:30:00Z");
 assert(bridgenet::local_timestamp(2026,10,25,1,30)=="2026-10-24T23:30:00Z");
 assert(bridgenet::local_timestamp(2026,10,25,3,30)=="2026-10-25T02:30:00Z");
 assert(bridgenet::local_timestamp(2028,2,29,12,0)=="2028-02-29T11:00:00Z");
 assert(bridgenet::local_timestamp(2026,2,30,12,0).empty());
#ifdef BRIDGENET_REAL_TIMEZONE
 time::set_global_tz(time::ParsedTimezone{});
 assert(bridgenet::local_timestamp(2026,12,15,11,33)=="2026-12-15T11:33:00Z");
 time::set_global_tz(tz);
#endif
 test_now=100;ebus::EBUSHub h;View r;r.set_hub(&h);r.setup();
 sensor::Sensor target; text_sensor::TextSensor mode,error,clock,end;binary_sensor::BinarySensor holiday;
 r.set_temperature(3,&target);r.set_business_text(0,&mode);
 r.set_business_text(1,&error);r.set_business_text(2,&clock);
 r.set_business_text(3,&end);r.set_holidays(&holiday);
 r.publish();assert(!target.has_state() && !holiday.has_state() && !clock.has_state());assert(h.sends==0);
 h.on_frame(frame(0x10,{0x61,0x47,0x26,2,0}));r.publish();assert(target.state==55 && target.publishes==1);
 test_now=101;h.on_frame(frame(0x10,{0x61,0x47,0x30,2,0}));r.publish();
 assert(target.state==55 && target.publishes==1); // cache updates retain full resolution
 assert(r.engine().cache.get(0x77,0x6147)->raw[0]==0x30);
 test_now=60100;r.publish();assert(target.state==56 && target.publishes==2);
 h.on_frame(frame(0x10,{0xd6,0x9a,1,0,0xc2,0x9a,2,0}));r.publish();
 assert(mode.state=="Heat pump + element 1");auto count=mode.publishes;
 r.publish();assert(mode.publishes==count);
 const char *labels[]={"Off","Heat pump","Heat pump + element 1","Heat pump + elements 1 & 2"};
 const char *keys[]={"off","heat_pump","heat_pump_and_element_1","heat_pump_and_elements_1_2"};
 for(uint8_t value=0;value<4;value++) {
  h.on_frame(frame(0x10,{0xd6,0x9a,1,0,0xc2,0x9a,value,0}));r.publish();
  assert(mode.state==labels[value]);
  assert(std::string(bridgenet::CURRENT_HEATING_MODES[value].key)==keys[value]);
  assert(r.engine().cache.get(0x77,0xc29a)->raw[0]==value);
 }
 h.on_frame(frame(0x10,{0xd6,0x9a,1,0,0xc2,0x9a,4,0}));r.publish();assert(mode.state==labels[3]);
 // Different frames can have the same software millisecond: never combine them.
 h.on_frame(frame(0x10,{0xd6,0x9a,1,0}));r.publish();assert(mode.state==labels[3]);
 h.on_frame(frame(0x10,{0xc2,0x9a,2,0}));r.publish();assert(mode.state==labels[3]);
 h.on_frame(frame(0x10,{0xd6,0x9a,1,0,0xc2,0x9a,2,0}));r.publish();assert(mode.has_state());
 h.on_frame(frame(0x04,{121,1,0}));r.publish();assert(error.state=="121");
 const auto last_error=error.state;
 h.on_frame(frame(0x04,{255,1,0}));r.publish();assert(error.state==last_error); // UCH replacement retains last valid state
 h.on_frame(frame(0x04,{254,1,0}));r.publish();assert(error.state=="254");
 h.on_frame(frame(0x70,{34,12,15,12,2,26,0x11}));r.publish();assert(clock.state=="2026-12-15T11:34:00Z");
 for(uint8_t extra : {0x0c,0x00}) {
  const auto published=clock.publishes;
  h.on_frame(frame(0x70,{0x21,0x0b,0x0f,0x0c,0x02,0x1a,extra}));
  assert(clock.state=="2026-12-15T10:33:00Z" && clock.publishes==published+1);
  r.publish();assert(clock.publishes==published+1);
 }
 h.on_frame(frame(0x71,{3,0,12,20,12,26,1}));r.publish();
 assert(holiday.state && end.state=="2026-12-20T11:00:00Z");
 h.on_frame(frame(0x71,{0,255,255,255,255,255,255}));r.publish();assert(!holiday.state && !end.has_state());
 // Neither age nor failed/invalid observations erase the last valid publication.
 test_now+=180001;r.publish();assert(target.has_state() && mode.has_state() && clock.has_state());
 assert(!r.engine().cache.get(0x77,0x6147)->fresh(test_now,180000));
 assert(clock.state=="2026-12-15T10:33:00Z");
 h.on_frame(frame(0x70,{0,12,30,2,1,26}));r.publish();assert(clock.state=="2026-12-15T10:33:00Z");
 h.on_frame(frame(0x10,{0x61,0x47,0,0x80,0}));r.publish();assert(target.state==56);
 assert(!r.engine().cache.get(0x77,0x6147)->available);
 assert(r.engine().cache.get(0x77,0x6147)->raw[0]==0x30);
 h.on_frame(frame(0x71,{3,0,12,20,12,26,1}));r.publish();
 h.on_frame(frame(0x71,{255,255,255,255,255,255,255}));r.publish();
 test_now+=86400001;r.publish();
 assert(holiday.has_state() && holiday.state && end.state=="2026-12-20T11:00:00Z");
 assert(target.has_state() && mode.has_state() && error.has_state() && clock.has_state());
 assert(h.sends==0 && h.passive);
}
