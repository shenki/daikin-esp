#include "test_helper.h"

using namespace esphome;
using namespace esphome::daikin_ducted;
using namespace esphome::climate;

// Real 0x38 control request packet captured from P1P2 bus (24 bytes).
// Header: REQUEST (0x00), AUX_CONTROLLER (0xF0), OPERATION_CONTROL (0x38)
// Payload starts at byte 3.
static const uint8_t control_request[] = {
    0x00, 0xf0, 0x38,        // header: direction, address, type
    0x01,                     // payload[0]:  power = ON
    0x00,                     // payload[1]:  (unused)
    0x62,                     // payload[2]:  mode = COOL (0x62)
    0x02,                     // payload[3]:  action = COOLING
    0x19,                     // payload[4]:  cooling setpoint = 25
    0x00,                     // payload[5]:  (unused)
    0x31,                     // payload[6]:  cooling fan = MEDIUM (0x30) + flags
    0x00,                     // payload[7]:  (unused)
    0x15,                     // payload[8]:  heating setpoint = 21
    0x00,                     // payload[9]:  (unused)
    0x31,                     // payload[10]: heating fan = MEDIUM (0x30) + flags
    0x01,                     // payload[11]: unknown
    0x00,                     // payload[12]: (unused)
    0x2a,                     // payload[13]: (unused)
    0x10,                     // payload[14]: (unused)
    0xc0,                     // payload[15]: status_flags
    0x38, 0x18, 0xc7, 0x30,  // payload[16-19]: trailing data
    0x2c                      // CRC
};

