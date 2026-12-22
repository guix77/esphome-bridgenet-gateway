// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
namespace esphome::ebus {struct EBUSDecodedFrame;}
namespace esphome::bridgenet {
struct WriteCommand;
// Optional device policy. Raw research never needs a device profile.
struct DeviceProfile {
  virtual ~DeviceProfile() = default;
  virtual bool allowed_read(int,int,int) const = 0;
  virtual uint8_t owner_for(uint8_t dst,uint16_t) const {return dst;}
  virtual uint8_t observation_owner(uint8_t src,uint16_t,uint16_t) const {return src;}
  virtual bool accepts(uint8_t,uint8_t,uint16_t,uint16_t) const {return true;}
  virtual bool valid_value(uint8_t,uint16_t,const uint8_t *,unsigned) const {return true;}
  virtual bool allowed_startup_read(uint8_t,uint16_t,const uint8_t *,unsigned) const {return false;}
  virtual bool startup_response(uint8_t,uint16_t,const uint8_t *,unsigned,const uint8_t *,unsigned) {return false;}
  virtual void frame(const ebus::EBUSDecodedFrame &,bool,uint32_t) {}
  virtual void publish() {}
  virtual void write_sent(const WriteCommand &) {}
  virtual void write_finished(const WriteCommand &) {}
  virtual bool prepare_control(WriteCommand &) {return true;}
  virtual bool confirms(const WriteCommand &,const ebus::EBUSDecodedFrame &) const {return false;}
};
struct WriteCommand {
  uint8_t dst{},len{},width{},data[32]{};
  uint16_t command{},reg{},verify_command{};
  int verify_destination{-1},verify_owner{-1};
  bool valid{false},raw{false},requires_write{true};
  const char *rejection{"rejected"};
  int response_source{-1},response_command{-1};
  uint8_t response_prefix[32]{},response_prefix_len{};
  // Nonzero: observe confirmation independently of the transport/write slot.
  uint32_t confirmation_timeout{};
  uint32_t response_timeout{};
};
}
