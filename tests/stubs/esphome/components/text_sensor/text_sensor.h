#pragma once
#include <string>
namespace esphome::text_sensor {
class TextSensor {public:std::string state;unsigned publishes{};bool known{};
 bool has_state()const{return known;}void set_has_state(bool value){known=value;}
 void publish_state(const std::string &value){state=value;known=true;publishes++;}
};
}