class ProtocolTest : public ::testing::Test {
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

// ---------------------------------------------------------------------------
// Reading state from the device
// ---------------------------------------------------------------------------

TEST_F(ProtocolTest, ReadControlState) {
    const uint8_t *payload = &control_request[3];
    climate.handle_control_packet(payload);

    EXPECT_EQ(climate.mode, CLIMATE_MODE_COOL);
    EXPECT_EQ(climate.target_temperature, 25);
    EXPECT_EQ(climate.fan_mode, CLIMATE_FAN_MEDIUM);
    EXPECT_EQ(climate.action, CLIMATE_ACTION_COOLING);

    // A response packet should have been sent
    EXPECT_EQ(test_capture::write_count, 1);
}

TEST_F(ProtocolTest, ReadPowerOff) {
    // Copy the control request and set power to OFF
    uint8_t pkt[sizeof(control_request)];
    memcpy(pkt, control_request, sizeof(pkt));
    pkt[3] = 0x00;  // payload[0]: power = OFF

    const uint8_t *payload = &pkt[3];
    climate.handle_control_packet(payload);

    EXPECT_EQ(climate.mode, CLIMATE_MODE_OFF);
    EXPECT_EQ(climate.action, CLIMATE_ACTION_OFF);
}

// ---------------------------------------------------------------------------
// Writing state changes to the device
// ---------------------------------------------------------------------------

TEST_F(ProtocolTest, WriteModeChange) {
    climate.mode = CLIMATE_MODE_HEAT;
    climate.mode_updated = true;

    const uint8_t *payload = &control_request[3];
    climate.handle_control_packet(payload);

    ASSERT_EQ(test_capture::write_count, 1);
    ASSERT_GE(test_capture::last_written.size(), 21u);

    const auto &resp = test_capture::last_written;
    EXPECT_EQ(resp[3], PowerState::ON);           // power ON
    EXPECT_EQ(resp[4], OperatingMode::HEAT);       // operating_mode = HEAT (0x61)
    EXPECT_EQ(resp[6], FanSpeed::CHANGED_FLAG);    // reserved_6 = 0x80 signals mode change
    EXPECT_FALSE(climate.mode_updated);
}

TEST_F(ProtocolTest, WriteModeOff) {
    climate.mode = CLIMATE_MODE_OFF;
    climate.mode_updated = true;

    const uint8_t *payload = &control_request[3];
    climate.handle_control_packet(payload);

    ASSERT_EQ(test_capture::write_count, 1);
    ASSERT_GE(test_capture::last_written.size(), 21u);

    EXPECT_EQ(test_capture::last_written[3], PowerState::OFF);  // power OFF
    EXPECT_FALSE(climate.mode_updated);
}

TEST_F(ProtocolTest, WriteTargetTemp) {
    climate.mode = CLIMATE_MODE_COOL;
    climate.target_temperature = 22;
    climate.target_temperature_updated = true;

    const uint8_t *payload = &control_request[3];
    climate.handle_control_packet(payload);

    ASSERT_EQ(test_capture::write_count, 1);
    ASSERT_GE(test_capture::last_written.size(), 21u);

    EXPECT_EQ(test_capture::last_written[5], 22);  // cooling_setpoint
    EXPECT_FALSE(climate.target_temperature_updated);
}

TEST_F(ProtocolTest, WriteHeatingTargetTemp) {
    // Build a control request that is already in HEAT mode so
    // handle_control_packet reads mode=HEAT from the device.
    uint8_t heat_request[sizeof(control_request)];
    memcpy(heat_request, control_request, sizeof(heat_request));
    heat_request[5] = OperatingMode::HEAT;  // payload[2]: mode = HEAT
    heat_request[sizeof(heat_request) - 1] = calculate_crc(heat_request, sizeof(heat_request) - 1);

    climate.target_temperature = 20;
    climate.target_temperature_updated = true;

    const uint8_t *payload = &heat_request[3];
    climate.handle_control_packet(payload);

    ASSERT_EQ(test_capture::write_count, 1);
    ASSERT_GE(test_capture::last_written.size(), 21u);

    EXPECT_EQ(test_capture::last_written[9], 20);  // heating_setpoint
}

TEST_F(ProtocolTest, WriteFanSpeed) {
    climate.fan_mode = CLIMATE_FAN_HIGH;
    climate.fan_updated = true;

    const uint8_t *payload = &control_request[3];
    climate.handle_control_packet(payload);

    ASSERT_EQ(test_capture::write_count, 1);
    ASSERT_GE(test_capture::last_written.size(), 21u);

    const auto &resp = test_capture::last_written;

    // Fan speed = HIGH (0x50) | CHANGED_FLAG (0x80) = 0xD0, ORed with
    // non-speed bits from the original request fan byte (0x31 & ~0x70 = 0x01)
    // Result: 0xD0 | 0x01 = 0xD1
    uint8_t expected = (FanSpeed::HIGH | FanSpeed::CHANGED_FLAG)
                     | (control_request[9] & ~FanSpeed::MASK);
    EXPECT_EQ(resp[7], expected);    // cooling_fan_speed
    EXPECT_EQ(resp[11], expected);   // heating_fan_speed
    EXPECT_FALSE(climate.fan_updated);
}

// ---------------------------------------------------------------------------
// Temperature packet handling
// ---------------------------------------------------------------------------

TEST_F(ProtocolTest, IndoorTemperature) {
    // Real 0x11 temperature request: indoor temp at bytes 8-9 = 0x1A 0x41
    uint8_t temp_request[] = {
        0x00, 0x00, 0x11, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x1a, 0x41, 0x00, 0x00, 0x00, 0x00, 0xc2
    };

    climate.handle_temperature_packet(temp_request, false);

    // 0x1A = 26, 0x41 = 65 -> 26 + 65/256 = 26.254
    EXPECT_NEAR(climate.current_temperature, 26.254, 0.01);
    EXPECT_NEAR(indoor_sensor.last_state, 26.254, 0.01);
}

TEST_F(ProtocolTest, OutdoorTemperature) {
    // Real 0x11 temperature response: outdoor at bytes 8-9, coolant at 14-15
    uint8_t temp_response[] = {
        0x40, 0x00, 0x11, 0x02, 0x00, 0x00, 0x00, 0x00,
        0x19, 0x58, 0x00, 0x00, 0x00, 0x00, 0x19, 0x94,
        0x42
    };

    climate.handle_temperature_packet(temp_response, true);

    // Outdoor: 0x19 = 25, 0x58 = 88 -> 25 + 88/256 = 25.344
    EXPECT_NEAR(outdoor_sensor.last_state, 25.344, 0.01);
    // Coolant: 0x19 = 25, 0x94 = 148 -> 25 + 148/256 = 25.578
    EXPECT_NEAR(coolant_sensor.last_state, 25.578, 0.01);
}

// ---------------------------------------------------------------------------
// Counter/alarm (filter) handling via inject_packet
// ---------------------------------------------------------------------------

TEST_F(ProtocolTest, FilterNeedsClean) {
    // Real 0x39 counter/alarm request with filter status = 0x02 (needs clean)
    uint8_t counter_request[] = {
        0x00, 0xf0, 0x39, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0xa4
    };

    climate.inject_packet(counter_request, sizeof(counter_request));

    EXPECT_TRUE(filter_sensor.last_state);
}

TEST_F(ProtocolTest, FilterOk) {
    // Counter/alarm request with filter status = 0x00 (no cleaning needed).
    // Build packet and compute CRC so inject_packet validation passes.
    uint8_t pkt[] = {
        0x00, 0xf0, 0x39, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00  // CRC placeholder
    };
    pkt[sizeof(pkt) - 1] = calculate_crc(pkt, sizeof(pkt) - 1);

    climate.inject_packet(pkt, sizeof(pkt));

    EXPECT_FALSE(filter_sensor.last_state);
}

// ---------------------------------------------------------------------------
// Status flags
// ---------------------------------------------------------------------------

TEST_F(ProtocolTest, StatusFlagsPowerOn) {
    // Feed a control request with power ON; the response should have POWER_ON flag
    const uint8_t *payload = &control_request[3];
    climate.handle_control_packet(payload);

    ASSERT_EQ(test_capture::write_count, 1);
    ASSERT_GE(test_capture::last_written.size(), 21u);

    EXPECT_TRUE(test_capture::last_written[16] & StatusFlags::POWER_ON);
}
