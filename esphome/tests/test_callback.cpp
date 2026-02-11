#include "test_helper.h"

using namespace esphome;
using namespace esphome::daikin_ducted;
using namespace esphome::climate;

class CallbackTest : public ::testing::Test {
protected:
  TestDaikinClimate climate;
  sensor::Sensor indoor_sensor, outdoor_sensor, coolant_sensor;
  binary_sensor::BinarySensor filter_sensor;

  void SetUp() override {
    climate.set_indoor_temperature_sensor(&indoor_sensor);
    climate.set_outdoor_intake_temperature_sensor(&outdoor_sensor);
    climate.set_coolant_temperature_sensor(&coolant_sensor);
    climate.set_filter_clean_binary_sensor(&filter_sensor);
    test_capture::clear();
  }
};

// A valid control request (0x38) packet should be routed and produce a response.
TEST_F(CallbackTest, ValidCrcControlPacketRouted) {
  uint8_t pkt[] = {
    0x00, 0xf0, 0x38, 0x01, 0x00, 0x62, 0x02, 0x19,
    0x00, 0x31, 0x00, 0x15, 0x00, 0x31, 0x01, 0x00,
    0x2a, 0x10, 0xc0, 0x38, 0x18, 0xc7, 0x30, 0x2c
  };
  climate.inject_packet(pkt, sizeof(pkt));

  EXPECT_EQ(test_capture::write_count, 1);
  EXPECT_EQ(test_capture::last_written.size(), 21u);
  EXPECT_EQ(test_capture::last_written[2], 0x38);
}

// A packet with a corrupted CRC byte should be rejected entirely.
TEST_F(CallbackTest, BadCrcRejected) {
  uint8_t pkt[] = {
    0x00, 0xf0, 0x38, 0x01, 0x00, 0x62, 0x02, 0x19,
    0x00, 0x31, 0x00, 0x15, 0x00, 0x31, 0x01, 0x00,
    0x2a, 0x10, 0xc0, 0x38, 0x18, 0xc7, 0x30, 0xFF
  };
  climate.inject_packet(pkt, sizeof(pkt));

  EXPECT_EQ(test_capture::write_count, 0);
}

// A POLL_AUX (0x30) request should produce a simple response.
TEST_F(CallbackTest, PollAuxResponse) {
  uint8_t pkt[] = {0x00, 0xf0, 0x30, 0x00};
  pkt[3] = calculate_crc(pkt, 3);
  climate.inject_packet(pkt, sizeof(pkt));

  EXPECT_EQ(test_capture::write_count, 1);
  EXPECT_EQ(test_capture::last_written[0], 0x40);  // Direction::RESPONSE
  EXPECT_EQ(test_capture::last_written[1], 0xf0);  // Address::AUX_CONTROLLER
  EXPECT_EQ(test_capture::last_written[2], 0x30);  // PacketType::POLL_AUX
}

// A temperature request (type 0x11, addr 0x00, dir REQUEST) should update
// current_temperature but not generate any response on the bus.
TEST_F(CallbackTest, TemperatureRequestRouted) {
  uint8_t pkt[] = {
    0x00, 0x00, 0x11, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x1a, 0x41, 0x00, 0x00, 0x00, 0x00, 0xc2
  };
  climate.inject_packet(pkt, sizeof(pkt));

  EXPECT_NEAR(climate.current_temperature, 26.254, 0.01);
  EXPECT_EQ(test_capture::write_count, 0);
}

// A temperature response (type 0x11, dir RESPONSE) should update outdoor
// and coolant sensor readings.
TEST_F(CallbackTest, TemperatureResponseRouted) {
  uint8_t pkt[] = {
    0x40, 0x00, 0x11, 0x02, 0x00, 0x00, 0x00, 0x00,
    0x19, 0x58, 0x00, 0x00, 0x00, 0x00, 0x19, 0x94,
    0x42
  };
  climate.inject_packet(pkt, sizeof(pkt));

  EXPECT_NEAR(outdoor_sensor.last_state, 25.344, 0.01);
  EXPECT_NEAR(coolant_sensor.last_state, 25.578, 0.01);
}

// The unknown 0x3A packet should be handled with a simple response.
TEST_F(CallbackTest, Unknown3AHandled) {
  uint8_t pkt[] = {
    0x00, 0xf0, 0x3a, 0x02, 0x00, 0x00, 0x00, 0x07,
    0x00, 0x19, 0x00, 0x20, 0x00, 0x80, 0x80, 0x41
  };
  climate.inject_packet(pkt, sizeof(pkt));

  EXPECT_EQ(test_capture::write_count, 1);
  EXPECT_EQ(test_capture::last_written[0], 0x40);  // Direction::RESPONSE
  EXPECT_EQ(test_capture::last_written[2], 0x3a);  // packet type preserved
}

// A counter/alarm (0x39) request should publish filter state and send a response.
TEST_F(CallbackTest, CounterAlarmHandled) {
  uint8_t pkt[] = {
    0x00, 0xf0, 0x39, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xa4
  };
  climate.inject_packet(pkt, sizeof(pkt));

  EXPECT_EQ(test_capture::write_count, 1);
  EXPECT_EQ(filter_sensor.last_state, true);
}

// A packet addressed to MAIN_CONTROLLER (addr 0x00) with a type other than
// TEMPERATURES (0x11) should not be handled.
TEST_F(CallbackTest, NonAuxAddressIgnored) {
  uint8_t pkt[] = {
    0x00, 0x00, 0x10, 0x01, 0x62, 0x02, 0x19, 0x00,
    0x31, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x05, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x47
  };
  climate.inject_packet(pkt, sizeof(pkt));

  EXPECT_EQ(test_capture::write_count, 0);
}

// A response packet (dir=0x40) addressed to AUX_CONTROLLER should not
// trigger any handler, since the callback only processes REQUEST direction
// for AUX_CONTROLLER address.
TEST_F(CallbackTest, ResponseDirectionNotHandled) {
  uint8_t pkt[] = {
    0x40, 0xf0, 0x38, 0x01, 0x62, 0x19, 0x00, 0x31,
    0x00, 0x15, 0x00, 0x31, 0x01, 0x00, 0x00, 0x00,
    0xe0, 0x00, 0x00, 0x00, 0x60
  };
  climate.inject_packet(pkt, sizeof(pkt));

  EXPECT_EQ(test_capture::write_count, 0);
}
