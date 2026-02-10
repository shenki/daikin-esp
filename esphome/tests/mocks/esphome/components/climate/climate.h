#pragma once

#include <cstdint>
#include <optional>
#include <set>

namespace esphome {
namespace climate {

enum ClimateMode {
  CLIMATE_MODE_OFF,
  CLIMATE_MODE_HEAT_COOL,
  CLIMATE_MODE_COOL,
  CLIMATE_MODE_HEAT,
  CLIMATE_MODE_FAN_ONLY,
  CLIMATE_MODE_DRY,
  CLIMATE_MODE_AUTO,
};

enum ClimateFanMode {
  CLIMATE_FAN_ON,
  CLIMATE_FAN_OFF,
  CLIMATE_FAN_AUTO,
  CLIMATE_FAN_LOW,
  CLIMATE_FAN_MEDIUM,
  CLIMATE_FAN_HIGH,
  CLIMATE_FAN_MIDDLE,
  CLIMATE_FAN_FOCUS,
  CLIMATE_FAN_DIFFUSE,
  CLIMATE_FAN_QUIET,
};

enum ClimateAction {
  CLIMATE_ACTION_OFF,
  CLIMATE_ACTION_COOLING,
  CLIMATE_ACTION_HEATING,
  CLIMATE_ACTION_IDLE,
  CLIMATE_ACTION_DRYING,
  CLIMATE_ACTION_FAN,
};

constexpr uint32_t CLIMATE_SUPPORTS_CURRENT_TEMPERATURE = 1;
constexpr uint32_t CLIMATE_SUPPORTS_ACTION = 2;

class Climate;

class ClimateTraits {
public:
  void add_feature_flags(uint32_t flags) { features_ |= flags; }
  void set_supported_modes(std::set<ClimateMode> modes) { modes_ = modes; }
  void set_supported_fan_modes(std::set<ClimateFanMode> fan_modes) { fan_modes_ = fan_modes; }
  void set_visual_min_temperature(float min) { min_temp_ = min; }
  void set_visual_max_temperature(float max) { max_temp_ = max; }
  void set_visual_target_temperature_step(float step) { temp_step_ = step; }

  uint32_t features_ = 0;
  std::set<ClimateMode> modes_;
  std::set<ClimateFanMode> fan_modes_;
  float min_temp_ = 0, max_temp_ = 0, temp_step_ = 0;
};

class ClimateCall {
public:
  ClimateCall(Climate *parent) : parent_(parent) {}

  std::optional<ClimateMode> get_mode() const { return mode_; }
  std::optional<ClimateFanMode> get_fan_mode() const { return fan_mode_; }
  std::optional<float> get_target_temperature() const { return target_temperature_; }

  ClimateCall &set_mode(ClimateMode mode) { mode_ = mode; return *this; }
  ClimateCall &set_fan_mode(ClimateFanMode fan_mode) { fan_mode_ = fan_mode; return *this; }
  ClimateCall &set_target_temperature(float temp) { target_temperature_ = temp; return *this; }

  void perform();

private:
  Climate *parent_;
  std::optional<ClimateMode> mode_;
  std::optional<ClimateFanMode> fan_mode_;
  std::optional<float> target_temperature_;
};

class Climate {
public:
  virtual ~Climate() = default;

  ClimateMode mode{CLIMATE_MODE_OFF};
  std::optional<ClimateFanMode> fan_mode;
  float target_temperature{0};
  float current_temperature{0};
  ClimateAction action{CLIMATE_ACTION_OFF};

  int publish_count{0};

  virtual ClimateTraits traits() { return ClimateTraits(); }
  virtual void control(const ClimateCall &call) {}

  void publish_state() { publish_count++; }

  ClimateCall make_call() { return ClimateCall(this); }
};

inline void ClimateCall::perform() {
  if (parent_) parent_->control(*this);
}

} // namespace climate
} // namespace esphome
