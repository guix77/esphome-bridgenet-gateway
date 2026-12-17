// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "../bridgenet/research_core.h"
#include "../bridgenet/profile.h"
#include <cstring>

namespace esphome::bridgenet {
constexpr uint16_t ENERGY_IDS[3][2]={{0x40da,0x41da},{0x52da,0x53da},{0x54da,0x55da}};
inline bool energy_word(uint16_t id) {
  for(const auto &pair:ENERGY_IDS)if(id==pair[0] || id==pair[1])return true;
  return false;
}
// IDs are written in wire order, e.g. 0x6313 is sent as 63 13.
inline bool allowed_read(int destination, int command, int reg) {
  if (command == 0x2000 && destination == 0x7c) {
    if(reg>=0 && reg<=65535 && energy_word(uint16_t(reg)))return true;
    constexpr int ids[] = {0x6713,0x6313,0x6413,0x6513,0x6613,0x6c13,0x7bfa,0x7cfa,
                          0xde89,0x1a21,0x0c88,0x6b2d,0x662d,0x692d,0x672d,0x6a2d,0x0b21,0x4c2d,0x738e,0x6e8b};
    for (int id : ids) if (reg == id) return true;
  }
  if (command == 0x2001 && destination == 0xfe) {
    constexpr int ids[] = {0x0220,0x6126,0x6226,0x0b20,0x7d26,0xc028,0x712b};
    for (int id : ids) if (reg == id) return true;
  }
  return false;
}
// Explicit Aquanext profile bindings; never infer master/slave aliases globally.
inline bool profile_register(uint16_t id) {
  return allowed_read(0x7c,0x2000,id) || allowed_read(0xfe,0x2001,id) ||
         id==0x6147 || id==0xd69a || id==0xc29a;
}
inline uint8_t owner_for(uint8_t dst, uint16_t cmd) {
  return cmd==0x2001 && dst==0xfe ? 0x77 : dst;
}
inline uint8_t broadcast_owner(uint16_t id) {
  return allowed_read(0x7c,0x2000,id) ? 0x7c : 0x77;
}
inline bool valid_profile_value(uint16_t id,const uint8_t *raw,unsigned width) {
  if(energy_word(id))return width==2; // Unsigned words have no established sentinel.
  if(width==2)return !(raw[0]==0 && raw[1]==0x80); // ebusd SIN replacement, not Nimbus 7fff.
  if(id==0x0220 || id==0x0b20 || id==0x1a21 || id==0x0c88 || id==0x0b21)return raw[0]<=1;
  if(id==0xde89)return raw[0]<=2;
  if(id==0xc028)return raw[0]==1 || raw[0]==2;
  return true; // Untyped composite pieces remain raw, with no inferred semantics.
}
// Values are integers; temperature arguments are tenths of a degree, never floats.
// This models the supplied CSV wire intent; it is not hardware write validation.
inline WriteCommand encode_setting(uint16_t reg, int value) {
  WriteCommand w;w.reg=reg;w.dst=0xfe;w.command=0x2020;w.width=1;
  int low=0,high=1;
  switch(reg) {
    case 0x0220:w.command=0x200e;break;
    case 0x6126:w.command=0x200e;w.width=2;low=400;high=750;break;
    case 0x6226:w.width=2;low=160;high=540;break;
    case 0x7d26:w.command=0x200e;w.width=2;low=600;high=700;break;
    case 0xde89:w.dst=0x7c;high=2;break;
    case 0x0b21:case 0x1a21:case 0x0c88:w.dst=0x7c;break;
    case 0x0b20:break;
    case 0xc028:low=1;high=2;break;
    default:return w;
  }
  if(value<low || value>high)return w;
  w.data[0]=reg>>8;w.data[1]=reg;w.data[2]=value;
  if(w.width==2)w.data[3]=value>>8;
  w.len=2+w.width;w.valid=true;
  w.verify_command=allowed_read(0x7c,0x2000,reg)?0x2000:0x2001;
  w.verify_destination=w.verify_command==0x2000?0x7c:0xfe;
  w.verify_owner=broadcast_owner(reg);return w;
}
inline bool valid_date(int year,int month,int day) {
  if(year<2000 || year>2099 || month<1 || month>12 || day<1)return false;
  constexpr int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
  return day<=days[month-1]+(month==2 && year%4==0);
}
// ebusd VTM + HDA: minute/hour, day/month/weekday/year-2000. No timezone conversion.
inline WriteCommand encode_clock(int year,int month,int day,int hour,int minute) {
  WriteCommand w;w.dst=0xfe;w.command=0x2070;
  if(!valid_date(year,month,day) || hour<0 || hour>23 || minute<0 || minute>59)return w;
  int days=0;for(int y=2000;y<year;y++)days+=365+(y%4==0);
  for(int m=1;m<month;m++)for(int d=1;valid_date(year,m,d);d++)days++;
  const int weekday=(days+day-1+5)%7+1; // 2000-01-01 was Saturday (6).
  w.data[0]=minute;w.data[1]=hour;w.data[2]=day;w.data[3]=month;
  w.data[4]=weekday;w.data[5]=year-2000;w.len=6;w.valid=true;return w;
}
inline WriteCommand encode_holidays(bool active,int year,int month,int day,int hour,int minute,int flag) {
  WriteCommand w;w.dst=0xfe;w.command=0x2071;w.len=7;w.confirmation_timeout=360000;
  if(!active) {w.data[0]=0;std::memset(w.data+1,0xff,6);w.valid=true;return w;}
  if(!valid_date(year,month,day) || hour<0 || hour>23 || minute<0 || minute>59 || flag<0 || flag>254)return w;
  w.data[0]=3;w.data[1]=minute;w.data[2]=hour;w.data[3]=day;
  w.data[4]=month;w.data[5]=year-2000;w.data[6]=flag;
  w.valid=true;return w;
}
}
