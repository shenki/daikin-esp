// Mock implementation of HomebusRMT for native testing.
// This file provides definitions for the methods declared in the REAL
// homebus_rmt.h (components/daikin_ducted/homebus_rmt.h).
// The real header is used (compiled with ESP-IDF type stubs).

#include "homebus_rmt.h"
#include <vector>

// Global test capture for write_bytes() calls
namespace test_capture {
  std::vector<uint8_t> last_written;
  int write_count = 0;

  void clear() {
    last_written.clear();
    write_count = 0;
  }
}

namespace esphome {
namespace daikin_ducted {

HomebusRMT::~HomebusRMT() = default;

void HomebusRMT::setup() {}
void HomebusRMT::dump_config() {}
void HomebusRMT::loop() {}
void HomebusRMT::start_receive_() {}

void HomebusRMT::write_bytes(const uint8_t *tx_data, uint8_t tx_data_size) {
  test_capture::last_written.assign(tx_data, tx_data + tx_data_size);
  test_capture::write_count++;
}

} // namespace daikin_ducted
} // namespace esphome
