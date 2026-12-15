#include "bridgenet.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#include <cassert>
using namespace esphome;
struct Probe : bridgenet::Research {
 Probe(){set_allow_active_reads(true);}
 bool busy(){return busy_;} bool wedged(){return wedged_;}
 unsigned dropped(){return events_.dropped();}
};
void flush(Probe &r){for(int i=0;i<80;i++) r.loop();}
bool logged(const char *text){for(const auto &s:test_logs)if(s.find(text)!=std::string::npos)return true;return false;}
int main(){
 // Default lock rejects even the two otherwise allowed real-device reads.
 { test_now=6000;ebus::EBUSHub h;bridgenet::Research passive;
   passive.set_hub(&h);passive.setup();passive.session(60);assert(h.passive);
   passive.read_register(1,0x7c,0x2000,0x6313);
   passive.read_register(2,0xfe,0x2001,0x6126);
   assert(h.passive && h.sends==0); }
 test_now=6000; ebus::EBUSHub h; Probe r;r.set_hub(&h);r.setup();
 r.read_register(1,0x7c,0x2000,0x6313);assert(!h.sends); // boot passive
 r.session(301);assert(h.passive);r.session(60);assert(!h.passive);
 r.read_register(2,0xfe,0x2020,0x6126);assert(!h.sends); // write rejected on firmware
 r.read_register(3,0x7c,0x2000,0x6313);assert(h.sends==1&&r.busy());
 r.read_register(4,0x7c,0x2000,0x6413);assert(h.sends==1); // only one in flight
 h.done(true,{});assert(!r.busy());
 r.read_register(5,0x7c,0x2000,0x6413);assert(h.sends==1); // rate limit
 test_now+=5000;r.read_register(6,0xfe,0x2001,0x6126);assert(h.sends==2);
 h.done(true,{});assert(r.busy());
 ebus::EBUSDecodedFrame f;f.src=0x77;f.dst=0xfe;f.pb=0x20;f.sb=0x0e;f.data_len=2;f.data[0]=0x61;f.data[1]=0x26;
 h.on_frame(f);h.on_frame(f);flush(r);assert(logged("broadcast_candidate"));assert(r.busy());
 test_now+=10001;r.loop();assert(!r.busy()&&!r.wedged());
 r.read_register(7,0x7c,0x2000,0x6313);assert(h.sends==3);
 test_now+=10001;r.loop();assert(h.passive&&r.wedged());
 r.session(60);assert(h.passive);flush(r);assert(logged("transport_deadline_reboot_required"));
 // Saturation is bounded and counted, never allocates an unbounded UART backlog.
 std::vector<uint8_t> bytes(32,0xaa);for(int i=0;i<70;i++)r.capture(false,bytes);
 assert(r.dropped()>0);flush(r);
 // Stop while pending locks rearming, even if a callback later arrives.
 ebus::EBUSHub h2;Probe r2;r2.set_hub(&h2);r2.setup();r2.session(60);
 r2.read_register(8,0x7c,0x2000,0x6313);r2.session(0);assert(r2.wedged()&&h2.passive);
 h2.done(true,{});r2.session(60);assert(h2.passive);
 // A real foreign source using our initiator address is an activation veto.
 ebus::EBUSHub h3;Probe r3;r3.set_hub(&h3);r3.setup();f.src=0x31;h3.on_frame(f);
 r3.session(60);assert(h3.passive);
 // Session expiry remains correct across millis wrap.
 test_now=0xfffffff0;ebus::EBUSHub h4;Probe r4;r4.set_hub(&h4);r4.setup();r4.session(1);
 test_now=1000;r4.loop();assert(h4.passive);
}
