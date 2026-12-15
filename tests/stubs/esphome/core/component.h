#pragma once
namespace esphome {
namespace setup_priority { constexpr float BUS=1000; }
class Component { public: void mark_failed() {} virtual ~Component()=default; virtual void setup(){} virtual void loop(){} virtual float get_setup_priority() const { return 0; } };
}
