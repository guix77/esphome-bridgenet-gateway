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
 std::function<void(const EBUSDecodedFrame&)> on_frame,on_response;
 std::function<void(bool,const EBUSResponse&)> done;
 uint8_t get_address(){return 0x31;}
 void set_listen_only(bool v){passive=v;} bool is_listen_only(){return passive;}
 template<typename T> void add_on_frame_callback(T f){on_frame=f;}
 template<typename T> void add_on_response_callback(T f){on_response=f;}
 template<typename T> bool send_request(int,int,int,const std::vector<uint8_t>&,T f){if(!admit)return false;sends++;done=f;return true;}
 unsigned get_stat_success(){return 0;} unsigned get_stat_failed(){return 0;}
 unsigned get_stat_bus_lost(){return 0;} unsigned get_stat_crc_errors(){return 0;}
 unsigned get_stat_frames_seen(){return 0;} unsigned get_stat_responses_seen(){return 0;}
 unsigned get_stat_rx_bytes(){return 0;} unsigned get_peer_count(){return 0;}
};
}
