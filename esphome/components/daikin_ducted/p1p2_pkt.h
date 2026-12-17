#pragma once

#include <stddef.h>
#include <stdint.h>

namespace esphome
{
namespace daikin_ducted
{

// =============================================================================
// P1P2 Protocol Constants
// =============================================================================

// Packet direction (first byte)
namespace Direction
{
  constexpr uint8_t REQUEST = 0x00;
  constexpr uint8_t RESPONSE = 0x40;
  constexpr uint8_t INIT = 0x80;
}

// Device addresses (second byte)
namespace Address
{
  constexpr uint8_t MAIN_CONTROLLER = 0x00;
  constexpr uint8_t AUX_CONTROLLER = 0xF0;
}

// Packet types (third byte)
namespace PacketType
{
  constexpr uint8_t OPERATING_STATUS = 0x10;
  constexpr uint8_t TEMPERATURES = 0x11;
  constexpr uint8_t POLL_AUX = 0x30;
  constexpr uint8_t UNKNOWN_32 = 0x32;
  constexpr uint8_t OUTDOOR_UNIT_NAME = 0x35;
  constexpr uint8_t INDOOR_UNIT_NAME = 0x36;
  constexpr uint8_t OPERATION_CONTROL = 0x38;
  constexpr uint8_t COUNTER_ALARM = 0x39;
  constexpr uint8_t UNKNOWN_3A = 0x3A;
  constexpr uint8_t UNKNOWN_31 = 0x31;
}

// Operating modes
namespace OperatingMode
{
  constexpr uint8_t FAN_ONLY = 0x60;
  constexpr uint8_t HEAT = 0x61;
  constexpr uint8_t COOL = 0x62;
  constexpr uint8_t AUTO = 0x63;
  constexpr uint8_t DRY = 0x67;
  // Added to the new mode for one cycle when the main controller changes it
  constexpr uint8_t MAIN_CHANGED_FLAGS = 0x90;
}

// Current action/compressor state
namespace ActionState
{
  constexpr uint8_t IDLE = 0x00;      // Fan running, compressor off
  constexpr uint8_t HEATING = 0x01;
  constexpr uint8_t COOLING = 0x02;
}

// Fan speed values (bits 4-6, masked with 0x70)
namespace FanSpeed
{
  constexpr uint8_t LOW = 0x10;
  constexpr uint8_t MEDIUM = 0x30;
  constexpr uint8_t HIGH = 0x50;
  constexpr uint8_t MASK = 0x70;
}

// Bit 7 flag indicating a value has been changed by the auxiliary controller.
// The main controller sets the same bit in its requests for one cycle when it
// changes the fan speed.
constexpr uint8_t AUX_CHANGED_FLAG = 0x80;

// Power state. When the main controller switches the unit it sends 0x02
// (turning off) or 0x03 (turning on) for one cycle before 0x00 or 0x01, so
// bit 0 is the state.
namespace PowerState
{
  constexpr uint8_t OFF = 0x00;
  constexpr uint8_t ON = 0x01;
}

inline bool power_is_on(uint8_t power) { return (power & PowerState::ON) != 0; }

// Mode and fan speed bytes of a 0x38 request without the main controller's
// change flags
inline uint8_t plain_mode(uint8_t mode) { return mode & static_cast<uint8_t>(~OperatingMode::MAIN_CHANGED_FLAGS); }
inline uint8_t plain_fan(uint8_t fan) { return fan & static_cast<uint8_t>(~AUX_CHANGED_FLAG); }

// =============================================================================
// Packet Structures
// =============================================================================

// Generic P1P2 packet header
struct PacketHeader
{
  uint8_t direction;
  uint8_t address;
  uint8_t type;
};

// Packet Type 0x11 - Temperature readings
// Request (direction=0x00): indoor temperature at offset 8-9
// Response (direction=0x40): outdoor intake at 8-9, coolant at 14-15
namespace TemperaturePacket
{
  constexpr size_t INDOOR_TEMP_OFFSET = 8;
  constexpr size_t OUTDOOR_INTAKE_TEMP_OFFSET = 8;
  constexpr size_t COOLANT_TEMP_OFFSET = 14;
}

// Packet Type 0x39 - Counter/Alarm (Request payload offsets)
namespace CounterAlarm
{
  constexpr size_t FILTER_STATUS = 6;
  constexpr uint8_t FILTER_NEEDS_CLEAN = 0x02;
}

// Packet Type 0x38 - Operation Control (Request payload offsets)
namespace ControlRequest
{
  constexpr size_t POWER_STATUS = 0;
  constexpr size_t OPERATING_MODE = 2;
  constexpr size_t CURRENT_ACTION = 3;
  constexpr size_t COOLING_SETPOINT = 4;
  constexpr size_t COOLING_FAN_SPEED = 6;
  constexpr size_t HEATING_SETPOINT = 8;
  constexpr size_t HEATING_FAN_SPEED = 10;
  constexpr size_t UNKNOWN_11 = 11;
  constexpr size_t STATUS_FLAGS = 15;
}

// Packet Type 0x38 - Operation Control (Response structure)
struct ControlResponse
{
  uint8_t header[3];           // 0-2: direction, address, type
  uint8_t power_status;        // 3: 0=off, 1=on
  uint8_t operating_mode;      // 4: see OperatingMode
  uint8_t cooling_setpoint;    // 5: target temp for cooling
  uint8_t unknown_6;           // 6: set to AUX_CHANGED_FLAG on mode change
  uint8_t cooling_fan_speed;   // 7: fan speed + flags
  uint8_t unknown_8;           // 8
  uint8_t heating_setpoint;    // 9: target temp for heating
  uint8_t unknown_10;          // 10
  uint8_t heating_fan_speed;   // 11: fan speed + flags
  uint8_t unknown_12;          // 12: copied from request
  uint8_t unknown_13;          // 13
  uint8_t unknown_14;          // 14
  uint8_t unknown_15;          // 15
  uint8_t status_flags;        // 16: 0x20 when power on
  uint8_t unknown_17;          // 17
  uint8_t unknown_18;          // 18
  uint8_t unknown_19;          // 19
  uint8_t crc;                 // 20: CRC byte
};

namespace StatusFlags
{
  constexpr uint8_t POWER_ON = 0x20;
}

// =============================================================================
// Helper Functions
// =============================================================================

// Convert fixed-point temperature (integer + fraction/256) to float
inline float fixed_point_to_float(uint8_t integer, uint8_t fraction)
{
  return static_cast<float>(integer) + (static_cast<float>(fraction) / 256.0f);
}

constexpr size_t HEADER_LENGTH = 3;   // direction, address, type
constexpr size_t CRC_LENGTH = 1;

// CRC over a packet's bytes: reflected polynomial 0xD9, initial value 0
inline uint8_t calculate_crc(const uint8_t *data, size_t length)
{
  uint8_t crc = 0;
  for (size_t i = 0; i < length; i++)
  {
    crc ^= data[i];
    for (int bit = 0; bit < 8; bit++)
    {
      crc = (crc & 0x01) ? ((crc >> 1) ^ 0xD9) : (crc >> 1);
    }
  }
  return crc;
}

// True if the last byte of a whole packet is the CRC of the bytes before it
inline bool crc_ok(const uint8_t *pkt, size_t length)
{
  if (length < HEADER_LENGTH + CRC_LENGTH)
    return false;
  return calculate_crc(pkt, length - 1) == pkt[length - 1];
}

// Payload bytes in a whole packet of the given length
inline size_t payload_length(size_t packet_length)
{
  if (packet_length < HEADER_LENGTH + CRC_LENGTH)
    return 0;
  return packet_length - HEADER_LENGTH - CRC_LENGTH;
}

// Shortest request to the auxiliary controller that its handler can read
inline size_t min_request_length(uint8_t packet_type)
{
  size_t payload = 0;
  switch (packet_type)
  {
  case PacketType::OPERATION_CONTROL:
    payload = ControlRequest::STATUS_FLAGS + 1;
    break;
  case PacketType::COUNTER_ALARM:
    payload = CounterAlarm::FILTER_STATUS + 1;
    break;
  default:
    break;
  }
  return HEADER_LENGTH + payload + CRC_LENGTH;
}

inline bool is_packet(const uint8_t *pkt, uint8_t direction, uint8_t address, uint8_t type)
{
  return pkt[0] == direction && pkt[1] == address && pkt[2] == type;
}

// The decoders below take a whole packet (header, payload, CRC) and its
// length. They return false if the packet is another type or too short.

// Packet 0x11 request: indoor temperature
inline bool decode_indoor_temperature(const uint8_t *pkt, size_t length, float *out)
{
  if (!is_packet(pkt, Direction::REQUEST, Address::MAIN_CONTROLLER, PacketType::TEMPERATURES))
    return false;
  if (length < TemperaturePacket::INDOOR_TEMP_OFFSET + 2 + CRC_LENGTH)
    return false;
  *out = fixed_point_to_float(pkt[TemperaturePacket::INDOOR_TEMP_OFFSET],
                              pkt[TemperaturePacket::INDOOR_TEMP_OFFSET + 1]);
  return true;
}

// Packet 0x11 response: outdoor intake and coolant temperatures
struct UnitTemperatures
{
  float outdoor_intake;
  float coolant;
};

inline bool decode_unit_temperatures(const uint8_t *pkt, size_t length, UnitTemperatures *out)
{
  if (!is_packet(pkt, Direction::RESPONSE, Address::MAIN_CONTROLLER, PacketType::TEMPERATURES))
    return false;
  if (length < TemperaturePacket::COOLANT_TEMP_OFFSET + 2 + CRC_LENGTH)
    return false;
  out->outdoor_intake = fixed_point_to_float(pkt[TemperaturePacket::OUTDOOR_INTAKE_TEMP_OFFSET],
                                             pkt[TemperaturePacket::OUTDOOR_INTAKE_TEMP_OFFSET + 1]);
  out->coolant = fixed_point_to_float(pkt[TemperaturePacket::COOLANT_TEMP_OFFSET],
                                      pkt[TemperaturePacket::COOLANT_TEMP_OFFSET + 1]);
  return true;
}

// Temperature change threshold for publishing state updates
constexpr float TEMP_PUBLISH_THRESHOLD = 0.08f;

// Default target temperature
constexpr uint8_t DEFAULT_TARGET_TEMPERATURE = 25;

// Temperature limits
constexpr float MIN_TEMPERATURE = 18.0f;
constexpr float MAX_TEMPERATURE = 28.0f;
constexpr float TEMPERATURE_STEP = 1.0f;

} // namespace daikin_ducted
} // namespace esphome
