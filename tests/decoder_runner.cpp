#include "decoder.h"
#include <iostream>
#include <string>
#include <vector>
using namespace esphome::bridgenet;
std::vector<uint8_t> hex(const std::string &s) {
  std::vector<uint8_t> out;
  if(s!="-" && s!="empty") for(size_t i=0;i<s.size();i+=2)out.push_back(std::stoul(s.substr(i,2),nullptr,16));
  return out;
}
int main() {
  unsigned cmd;std::string data,reply;
  while(std::cin>>cmd>>data>>reply) {
    auto d=hex(data),r=hex(reply);
    auto result=decode(cmd,d.data(),d.size(),r.data(),r.size(),reply!="-");
    std::cout<<"{\"status\":\""<<result.status<<"\",\"consumed\":"<<result.consumed<<",\"registers\":[";
    for(unsigned i=0;i<result.count;i++) {
      auto e=result.registers[i];
      std::cout<<(i?",":"")<<"{\"id\":"<<e.id<<",\"offset\":"<<unsigned(e.offset)<<",\"width\":"<<unsigned(e.width)
        <<",\"flag\":"<<(e.has_flag?std::to_string(e.flag):"null")<<",\"limits\":"<<(e.limits?"true":"false")
        <<",\"available\":"<<(e.available?"true":"false")<<",\"request\":"<<(e.request?"true":"false")<<"}";
    }
    std::cout<<"]}"<<std::endl;
  }
}
