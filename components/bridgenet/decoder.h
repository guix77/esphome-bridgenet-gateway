// SPDX-License-Identifier: GPL-3.0-only
// Layouts adapted from koszoaron/ebusd-ariston-nimbus payload.py,
// commit 52e54c7a52411048d5a8c6ab6e3935a4fa179159. No device semantics.
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace esphome::bridgenet {
inline unsigned register_width(uint16_t id) {
  const unsigned b=id>>8;
  if(b<=0x1f || (b>=0xc0 && b<=0xdf)) return 1;
  if(b>=0x40 && b<=0x7f) return 2;
  return 0;
}
struct Register {
  uint16_t id{};
  uint8_t offset{}, width{}, flag{};
  bool has_flag{}, limits{}, available{true}, request{};
};
struct Decoded {
  std::array<Register,16> registers{};
  unsigned count{}, consumed{};
  const char *status{"ok"};
};
// Offsets refer to response for synchronous reads, otherwise payload.
// A valid prefix remains inspectable on failure; callers must retain status/raw.
inline Decoded decode(uint16_t cmd, const uint8_t *data, size_t n,
                      const uint8_t *reply=nullptr, size_t rn=0, bool has_reply=false) {
  Decoded out;
  auto fail=[&](const char *why) { out.status=why; return out; };
  if(n>32 || rn>32) return fail("oversize");
  if(cmd==0x2000 || cmd==0x2001) {
    if(!n || n%2 || (cmd==0x2001 && n!=2)) return fail("invalid_request");
    const size_t ids=n/2;
    if(!has_reply) {
      for(size_t i=0;i<ids;i++) {
        Register r; r.id=(data[2*i]<<8)|data[2*i+1];r.request=true;
        out.registers[out.count++]=r;
      }
      out.consumed=n; return out;
    }
    size_t pos=0;
    if(cmd==0x2000) {
      if(!rn) return fail("missing_mask");
      if(ids>8) return fail("unsupported_mask_size");
      const unsigned full=(1u<<ids)-1;
      if(reply[0]!=0 && reply[0]!=full) return fail("unsupported_mask");
      pos=1;
      if(reply[0]==0 && rn!=1) return fail("trailing_bytes");
    }
    for(size_t i=0;i<ids;i++) {
      Register r; r.id=(data[2*i]<<8)|data[2*i+1];r.offset=pos;
      r.available=cmd!=0x2000 || reply[0]!=0;
      r.width=register_width(r.id);r.limits=cmd==0x2001;
      if(r.available) {
        if(!r.width) {out.consumed=pos;return fail("unknown_width");}
        const size_t bytes=r.width*(r.limits?3:1);
        if(pos+bytes>rn) {out.consumed=pos;return fail("truncated_value");}
        pos+=bytes;
      }
      out.registers[out.count++]=r;
    }
    out.consumed=pos;
    if(pos!=rn) return fail("trailing_bytes");
    return out;
  }
  if(cmd!=0x2010 && cmd!=0x200f && cmd!=0x2020 && cmd!=0x200e)
    return fail("unsupported_command");
  size_t pos=0;
  while(pos<n) {
    const size_t start=pos;out.consumed=start;
    if(pos+2>n) return fail("truncated_id");
    Register r;r.id=(data[pos]<<8)|data[pos+1];pos+=2;
    r.width=register_width(r.id);r.offset=pos;
    if(!r.width) return fail("unknown_width");
    r.has_flag=cmd==0x2010 || cmd==0x200f;r.limits=cmd==0x200e;
    const size_t bytes=r.width*(r.limits?3:1);
    if(pos+bytes>n) return fail("truncated_value");
    pos+=bytes;
    if(r.has_flag) {
      if(pos==n) return fail("missing_flag");
      r.flag=data[pos++];
    }
    out.registers[out.count++]=r;out.consumed=pos;
    if(cmd==0x200e && pos!=n) return fail("trailing_bytes");
  }
  if(!out.count) return fail("empty_payload");
  return out;
}
}
