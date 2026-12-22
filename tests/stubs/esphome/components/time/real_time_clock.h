#pragma once
#include "esphome/core/time.h"
namespace esphome::time {
class RealTimeClock {
 public:
  ESPTime current{};
  ESPTime now() {return current;}
};
}
