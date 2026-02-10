# Daikin P1P2 Unit Testing Implementation Plan

> **For Claude:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Add native host-compiled GoogleTest unit tests for the Daikin P1P2 protocol component, validating against real bus traffic.

**Architecture:** Mock ESPHome framework headers under `tests/mocks/` so `daikin_ducted.cpp` compiles natively with g++. Tests `#include "daikin_ducted.cpp"` directly to access static functions. HomebusRMT mock captures `write_bytes()` output for response inspection.

**Tech Stack:** C++17, GoogleTest 1.17 (libgtest-dev), g++, make

---

### Task 1: Create Mock ESPHome Headers

**Files:**
- Create: `tests/mocks/esphome/core/component.h`
- Create: `tests/mocks/esphome/core/log.h`
- Create: `tests/mocks/esphome/components/climate/climate.h`
- Create: `tests/mocks/esphome/components/fan/fan.h`
- Create: `tests/mocks/esphome/components/sensor/sensor.h`
- Create: `tests/mocks/esphome/components/binary_sensor/binary_sensor.h`
- Create: `tests/mocks/homebus_rmt.h`

These are minimal stubs matching the interfaces used by `daikin_ducted.cpp` and `daikin_ducted.h`. See the source files for exact method signatures needed.

Key mock behaviours:
- `HomebusRMT::write_bytes()` stores packet in a public `std::vector<uint8_t> last_written` for test assertions
- `sensor::Sensor::publish_state(float)` stores value in public `float last_state`
- `binary_sensor::BinarySensor::publish_state(bool)` stores value in public `bool last_state`
- `climate::Climate::publish_state()` is a no-op (state is read directly from member fields)
- `fan::Fan::publish_state()` is a no-op
- `ESP_LOG*` macros are no-ops
- `SUB_SENSOR(name)` expands to `sensor::Sensor *name##_sensor_{nullptr}; void set_##name##_sensor(sensor::Sensor *s) { name##_sensor_ = s; }`
- `SUB_BINARY_SENSOR(name)` same pattern for binary_sensor

**Step 1: Create all mock header files** (code provided in task)

**Step 2: Create a minimal compilation test**

Create `tests/test_compiles.cpp`:
```cpp
#include <gtest/gtest.h>
#include "daikin_ducted.cpp"

TEST(Smoke, Compiles) {
    EXPECT_TRUE(true);
}
```

**Step 3: Compile to verify mocks work**

```bash
cd /home/joel/dev/aircon/daikin-esp/esphome
g++ -std=c++17 -I tests/mocks -I components/daikin_ducted \
    tests/test_compiles.cpp \
    -lgtest -lgtest_main -pthread -o tests/run_tests
./tests/run_tests
```

Expected: 1 test passes.

**Step 4: Commit**

```bash
git add tests/
git commit -m "test: add mock ESPHome headers and smoke test"
```

---

### Task 2: CRC Tests

**Files:**
- Create: `tests/test_crc.cpp`

Test `calculate_crc()` against real packets from `log-20260210.txt`. Each packet's last byte is its CRC. We verify CRC of all-bytes-except-last equals that last byte.

**Step 1: Write test_crc.cpp**

Test vectors (from log):
- Control request 0x38: `{0x00,0xf0,0x38,0x01,0x00,0x62,0x02,0x19,0x00,0x31,0x00,0x15,0x00,0x31,0x01,0x00,0x2a,0x10,0xc0,0x38,0x18,0xc7,0x30}` CRC=`0x2c`
- Control response 0x38: `{0x40,0xf0,0x38,0x01,0x62,0x19,0x00,0x31,0x00,0x15,0x00,0x31,0x01,0x00,0x00,0x00,0xe0,0x00,0x00,0x00}` CRC=`0x60`
- Temp request 0x11: `{0x00,0x00,0x11,0x00,0x00,0x00,0x00,0x00,0x1a,0x41,0x00,0x00,0x00,0x00}` CRC=`0xc2`
- Temp response 0x11: `{0x40,0x00,0x11,0x02,0x00,0x00,0x00,0x00,0x19,0x58,0x00,0x00,0x00,0x00,0x19,0x94}` CRC=`0x42`
- Counter/alarm 0x39: `{0x00,0xf0,0x39,0x00,0x00,0x00,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x00,0x00,0x00}` CRC=`0xa4`
- Counter response: `{0x40,0xf0,0x39,0x00,0x00,0x00,0x00,0x00}` CRC=`0x5e`
- Operating status 0x10: `{0x00,0x00,0x10,0x01,0x62,0x02,0x19,0x00,0x31,0x00,0x02,0x00,0x00,0x00,0x00,0x00,0x05,0x40,0x00,0x00,0x00,0x00,0x00}` CRC=`0x47`
- Unknown 0x3A request: `{0x00,0xf0,0x3a,0x02,0x00,0x00,0x00,0x07,0x00,0x19,0x00,0x20,0x00,0x80,0x80}` CRC=`0x41`
- Unknown 0x3A response: `{0x40,0xf0,0x3a,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}` CRC=`0xc4`

