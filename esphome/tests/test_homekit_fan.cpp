#include "test_helper.h"

using namespace esphome::daikin_ducted;
using namespace esphome::climate;

// =============================================================================
// sync_auxiliary_climate() tests
// =============================================================================

class SyncAuxTest : public ::testing::Test {
protected:
  TestDaikinClimate climate;
  DaikinClimateHomeKit aux;

  void SetUp() override {
    climate.aux_climate_ = &aux;
    test_capture::clear();
  }
};

TEST_F(SyncAuxTest, FanOnlyMappedToOff) {
  climate.mode = CLIMATE_MODE_FAN_ONLY;
  climate.action = CLIMATE_ACTION_FAN;

  climate.sync_auxiliary_climate();

  EXPECT_EQ(aux.mode, CLIMATE_MODE_OFF);
  EXPECT_EQ(aux.action, CLIMATE_ACTION_OFF);
}

TEST_F(SyncAuxTest, DryMappedToOff) {
  climate.mode = CLIMATE_MODE_DRY;
  climate.action = CLIMATE_ACTION_DRYING;

  climate.sync_auxiliary_climate();

  EXPECT_EQ(aux.mode, CLIMATE_MODE_OFF);
  EXPECT_EQ(aux.action, CLIMATE_ACTION_OFF);
}

TEST_F(SyncAuxTest, CoolForwarded) {
  climate.mode = CLIMATE_MODE_COOL;
  climate.action = CLIMATE_ACTION_COOLING;

  climate.sync_auxiliary_climate();

  EXPECT_EQ(aux.mode, CLIMATE_MODE_COOL);
  EXPECT_EQ(aux.action, CLIMATE_ACTION_COOLING);
}

TEST_F(SyncAuxTest, HeatForwarded) {
  climate.mode = CLIMATE_MODE_HEAT;
  climate.action = CLIMATE_ACTION_HEATING;

  climate.sync_auxiliary_climate();

  EXPECT_EQ(aux.mode, CLIMATE_MODE_HEAT);
  EXPECT_EQ(aux.action, CLIMATE_ACTION_HEATING);
}

TEST_F(SyncAuxTest, HeatCoolForwarded) {
  climate.mode = CLIMATE_MODE_HEAT_COOL;

  climate.sync_auxiliary_climate();

  EXPECT_EQ(aux.mode, CLIMATE_MODE_HEAT_COOL);
}

TEST_F(SyncAuxTest, TemperatureCopied) {
  climate.target_temperature = 22;
  climate.current_temperature = 26.5;
  climate.fan_mode = CLIMATE_FAN_HIGH;

  climate.sync_auxiliary_climate();

  EXPECT_EQ(aux.target_temperature, 22);
  EXPECT_FLOAT_EQ(aux.current_temperature, 26.5);
  ASSERT_TRUE(aux.fan_mode.has_value());
  EXPECT_EQ(*aux.fan_mode, CLIMATE_FAN_HIGH);
}

TEST_F(SyncAuxTest, PublishStateCalled) {
  climate.sync_auxiliary_climate();

  EXPECT_EQ(aux.publish_count, 1);
}

TEST_F(SyncAuxTest, NullAuxSafe) {
  climate.aux_climate_ = nullptr;

  climate.sync_auxiliary_climate();
  // Should not crash
}

// =============================================================================
// DaikinFan::control() tests
// =============================================================================

class FanControlTest : public ::testing::Test {
protected:
  TestDaikinClimate climate;
  DaikinFan fan;

  void SetUp() override {
    fan.set_parent(&climate);
    test_capture::clear();
  }
};

TEST_F(FanControlTest, FanOnSetsModeFanOnly) {
  auto call = fan.make_call();
  call.set_state(true);
  call.perform();

  EXPECT_EQ(climate.mode, CLIMATE_MODE_FAN_ONLY);
  EXPECT_TRUE(climate.mode_updated);
}

TEST_F(FanControlTest, FanOffSetsModeOff) {
  auto call = fan.make_call();
  call.set_state(false);
  call.perform();

  EXPECT_EQ(climate.mode, CLIMATE_MODE_OFF);
  EXPECT_TRUE(climate.mode_updated);
}

TEST_F(FanControlTest, Speed1SetsLow) {
  auto call = fan.make_call();
  call.set_speed(1);
  call.perform();

  ASSERT_TRUE(climate.fan_mode.has_value());
  EXPECT_EQ(*climate.fan_mode, CLIMATE_FAN_LOW);
  EXPECT_TRUE(climate.fan_updated);
}

TEST_F(FanControlTest, Speed2SetsMedium) {
  auto call = fan.make_call();
  call.set_speed(2);
  call.perform();

  ASSERT_TRUE(climate.fan_mode.has_value());
  EXPECT_EQ(*climate.fan_mode, CLIMATE_FAN_MEDIUM);
  EXPECT_TRUE(climate.fan_updated);
}

TEST_F(FanControlTest, Speed3SetsHigh) {
  auto call = fan.make_call();
  call.set_speed(3);
  call.perform();

  ASSERT_TRUE(climate.fan_mode.has_value());
  EXPECT_EQ(*climate.fan_mode, CLIMATE_FAN_HIGH);
  EXPECT_TRUE(climate.fan_updated);
}

// =============================================================================
// DaikinClimateHomeKit::control() tests
// =============================================================================

class HomeKitControlTest : public ::testing::Test {
protected:
  TestDaikinClimate climate;
  DaikinClimateHomeKit homekit;

  void SetUp() override {
    homekit.set_parent(&climate);
    test_capture::clear();
  }
};

TEST_F(HomeKitControlTest, ModeForwarded) {
  auto call = homekit.make_call();
  call.set_mode(CLIMATE_MODE_COOL);
  call.perform();

  EXPECT_EQ(climate.mode, CLIMATE_MODE_COOL);
  EXPECT_TRUE(climate.mode_updated);
}

TEST_F(HomeKitControlTest, TargetTempForwarded) {
  auto call = homekit.make_call();
  call.set_target_temperature(22);
  call.perform();

  EXPECT_EQ(climate.target_temperature, 22);
  EXPECT_TRUE(climate.target_temperature_updated);
}

TEST_F(HomeKitControlTest, FanModeForwarded) {
  auto call = homekit.make_call();
  call.set_fan_mode(CLIMATE_FAN_HIGH);
  call.perform();

  ASSERT_TRUE(climate.fan_mode.has_value());
  EXPECT_EQ(*climate.fan_mode, CLIMATE_FAN_HIGH);
  EXPECT_TRUE(climate.fan_updated);
}

TEST_F(HomeKitControlTest, NullParentSafe) {
  DaikinClimateHomeKit orphan;
  // parent_ defaults to nullptr, no set_parent() called

  auto call = orphan.make_call();
  call.set_mode(CLIMATE_MODE_COOL);
  call.perform();
  // Should not crash
}
