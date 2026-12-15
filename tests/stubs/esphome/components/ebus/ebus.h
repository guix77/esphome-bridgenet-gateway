#pragma once
#include <cstdint>
#include <cstddef>
#include <functional>
#include <vector>
namespace esphome::ebus {
struct EBUSDecodedFrame { uint8_t src{},dst{},pb{},sb{},data[32]{}; size_t data_len{}; };
struct EBUSResponse { uint8_t src{},dst{},pb{},sb{};std::vector<uint8_t> data; };
class EBUSHub {
 public:
 bool passive=true, admit=true; unsigned sends=0;
 float rate=0;int last_dst=0,last_command=0;std::vector<uint8_t> last_data;
 std::function<void(const EBUSDecodedFrame&)> on_frame,on_response;
 std::function<void(bool,const EBUSResponse&)> done;
 void set_rate_limit(float startup,float,uint32_t) {rate=startup;}
 uint8_t get_address(){return 0x31;}
 void set_listen_only(bool v){passive=v;} bool is_listen_only(){return passive;}
 template<typename T> void add_on_frame_callback(T f){on_frame=f;}
 template<typename T> void add_on_response_callback(T f){on_response=f;}
 template<typename T> bool send_request(int dst,int pb,int sb,const std::vector<uint8_t>& data,T f){if(!admit)return false;sends++;last_dst=dst;last_command=(pb<<8)|sb;last_data=data;done=f;return true;}
 unsigned get_stat_success(){return 0;} unsigned get_stat_failed(){return 0;}
 unsigned get_stat_bus_lost(){return 0;} unsigned get_stat_crc_errors(){return 0;}
 unsigned get_stat_frames_seen(){return 0;} unsigned get_stat_responses_seen(){return 0;}
 unsigned get_stat_rx_bytes(){return 0;} unsigned get_peer_count(){return 0;}
};
}