**Step 2: Compile and run**

```bash
g++ -std=c++17 -I tests/mocks -I components/daikin_ducted \
    tests/test_crc.cpp -lgtest -lgtest_main -pthread -o tests/run_tests
./tests/run_tests --gtest_filter='CRC*'
```

**Step 3: Commit**

```bash
git add tests/test_crc.cpp
git commit -m "test: CRC validation against real bus traffic"
```

---

### Task 3: Conversion Tests

**Files:**
- Create: `tests/test_conversions.cpp`

Test all pure conversion functions. These are `static` in `daikin_ducted.cpp`, so `#include "daikin_ducted.cpp"` to access them.

**Step 1: Write test_conversions.cpp**

Tests:
- `fixed_point_to_float(0x1a, 0x41)` == approx 26.254 (indoor from log)
- `fixed_point_to_float(0x19, 0x58)` == approx 25.344 (outdoor from log)
- `fixed_point_to_float(0x19, 0x94)` == approx 25.578 (coolant from log)
- `fixed_point_to_float(0x00, 0x00)` == 0.0
- `fixed_point_to_float(0xff, 0xff)` == approx 255.996
- Mode round-trips: FAN_ONLY, HEAT, COOL, HEAT_COOL, DRY
- `p1p2_to_climate_mode` with unknown value returns OFF
- Fan round-trips: LOW, MEDIUM, HIGH
- `p1p2_to_climate_fan` with MASK applied (e.g. 0x30 | 0x80 → still MEDIUM)
- `p1p2_fan_to_speed_level`: LOW=1, MEDIUM=2, HIGH=3
- `p1p2_to_climate_action`: IDLE=FAN, HEATING=HEATING, COOLING=COOLING

**Step 2: Compile and run**

```bash
g++ -std=c++17 -I tests/mocks -I components/daikin_ducted \
    tests/test_conversions.cpp -lgtest -lgtest_main -pthread -o tests/run_tests
./tests/run_tests --gtest_filter='Conversion*'
```

**Step 3: Commit**

```bash
git add tests/test_conversions.cpp
git commit -m "test: protocol conversion round-trip tests"
```

---

### Task 4: Protocol Handler Tests

**Files:**
- Create: `tests/test_protocol.cpp`

Test `handle_control_packet()` and `handle_temperature_packet()` by constructing a `DaikinClimate` with mock sensors and feeding it real packet data. Inspect resulting state and captured `write_bytes()` response.

**Step 1: Write test_protocol.cpp**

Needs a test helper that creates a DaikinClimate, attaches mock sensors, and provides access to the HomebusRMT mock. Since `homebus_` is protected, the test `#include`s the .cpp (which makes statics available) and can construct instances.

