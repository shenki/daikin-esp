#pragma once

namespace esphome {
namespace sensor {

class Sensor {
public:
  float last_state = 0;
  bool state_published = false;

  void publish_state(float state) {
    last_state = state;
    state_published = true;
  }
};

} // namespace sensor
} // namespace esphome

#define SUB_SENSOR(name) \
 protected: \
  sensor::Sensor *name##_sensor_{nullptr}; \
 public: \
  void set_##name##_sensor(sensor::Sensor *s) { name##_sensor_ = s; }
