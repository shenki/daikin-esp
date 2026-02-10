#include "test_helper.h"

using namespace esphome::daikin_ducted;
using namespace esphome::climate;

// =============================================================================
// FixedPoint conversion tests
// =============================================================================

TEST(FixedPoint, IndoorTemp) {
  EXPECT_NEAR(fixed_point_to_float(0x1a, 0x41), 26.254, 0.01);
}

TEST(FixedPoint, OutdoorTemp) {
  EXPECT_NEAR(fixed_point_to_float(0x19, 0x58), 25.344, 0.01);
}

TEST(FixedPoint, CoolantTemp) {
  EXPECT_NEAR(fixed_point_to_float(0x19, 0x94), 25.578, 0.01);
}

TEST(FixedPoint, Zero) {
  EXPECT_NEAR(fixed_point_to_float(0, 0), 0.0, 0.01);
}

TEST(FixedPoint, Max) {
  EXPECT_NEAR(fixed_point_to_float(0xff, 0xff), 255.996, 0.01);
}

TEST(FixedPoint, HalfDegree) {
  EXPECT_NEAR(fixed_point_to_float(20, 128), 20.5, 0.01);
}

// =============================================================================
// Mode conversion tests
// =============================================================================

TEST(ModeConversion, FanOnlyRoundTrip) {
  uint8_t p1p2 = climate_mode_to_p1p2(CLIMATE_MODE_FAN_ONLY);
  EXPECT_EQ(p1p2, 0x60);
  EXPECT_EQ(p1p2_to_climate_mode(p1p2), CLIMATE_MODE_FAN_ONLY);
}

TEST(ModeConversion, HeatRoundTrip) {
  uint8_t p1p2 = climate_mode_to_p1p2(CLIMATE_MODE_HEAT);
  EXPECT_EQ(p1p2, 0x61);
  EXPECT_EQ(p1p2_to_climate_mode(p1p2), CLIMATE_MODE_HEAT);
}

TEST(ModeConversion, CoolRoundTrip) {
  uint8_t p1p2 = climate_mode_to_p1p2(CLIMATE_MODE_COOL);
  EXPECT_EQ(p1p2, 0x62);
  EXPECT_EQ(p1p2_to_climate_mode(p1p2), CLIMATE_MODE_COOL);
}

TEST(ModeConversion, AutoRoundTrip) {
  uint8_t p1p2 = climate_mode_to_p1p2(CLIMATE_MODE_HEAT_COOL);
  EXPECT_EQ(p1p2, 0x63);
  EXPECT_EQ(p1p2_to_climate_mode(p1p2), CLIMATE_MODE_HEAT_COOL);
}

TEST(ModeConversion, DryRoundTrip) {
  uint8_t p1p2 = climate_mode_to_p1p2(CLIMATE_MODE_DRY);
  EXPECT_EQ(p1p2, 0x67);
  EXPECT_EQ(p1p2_to_climate_mode(p1p2), CLIMATE_MODE_DRY);
}

TEST(ModeConversion, UnknownModeReturnsOff) {
  EXPECT_EQ(p1p2_to_climate_mode(0xFF), CLIMATE_MODE_OFF);
}

TEST(ModeConversion, OffDefaultsToAuto) {
  EXPECT_EQ(climate_mode_to_p1p2(CLIMATE_MODE_OFF), 0x63);
}

// =============================================================================
// Fan conversion tests
// =============================================================================

TEST(FanConversion, LowRoundTrip) {
  uint8_t p1p2 = climate_fan_to_p1p2(CLIMATE_FAN_LOW);
  EXPECT_EQ(p1p2, 0x10);
  EXPECT_EQ(p1p2_to_climate_fan(p1p2), CLIMATE_FAN_LOW);
}

TEST(FanConversion, MediumRoundTrip) {
  uint8_t p1p2 = climate_fan_to_p1p2(CLIMATE_FAN_MEDIUM);
  EXPECT_EQ(p1p2, 0x30);
  EXPECT_EQ(p1p2_to_climate_fan(p1p2), CLIMATE_FAN_MEDIUM);
}

TEST(FanConversion, HighRoundTrip) {
  uint8_t p1p2 = climate_fan_to_p1p2(CLIMATE_FAN_HIGH);
  EXPECT_EQ(p1p2, 0x50);
  EXPECT_EQ(p1p2_to_climate_fan(p1p2), CLIMATE_FAN_HIGH);
}

TEST(FanConversion, MaskedWithChangedFlag) {
  EXPECT_EQ(p1p2_to_climate_fan(0x30 | 0x80), CLIMATE_FAN_MEDIUM);
}

TEST(FanConversion, UnknownDefaultsMedium) {
  EXPECT_EQ(p1p2_to_climate_fan(0x00), CLIMATE_FAN_MEDIUM);
}

// =============================================================================
// Fan speed level tests
// =============================================================================

TEST(FanSpeedLevel, Low) {
  EXPECT_EQ(p1p2_fan_to_speed_level(0x10), 1);
}

TEST(FanSpeedLevel, Medium) {
  EXPECT_EQ(p1p2_fan_to_speed_level(0x30), 2);
}

TEST(FanSpeedLevel, High) {
  EXPECT_EQ(p1p2_fan_to_speed_level(0x50), 3);
}

TEST(FanSpeedLevel, WithChangedFlag) {
  EXPECT_EQ(p1p2_fan_to_speed_level(0x30 | 0x80), 2);
}

// =============================================================================
// Action conversion tests
// =============================================================================

TEST(ActionConversion, Idle) {
  EXPECT_EQ(p1p2_to_climate_action(0x00), CLIMATE_ACTION_FAN);
}

TEST(ActionConversion, Heating) {
  EXPECT_EQ(p1p2_to_climate_action(0x01), CLIMATE_ACTION_HEATING);
}

TEST(ActionConversion, Cooling) {
  EXPECT_EQ(p1p2_to_climate_action(0x02), CLIMATE_ACTION_COOLING);
}
