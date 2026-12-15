#pragma once
namespace esphome::sensor {
class Sensor {public:float state{};unsigned publishes{};bool known{};
 bool has_state()const{return known;}void set_has_state(bool value){known=value;}
 void publish_state(float value){state=value;known=true;publishes++;}
};
}
