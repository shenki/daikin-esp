#include "test_helper.h"

TEST(Smoke, Compiles) {
  EXPECT_TRUE(true);
}

TEST(Smoke, CanCreateDaikinClimate) {
  esphome::daikin_ducted::TestDaikinClimate climate;
  EXPECT_EQ(climate.target_temperature, 25);
}
