#pragma once
#include <optional>
#include <cstddef>
namespace esphome::select {
class Select {public:bool known{};size_t index{};unsigned publishes{};
 bool has_state()const{return known;}void set_has_state(bool value){known=value;}
 std::optional<size_t> active_index()const{return known?std::optional<size_t>(index):std::nullopt;}
 void publish_state(size_t value){index=value;known=true;publishes++;}
};
}
