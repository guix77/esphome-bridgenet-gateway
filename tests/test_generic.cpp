// No Aquanext include or object file: the permanent research core works alone.
#include "bridgenet.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#include <cassert>
using namespace esphome;
using namespace esphome::bridgenet;
struct Probe : Research {
  bool pending(){return write_.used;}
  bool open(){return armed();}
};
void flush(Research &r){for(int i=0;i<100;i++)r.loop();}
bool logged(const char *text){for(const auto &s:test_logs)if(s.find(text)!=std::string::npos)return true;return false;}
ebus::EBUSResponse reply(std::initializer_list<uint8_t> data) {ebus::EBUSResponse r;r.src=0x52;r.dst=0x31;r.data=data;return r;}
int main() {
  test_now=100;ebus::EBUSHub h;Probe r;r.set_hub(&h);r.set_allow_active_reads(true);r.setup();
  r.read_register(1,0x52,0x2000,0x0b21);assert(h.sends==0 && !r.open());
  r.session(60);r.read_register(2,0x52,0x2000,0x0b21);assert(h.sends==1);
  h.done(true,reply({1,1}));assert(r.cache().get(0x52,0x0b21)->raw[0]==1);
  test_now+=5000;r.read_register(3,0x52,0x2000,0x9021);h.done(true,reply({1,0x12,0x34,0x56}));
  flush(r);assert(logged("unknown_width") && logged("01123456"));
  r.transaction(4,0x52,0x2345,"010203",-1,-1,"",0);assert(h.sends==2 && !r.pending());
  // Established read syntax needs no write capability, regardless of profile.
  test_now+=5000;r.transaction(5,0x52,0x2000,"9021",-1,-1,"",0);assert(h.sends==3);
  r.write_session(0);assert(r.pending()); // closing writes must not cancel a non-modifying read
  h.done(true,reply({0xa9,0xaa,0x12}));flush(r);assert(logged("a9aa12") && !r.pending());
  r.set_allow_writes(true);r.transaction(6,0x52,0x2345,"010203",-1,-1,"",0);assert(h.sends==3);
  r.transaction(61,0x52,0x2000,"0b",-1,-1,"",0);assert(h.sends==3);
  r.write_session(30);test_now+=5000;
  r.transaction(7,0x52,0x2345,"010203a9aa",0x52,0x3456,"cafe",1000);
  assert(h.sends==4 && h.last_command==0x2345 && h.last_data==std::vector<uint8_t>({1,2,3,0xa9,0xaa}));
  h.done(true,reply({}));
  ebus::EBUSDecodedFrame f;f.src=0x51;f.dst=0xfe;f.pb=0x34;f.sb=0x56;f.data_len=3;f.data[0]=0xca;f.data[1]=0xfe;f.data[2]=1;
  h.on_frame(f);test_now+=100;r.loop();assert(r.pending());f.src=0x52;h.on_frame(f);
  test_now+=901;r.loop();flush(r);assert(!r.pending() && logged("observed"));
  // An unknown command with an empty payload is still potentially modifying.
  r.write_session(0);r.transaction(8,0x52,0x4567,"",-1,-1,"",0);assert(h.sends==4);
  r.write_session(30);r.transaction(9,0x52,0x2345,"zz",-1,-1,"",0);assert(h.sends==4);
  r.transaction(10,0x52,0x2345,std::string(66,'0'),-1,-1,"",0);assert(h.sends==4);
  r.transaction(11,0x31,0x2345,"01",-1,-1,"",0);assert(h.sends==4);
  // Queued commands lose authorization instead of being sent or rearmed later.
  r.set_min_request_interval(60000);r.transaction(12,0x52,0x2345,"01",-1,-1,"",0);assert(r.pending());
  test_now+=30001;r.loop();assert(!r.pending() && h.sends==4);
  r.session(0);r.transaction(13,0x52,0x2000,"0b21",-1,-1,"",0);assert(h.sends==4);
  // Passive capture and unsupported frame logging do not need a profile or session.
  f.pb=0x45;f.sb=0x67;h.on_frame(f);r.capture(false,{0xaa,0x0b,0x21});flush(r);
  assert(logged("0b21") && logged("unsupported_command") && !r.open());
  // Master/master ACKs carry no synchronous response object; they still complete.
  ebus::EBUSHub master;Probe m;m.set_hub(&master);m.set_allow_active_reads(true);m.set_allow_writes(true);m.setup();
  m.session(60);m.write_session(60);m.transaction(1,0x77,0x2345,"01",-1,-1,"",0);
  assert(master.sends==1);master.done(true,{});assert(!m.pending());
}
