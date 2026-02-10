#pragma once

namespace esphome {
namespace binary_sensor {

class BinarySensor {
public:
  bool last_state = false;
  bool state_published = false;

  void publish_state(bool state) {
    last_state = state;
    state_published = true;
  }
};

} // namespace binary_sensor
} // namespace esphome

#define SUB_BINARY_SENSOR(name) \
 protected: \
  binary_sensor::BinarySensor *name##_binary_sensor_{nullptr}; \
 public: \
  void set_##name##_binary_sensor(binary_sensor::BinarySensor *s) { name##_binary_sensor_ = s; }
