#pragma once
namespace esphome::switch_ {
class Switch {public:bool state{},known{};unsigned publishes{};
 bool has_state()const{return known;}void set_has_state(bool value){known=value;}
 void publish_state(bool value){state=value;known=true;publishes++;}
};
}
