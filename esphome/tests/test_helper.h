#pragma once

// Include the production .cpp to access static functions (calculate_crc, conversions).
// Each test file that includes this becomes its own translation unit.
#include "daikin_ducted.cpp"

#include <gtest/gtest.h>
#include <vector>

// Global test capture for inspecting HomebusRMT::write_bytes() calls
namespace test_capture {
  extern std::vector<uint8_t> last_written;
  extern int write_count;
  void clear();
}

namespace esphome {
namespace daikin_ducted {

// Test helper that exposes protected members of DaikinClimate
class TestDaikinClimate : public DaikinClimate {
public:
  using DaikinClimate::callback;
  using DaikinClimate::handle_control_packet;
  using DaikinClimate::handle_temperature_packet;
  using DaikinClimate::sync_auxiliary_climate;
  using DaikinClimate::send_simple_response;
  using DaikinClimate::homebus_;
  using DaikinClimate::mode_updated;
  using DaikinClimate::fan_updated;
  using DaikinClimate::target_temperature_updated;
  using DaikinClimate::last_temp_state;
  using DaikinClimate::fan_;
  using DaikinClimate::aux_climate_;
  using DaikinClimate::indoor_temperature_sensor_;
  using DaikinClimate::outdoor_intake_temperature_sensor_;
  using DaikinClimate::coolant_temperature_sensor_;
  using DaikinClimate::filter_clean_binary_sensor_;

  // Simulate receiving a packet (calls the static callback)
  void inject_packet(const uint8_t *data, uint32_t length) {
    DaikinClimate::callback(this, data, length);
  }

  // Reset test state
  void reset_capture() {
    test_capture::clear();
  }
};

} // namespace daikin_ducted
} // namespace esphome
