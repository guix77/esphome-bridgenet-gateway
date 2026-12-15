#include "research_core.h"
#include "../components/bridgenet_aquanext/aquanext.h"
#include <cassert>
using namespace esphome::bridgenet;
int main() {
  assert(allowed_read(0x7c,0x2000,0x6313));
  assert(allowed_read(0xfe,0x2001,0x6126));
  for(int cmd=0;cmd<65536;cmd++) {
    if(cmd!=0x2000) assert(!allowed_read(0x7c,cmd,0x6313));
    if(cmd!=0x2001) assert(!allowed_read(0xfe,cmd,0x6126));
  }
  assert(!allowed_read(0x7c,0x2000,0x203b));
  assert(!allowed_read(0x31,0x2000,0x6313));
  assert(!allowed_read(0x7c,0x2000,0x16313));
  assert(!allowed_read(-1,0x2000,0x6313));
  assert(elapsed(4,0xfffffffe,6)); assert(!elapsed(4,0xfffffffe,7));
  uint8_t good[]={0x61,0x26,0x58,0x02};
  assert(broadcast_candidate(0x2001,0x6126,0x20,0x0e,good,4));
  assert(!broadcast_candidate(0x2001,0x6226,0x20,0x0e,good,4));
  assert(!broadcast_candidate(0x2001,0x6126,0x20,0x0f,good,4));
  assert(!broadcast_candidate(0x2001,0x6126,0x20,0x0e,good,1));
  BoundedQueue<int,2> q; int v;
  assert(!q.pop(v)); assert(q.push(10));assert(q.push(20));assert(!q.push(30));
  assert(q.dropped()==1);assert(q.pop(v)&&v==10);assert(q.push(40));
  assert(q.pop(v)&&v==20);assert(q.pop(v)&&v==40);assert(!q.pop(v));
}