Test cases:
- **ReadControlState**: Feed 0x38 request payload `{0x01,0x00,0x62,0x02,0x19,0x00,0x31,0x00,0x15,0x00,0x31,0x01,0x00,0x2a,0x10,0xc0,0x38,0x18,0xc7,0x30}`. Verify: mode=COOL, target_temp=25 (cooling setpoint), fan_mode=MEDIUM (0x31 & 0x70 = 0x30), action=COOLING (0x02), power=ON
- **WriteModeChange**: Set `mode = HEAT`, `mode_updated = true`. Feed same packet. Verify response byte 3 = ON, byte 4 = 0x61 (HEAT), byte 6 = 0x80 (CHANGED_FLAG)
- **WriteModeOff**: Set `mode = OFF`, `mode_updated = true`. Feed packet. Verify response byte 3 = OFF
- **WriteTargetTemp**: Set mode=COOL, target_temperature=22, target_temperature_updated=true. Feed packet. Verify response byte 5 = 22
- **WriteFanSpeed**: Set fan_mode=HIGH, fan_updated=true. Feed packet. Verify response cooling_fan_speed has HIGH|CHANGED_FLAG
- **IndoorTemperature**: Feed full 0x11 request packet. Verify current_temperature = 26.254
- **OutdoorTemperature**: Feed full 0x11 response packet. Verify outdoor sensor = 25.344, coolant sensor = 25.578
- **FilterClean**: Feed 0x39 with payload[6]=0x02. Verify filter binary sensor = true
- **FilterOk**: Feed 0x39 with payload[6]=0x00. Verify filter binary sensor = false

**Step 2: Compile and run**

```bash
g++ -std=c++17 -I tests/mocks -I components/daikin_ducted \
    tests/test_protocol.cpp -lgtest -lgtest_main -pthread -o tests/run_tests
./tests/run_tests --gtest_filter='Protocol*'
```

**Step 3: Commit**

```bash
git add tests/test_protocol.cpp
git commit -m "test: protocol handler tests with real packet data"
```

---

### Task 5: Callback Routing Tests

**Files:**
- Create: `tests/test_callback.cpp`

Test the main `DaikinClimate::callback()` static function which validates CRC and routes to handlers.

**Step 1: Write test_callback.cpp**

Test cases:
- **ValidCrcRouted**: Feed complete 0x38 packet with valid CRC via `callback()`. Verify a response was written (HomebusRMT mock has data)
- **BadCrcRejected**: Modify last byte of packet. Verify no response written
- **PollAuxResponse**: Feed `{0x00,0xf0,0x30,...}` poll packet. Verify 4-byte response sent
- **TemperatureRequest**: Feed 0x11 request. Verify current_temperature updated
- **TemperatureResponse**: Feed 0x11 response (dir=0x40, addr=0x00). Verify sensor values
- **Unknown3AHandled**: Feed 0x3A packet. Verify response sent with correct type byte

**Step 2: Compile and run, Step 3: Commit** (same pattern)

---

### Task 6: HomeKit & Fan Wrapper Tests

**Files:**
- Create: `tests/test_homekit_fan.cpp`

**Step 1: Write test_homekit_fan.cpp**

Test cases for `sync_auxiliary_climate()`:
- Parent mode=FAN_ONLY → aux mode=OFF, aux action=OFF
- Parent mode=DRY → aux mode=OFF, aux action=OFF
- Parent mode=COOL → aux mode=COOL, aux action matches parent
- Parent mode=HEAT → aux mode=HEAT
- Parent mode=HEAT_COOL → aux mode=HEAT_COOL
- target_temperature, current_temperature, fan_mode always copied

Test cases for DaikinFan (via ClimateCall capture on parent):
- Fan speed 1 → parent fan_mode = LOW
- Fan speed 2 → parent fan_mode = MEDIUM
- Fan speed 3 → parent fan_mode = HIGH
- Fan state on → parent mode = FAN_ONLY
- Fan state off → parent mode = OFF

**Step 2: Compile and run, Step 3: Commit**

---

### Task 7: Makefile Integration & Final Verification

**Files:**
- Modify: `Makefile`

**Step 1: Add test target to Makefile**

```makefile
.PHONY: all compile run logs test

test:
	g++ -std=c++17 -I tests/mocks -I components/daikin_ducted \
	    tests/test_crc.cpp tests/test_conversions.cpp tests/test_protocol.cpp \
	    tests/test_callback.cpp tests/test_homekit_fan.cpp \
	    -lgtest -lgtest_main -pthread -o tests/run_tests
	./tests/run_tests
```

Note: each test file `#include`s `daikin_ducted.cpp` so we do NOT list it separately (would cause duplicate symbols). Each test file compiles as its own translation unit with its own copy of the statics.

**Step 2: Run `make test`**

Expected: all tests pass.

**Step 3: Run `make compile`**

Verify ESP32 build still works (mocks haven't affected production code).

**Step 4: Commit**

```bash
git add Makefile
git commit -m "test: add make test target for native unit tests"
```
