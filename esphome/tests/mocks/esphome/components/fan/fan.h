#pragma once

#include <optional>

namespace esphome {
namespace fan {

class FanTraits {
public:
  void set_speed(bool speed) { has_speed_ = speed; }
  void set_supported_speed_count(int count) { speed_count_ = count; }

  bool has_speed_ = false;
  int speed_count_ = 0;
};

class Fan;

class FanCall {
public:
  FanCall(Fan *parent) : parent_(parent) {}

  std::optional<bool> get_state() const { return state_; }
  std::optional<int> get_speed() const { return speed_; }

  FanCall &set_state(bool state) { state_ = state; return *this; }
  FanCall &set_speed(int speed) { speed_ = speed; return *this; }

  void perform();

private:
  Fan *parent_;
  std::optional<bool> state_;
  std::optional<int> speed_;
};

class Fan {
public:
  virtual ~Fan() = default;

  bool state{false};
  int speed{0};
  int publish_count{0};

  virtual FanTraits get_traits() { return FanTraits(); }
  virtual void control(const FanCall &call) {}

  void publish_state() { publish_count++; }

  FanCall make_call() { return FanCall(this); }
};

inline void FanCall::perform() {
  if (parent_) parent_->control(*this);
}

} // namespace fan
} // namespace esphome
