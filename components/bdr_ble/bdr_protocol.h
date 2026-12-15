#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace esphome::bdr_ble {

inline constexpr const char *TAG = "bdr_ble";

// Default GATT Attribute Handles on EHC-08 (resolved dynamically by UUID on connect)
inline constexpr uint16_t HANDLE_DIRECT_TX = 18;       // 496b1b03 (Write)
inline constexpr uint16_t HANDLE_DIRECT_RX = 20;       // ab9af948 (Notify)
inline constexpr uint16_t HANDLE_DIRECT_RX_CCCD = 21;
inline constexpr uint16_t HANDLE_SVC2_CH1 = 23;        // cff32957 (Notify)
inline constexpr uint16_t HANDLE_SVC2_CH1_CCCD = 24;
inline constexpr uint16_t HANDLE_SVC2_CH2 = 27;        // 5b5dcf8d (Notify)
inline constexpr uint16_t HANDLE_SVC2_CH2_CCCD = 28;
inline constexpr uint16_t HANDLE_SVC3_TRIG = 31;       // 94e54dc4 (Write 0 bytes)
inline constexpr uint16_t HANDLE_SVC3_CHAL = 33;       // 69092300 (Notify 8 bytes)
inline constexpr uint16_t HANDLE_SVC3_CHAL_CCCD = 34;
inline constexpr uint16_t HANDLE_SVC3_RESP = 36;       // f1ca5aeb (Write 9 bytes)
inline constexpr uint16_t HANDLE_SVC3_ACK = 38;        // e2c47825 (Notify 1 byte)
inline constexpr uint16_t HANDLE_SVC3_ACK_CCCD = 39;

// 128-bit Characteristic UUIDs for dynamic GATT handle discovery (EHC-08, EHC-16, CU-*, GTW-22, GTW-IoT)
inline constexpr const char *UUID_DIRECT_TX = "496b1b03-cebc-4d59-9c32-14ea88c266f9";
inline constexpr const char *UUID_DIRECT_RX = "ab9af948-fb86-492d-820d-bdea2dcb7ecf";
inline constexpr const char *UUID_SVC2_CH1 = "cff32957-5279-4075-bf3d-8e583d418c0d";
inline constexpr const char *UUID_SVC2_CH2 = "5b5dcf8d-57f0-455e-b88e-e8e080031032";
inline constexpr const char *UUID_SVC3_TRIG = "94e54dc4-f69a-4c0c-8a6f-cc8f3135c665";
inline constexpr const char *UUID_SVC3_CHAL = "69092300-a182-4fea-803b-24ada406da8a";
inline constexpr const char *UUID_SVC3_RESP = "f1ca5aeb-02cd-44a8-972b-44b6e7250d0b";
inline constexpr const char *UUID_SVC3_ACK = "e2c47825-6dff-4d79-b74a-5bdc4f4661cf";

// DirectChannel & CAN-IP / RUB v2.01 protocol constants
inline constexpr uint8_t DIRECT_CHANNEL_CAN = 0x01;
inline constexpr uint8_t SEGMENT_FINAL = 0xFF;
inline constexpr size_t DIRECT_TX_MAX_CHUNK_DATA = 19;  // 1B seq + 19B payload = 20B BLE packet
inline constexpr size_t GET_LIST_PROTOCOL_MAX_ITEMS = 100;
inline constexpr size_t GET_LIST_PROTOCOL_MAX_RESPONSE_BYTES = 1518;
inline constexpr size_t GET_LIST_DEFAULT_MAX_ITEMS = 16;
inline constexpr size_t GET_LIST_MIN_RESPONSE_BYTES = 240;

inline constexpr uint8_t MSG_TYPE_SDO = 0x00;
inline constexpr uint8_t MSG_TYPE_RUB_AUTH = 0x02;

inline constexpr uint8_t FUNC_READ_REQ = 0x00;
inline constexpr uint8_t FUNC_READ_POS_ACK = 0x01;
inline constexpr uint8_t FUNC_READ_NEG_ACK = 0x02;
inline constexpr uint8_t FUNC_WRITE_UNCONFIRMED_REQ = 0x03;
inline constexpr uint8_t FUNC_WRITE_CONFIRMED_REQ = 0x04;
inline constexpr uint8_t FUNC_WRITE_POS_ACK = 0x05;
inline constexpr uint8_t FUNC_WRITE_NEG_ACK = 0x06;
inline constexpr uint8_t FUNC_GET_LIST_REQ = 0x08;
inline constexpr uint8_t FUNC_GET_LIST_RESP = 0x09;

inline constexpr uint8_t RUB_FUNC_CHALLENGE_REQ = 0x00;
inline constexpr uint8_t RUB_FUNC_CHALLENGE_RESP = 0x01;
inline constexpr uint8_t RUB_FUNC_AUTH_REQ = 0x02;
inline constexpr uint8_t RUB_FUNC_AUTH_ACK = 0x03;

// CANopen NMT node count (0x1F85:00) & per-node hardware type (0x2001:02 parApDeviceInfoType)
inline constexpr uint16_t INDEX_CAN_VENDOR_ID = 0x1F85;
inline constexpr uint16_t INDEX_DEVICE_INFO = 0x2001;
inline constexpr uint8_t SUBINDEX_DEVICE_INFO_TYPE = 0x02;
inline constexpr uint8_t MAX_CAN_NODE_PROBE = 16;

// Dynamic appliance menu descriptor table (0x502B:01..15) and structure version negotiation (0x502C -> 0x502D)
inline constexpr uint16_t INDEX_AP_MENU_DESCRIPTOR = 0x502B;
inline constexpr uint16_t INDEX_AP_MENU_SUPPORTED_STRUCT = 0x502C;
inline constexpr uint16_t INDEX_AP_MENU_USED_STRUCT = 0x502D;
inline constexpr uint8_t MENU_STRUCTURE_V2 = 0x02;
inline constexpr uint8_t SNAPSHOT_MAX_SUB_INDEX = 15;

/// Returns true if 0x502B SubIndex (1..15) is accessible at the given auth_level (1..5).
inline constexpr bool is_snapshot_subindex_for_auth_level(uint8_t sub_index,
                                                          uint8_t auth_level) {
  if (sub_index < 1 || sub_index > SNAPSHOT_MAX_SUB_INDEX) {
    return false;
  }
  uint8_t req_level = static_cast<uint8_t>(((sub_index - 1) % 5) + 1);
  return req_level <= auth_level;
}

// Timeouts aligned with boiler's CAN SDO / GetList round-trip
inline constexpr uint32_t HANDSHAKE_TIMEOUT_MS = 3000;
inline constexpr uint32_t REQUEST_TIMEOUT_MS = 4000;
inline constexpr uint32_t SNAPSHOT_DESCRIPTOR_TIMEOUT_MS = 12000;
inline constexpr uint8_t SNAPSHOT_MAX_RETRIES = 2;
inline constexpr uint32_t POST_TIMEOUT_COOLDOWN_MS = 500;
inline constexpr uint32_t AUTH_COOLDOWN_MS = 30000;
inline constexpr uint32_t PAIRING_TIMEOUT_MS = 30000;
inline constexpr uint32_t CLOSE_TIMEOUT_MS = 5000;
inline constexpr uint32_t RX_WATCHDOG_MIN_MS = 180000;
inline constexpr uint32_t DISCONNECT_STALE_TIMEOUT_MS = 90000;
inline constexpr uint32_t PAIRING_BACKOFF_SECONDS[4] = {90, 180, 300, 600};
inline constexpr uint32_t MIN_TX_INTERVAL_MS = 60;
inline constexpr uint32_t POLL_COALESCE_LEAD_MS = 1000;
inline constexpr size_t MAX_WRITE_QUEUE_SIZE = 16;
inline constexpr uint8_t MAX_CONSECUTIVE_TIMEOUTS = 10;
inline constexpr uint8_t MAX_CONSECUTIVE_UNSUPPORTED = 3;
inline constexpr uint8_t MAX_CONSECUTIVE_UNSUPPORTED_DISCOVERED = 10;
inline constexpr uint8_t KNOWN_DATAPOINT_ABORT_LOG_INTERVAL = 30;
inline constexpr uint8_t MAX_TX_STALLS = 3;
inline constexpr uint8_t MAX_ACCESS_DENIED_REAUTHS = 2;

/// Hub configuration holding CAN node addressing, BLE passkey, batching, and access levels.
struct HubConfig {
  uint8_t default_node_id{0x01};  ///< Default CANopen Node ID (0x01 = main Control Unit)
  uint8_t auth_level{1};          ///< Requested RUB/Service 3 session level (1..4); default: 1 (End User)
  uint8_t max_write_level{1};     ///< Maximum datapoint level permitted for writes (0 = read-only, 1 = End User)
  uint8_t batch_size{0};          ///< 0 = auto based on configured datapoint count; 1..100 = manual
  uint32_t pin{0};                ///< 6-digit BLE Passkey PIN
  bool has_pin{false};            ///< True when BLE Passkey bonding is enabled (false for PIN-less GTW-IoT)

  void set_default_node_id(uint8_t node_id) { this->default_node_id = node_id; }
  uint8_t get_default_node_id() const { return this->default_node_id; }
  void set_auth_level(uint8_t level) { this->auth_level = level; }
  uint8_t get_auth_level() const { return this->auth_level; }
  void set_max_write_level(uint8_t level) { this->max_write_level = level; }
  uint8_t get_max_write_level() const { return this->max_write_level; }
  void set_batch_size(uint8_t size) { this->batch_size = size; }
  uint8_t get_batch_size() const { return this->batch_size; }
  void set_pin(uint32_t passkey) {
    this->pin = passkey;
    this->has_pin = true;
  }
  uint32_t get_pin() const { return this->pin; }
  bool get_has_pin() const { return this->has_pin; }
};

/// Compute the effective RUB authorization level granted by the appliance.
inline constexpr uint8_t effective_rub_auth_level(uint8_t configured_level,
                                                  uint8_t granted_level) {
  return (granted_level > 0 && granted_level < configured_level)
             ? granted_level
             : configured_level;
}

/// Returns true if writing a datapoint is permitted under the active HubConfig.
/// Fail-closed: when `effective_auth_level > max_write_level`, only datapoints
/// explicitly confirmed in 0x502B at `1..max_write_level` may be written.
inline constexpr bool is_write_level_allowed(uint8_t discovered_level,
                                             uint8_t effective_auth_level,
                                             uint8_t max_write_level) {
  if (max_write_level == 0) {
    return false;
  }
  if (discovered_level > 0) {
    return discovered_level <= max_write_level;
  }
  return effective_auth_level <= max_write_level;
}

/// Returns true if a datapoint is known to exist and be accessible on the appliance
/// (either previously read successfully or advertised in 0x502B at <= auth_level).
inline constexpr bool is_known_supported_datapoint(bool ever_succeeded,
                                                   uint8_t discovered_level,
                                                   uint8_t auth_level) {
  return ever_succeeded ||
         (discovered_level > 0 && discovered_level <= auth_level);
}

/// Return true if a 0x06010000 (Unsupported Access) abort should trigger a
/// mid-session RUB v2.01 re-authentication rather than falling back.
inline constexpr bool should_reauth_on_access_denied(
    bool ever_succeeded, uint8_t discovered_level, uint8_t configured_level,
    uint8_t granted_level, bool dp_reauth_already_tried,
    uint8_t sweep_reauth_count) {
  const uint8_t eff_level =
      effective_rub_auth_level(configured_level, granted_level);
  return is_known_supported_datapoint(ever_succeeded, discovered_level,
                                      eff_level) &&
         !dp_reauth_already_tried &&
         (sweep_reauth_count < MAX_ACCESS_DENIED_REAUTHS);
}

/// Return true if a GetListResponse (0x09) payload matches the active GetListRequest,
/// accepting full and partial responses (0 < count <= expected_count) whose first item
/// matches the first requested datapoint.
inline constexpr bool is_matching_get_list_response(
    bool is_get_list_req, uint8_t expected_count, uint8_t expected_node,
    uint16_t expected_index, uint8_t expected_sub, const uint8_t *payload,
    size_t len) {
  if (!is_get_list_req || payload == nullptr || len < 15) {
    return false;
  }
  uint8_t count = payload[6];
  if (count == 0 || count > expected_count) {
    return false;
  }
  uint8_t first_node = payload[8];
  uint16_t first_idx =
      (static_cast<uint16_t>(payload[9]) << 8) | payload[10];
  uint8_t first_sub = payload[11];
  return first_node == expected_node && first_idx == expected_index &&
         first_sub == expected_sub;
}

/// Return true if a 0x502B descriptor carries valid min/max limits.
/// Limits are absent on signed parameters only when BOTH min and max equal 0xFFFFFFFF
/// (allowing signed -1 = 0xFFFFFFFF on either end of a signed range).
inline constexpr bool has_descriptor_limits(uint32_t raw_min, uint32_t raw_max,
                                            bool is_signed) {
  if (is_signed) {
    return !(raw_min == 0xFFFFFFFFUL && raw_max == 0xFFFFFFFFUL);
  }
  return raw_min != 0xFFFFFFFFUL && raw_max != 0xFFFFFFFFUL;
}

/// Compute the dynamic RX liveness watchdog timeout (ms) from the shortest active poll interval.
/// Returns 0 when no supported datapoints are configured (e.g. discovery-only configs).
inline constexpr uint32_t compute_rx_watchdog_ms(uint32_t min_poll_interval_ms) {
  if (min_poll_interval_ms == 0) {
    return 0;
  }
  uint32_t scaled = (min_poll_interval_ms > 900000UL)
                        ? 3630000UL
                        : (min_poll_interval_ms * 4UL + 30000UL);
  return (scaled < RX_WATCHDOG_MIN_MS) ? RX_WATCHDOG_MIN_MS : scaled;
}

/// Automatically select a safe BLE GetList batch size (16..64) based on the
/// total number of configured datapoints across all poll groups.
inline constexpr uint8_t compute_auto_batch_size(size_t total_items) {
  if (total_items <= 24) {
    return 16;
  }
  if (total_items <= 64) {
    return 32;
  }
  if (total_items <= 128) {
    return 48;
  }
  return 64;
}

/// Compute the maximum early-coalescing lead window (ms) for a poll group:
/// up to 10% of the group's interval, capped at POLL_COALESCE_LEAD_MS (1000 ms).
inline constexpr uint32_t compute_coalesce_lead_ms(uint32_t interval_ms) {
  uint32_t tenth = interval_ms / 10UL;
  return (tenth < POLL_COALESCE_LEAD_MS) ? tenth : POLL_COALESCE_LEAD_MS;
}

/// Return true if a poll group is strictly due at `now_ms` (wraparound-safe).
inline constexpr bool is_poll_group_due(uint32_t last_anchor_ms,
                                        uint32_t interval_ms,
                                        uint32_t now_ms) {
  if (last_anchor_ms == 0) {
    return true;
  }
  int32_t elapsed = static_cast<int32_t>(now_ms - last_anchor_ms);
  return elapsed >= 0 && static_cast<uint32_t>(elapsed) >= interval_ms;
}

/// Return true if a poll group should coalesce into an active sweep starting at `now_ms`
/// (either already due, or within its early-coalescing lead window).
inline constexpr bool is_poll_group_coalesceable(uint32_t last_anchor_ms,
                                                 uint32_t interval_ms,
                                                 uint32_t now_ms) {
  if (last_anchor_ms == 0) {
    return true;
  }
  uint32_t lead = compute_coalesce_lead_ms(interval_ms);
  uint32_t threshold = (interval_ms > lead) ? (interval_ms - lead) : 0;
  int32_t elapsed = static_cast<int32_t>(now_ms - last_anchor_ms);
  return elapsed >= 0 && static_cast<uint32_t>(elapsed) >= threshold;
}

/// Advance a poll group's cycle anchor on a drift-free phase-locked grid so
/// harmonic intervals (e.g. 10s, 30s, 60s) stay aligned across sweeps.
inline constexpr uint32_t advance_poll_cycle_anchor(uint32_t last_anchor_ms,
                                                    uint32_t interval_ms,
                                                    uint32_t now_ms) {
  uint32_t fallback = (now_ms == 0) ? 1UL : now_ms;
  if (last_anchor_ms == 0 || interval_ms == 0) {
    return fallback;
  }
  int32_t elapsed = static_cast<int32_t>(now_ms - last_anchor_ms);
  if (elapsed >= 0 && interval_ms <= 0x7FFFFFFFUL / 2UL &&
      static_cast<uint32_t>(elapsed) < interval_ms * 2UL) {
    uint32_t next = last_anchor_ms + interval_ms;
    return (next == 0) ? 1UL : next;
  }
  return fallback;
}

/// Scale the estimated GetListResponse byte budget with batch size (15 B/item,
/// clamped to [GET_LIST_MIN_RESPONSE_BYTES, GET_LIST_PROTOCOL_MAX_RESPONSE_BYTES]).
inline constexpr size_t compute_get_list_response_budget(uint8_t batch_size) {
  size_t scaled = static_cast<size_t>(batch_size) * 15U;
  if (scaled < GET_LIST_MIN_RESPONSE_BYTES) {
    return GET_LIST_MIN_RESPONSE_BYTES;
  }
  if (scaled > GET_LIST_PROTOCOL_MAX_RESPONSE_BYTES) {
    return GET_LIST_PROTOCOL_MAX_RESPONSE_BYTES;
  }
  return scaled;
}

/// Compute the timeout (ms) for an active GetListRequest of `item_count` items.
/// Keeps the canonical 4 s timeout up to 32 items and adds 60 ms per extra item
/// so large batches (48..100 items) have headroom on slower multi-node CAN buses.
inline constexpr uint32_t compute_get_list_timeout_ms(uint8_t item_count) {
  if (item_count <= 32) {
    return REQUEST_TIMEOUT_MS;
  }
  return REQUEST_TIMEOUT_MS +
         static_cast<uint32_t>(item_count - 32) * 60UL;
}

/// Compute the timeout (ms) for an active request during STATE_READING_SNAPSHOT.
/// Large 0x502B descriptor blocks (e.g. >300 datapoints on EHC-07) can take >4 s
/// on the appliance CAN bus before the first BLE fragment arrives, whereas node
/// probes (0x1F85, 0x2001:02, 0x502C/0x502D) keep the fast 4 s timeout.
inline constexpr uint32_t compute_snapshot_request_timeout_ms(uint16_t index) {
  return (index == INDEX_AP_MENU_DESCRIPTOR) ? SNAPSHOT_DESCRIPTOR_TIMEOUT_MS
                                             : REQUEST_TIMEOUT_MS;
}

// Standard CANopen SDO Abort codes
inline constexpr uint32_t SDO_ABORT_TOGGLE_BIT = 0x05030000UL;
inline constexpr uint32_t SDO_ABORT_TIMEOUT = 0x05040000UL;
inline constexpr uint32_t SDO_ABORT_INVALID_CS = 0x05040001UL;
inline constexpr uint32_t SDO_ABORT_UNSUPPORTED_ACCESS = 0x06010000UL;
inline constexpr uint32_t SDO_ABORT_WRITE_ONLY = 0x06010001UL;
inline constexpr uint32_t SDO_ABORT_READ_ONLY = 0x06010002UL;
inline constexpr uint32_t SDO_ABORT_OBJECT_NOT_EXIST = 0x06020000UL;
inline constexpr uint32_t SDO_ABORT_PDO_MAP = 0x06040041UL;
inline constexpr uint32_t SDO_ABORT_PARAM_INCOMPATIBLE = 0x06040043UL;
inline constexpr uint32_t SDO_ABORT_INTERNAL_INCOMPATIBLE = 0x06040047UL;
inline constexpr uint32_t SDO_ABORT_HARDWARE_ERROR = 0x06060000UL;
inline constexpr uint32_t SDO_ABORT_TYPE_MISMATCH = 0x06070010UL;
inline constexpr uint32_t SDO_ABORT_TYPE_LEN_HIGH = 0x06070012UL;
inline constexpr uint32_t SDO_ABORT_TYPE_LEN_LOW = 0x06070013UL;
inline constexpr uint32_t SDO_ABORT_SUBINDEX_NOT_EXIST = 0x06090011UL;
inline constexpr uint32_t SDO_ABORT_VALUE_RANGE = 0x06090030UL;
inline constexpr uint32_t SDO_ABORT_VALUE_HIGH = 0x06090031UL;
inline constexpr uint32_t SDO_ABORT_VALUE_LOW = 0x06090032UL;
inline constexpr uint32_t SDO_ABORT_GENERAL_ERROR = 0x08000000UL;
inline constexpr uint32_t SDO_ABORT_TRANSFER_FAILED = 0x08000020UL;
inline constexpr uint32_t SDO_ABORT_LOCAL_CONTROL = 0x08000021UL;
inline constexpr uint32_t SDO_ABORT_DEVICE_STATE = 0x08000022UL;
inline constexpr uint32_t SDO_ABORT_NO_DATA = 0x08000024UL;

/// Return the Auto-Skip consecutive-abort strike limit for a datapoint:
///   1  -> write-only object (0x06010001): disable read polling immediately (writes remain enabled)
///   0  -> previously succeeded datapoint: never auto-skip (keep polling across transient outages)
///   10 -> advertised in 0x502B at <= auth_level, never succeeded yet: generous bounded retries
///   3  -> unknown datapoint (not in 0x502B at <= auth_level, never succeeded)
inline constexpr uint8_t compute_unsupported_strike_limit(
    bool ever_succeeded, uint8_t discovered_level, uint8_t auth_level,
    uint32_t abort_code) {
  if (abort_code == SDO_ABORT_WRITE_ONLY) {
    return 1;
  }
  if (ever_succeeded) {
    return 0;
  }
  if (discovered_level > 0 && discovered_level <= auth_level) {
    return MAX_CONSECUTIVE_UNSUPPORTED_DISCOVERED;
  }
  return MAX_CONSECUTIVE_UNSUPPORTED;
}

/// Advance a saturating abort strike counter (0..255) and a separate cadence phase
/// (0..KNOWN_DATAPOINT_ABORT_LOG_INTERVAL-1) for a previously succeeded datapoint.
/// Returns true when a WARN log should be emitted (on the 1st abort and every
/// KNOWN_DATAPOINT_ABORT_LOG_INTERVAL aborts thereafter, continuing accurately even
/// after `strike_count` saturates at 255).
inline constexpr bool advance_known_datapoint_abort_warn(
    uint8_t &strike_count, uint8_t &warn_phase) {
  const bool is_first = (strike_count == 0);
  if (strike_count < 255) {
    strike_count++;
  }
  warn_phase = static_cast<uint8_t>(
      (static_cast<uint16_t>(warn_phase) + 1U) %
      KNOWN_DATAPOINT_ABORT_LOG_INTERVAL);
  return is_first || warn_phase == 0;
}

enum class SdoAbortCategory : uint8_t {
  PERMANENT_UNSUPPORTED = 0,
  AUTH_OR_ACCESS_DENIED = 1,
  GET_LIST_INCOMPATIBLE = 2,
  TRANSIENT_ERROR = 3,
};

enum BdrDataType : uint8_t {
  BDR_TYPE_U8 = 0,
  BDR_TYPE_I8 = 1,
  BDR_TYPE_U16 = 2,
  BDR_TYPE_I16 = 3,
  BDR_TYPE_U32 = 4,
  BDR_TYPE_I32 = 5,
  BDR_TYPE_ENUM = 6,
  BDR_TYPE_VISIBLE_STRING = 7,
  BDR_TYPE_OCTET_STRING = 8,
  BDR_TYPE_TIME_OF_DAY = 9,
  BDR_TYPE_TIME_PROGRAM = 10,
};

inline constexpr size_t TIME_PROGRAM_PAYLOAD_LEN = 19;
inline constexpr uint8_t TIME_PROGRAM_MAX_SWITCHES = 6;
inline constexpr uint16_t TIME_PROGRAM_MIN_TEMP_TENTHS = 100;  // 10.0 °C
inline constexpr uint16_t TIME_PROGRAM_MAX_TEMP_TENTHS = 750;  // 75.0 °C

/// Flash-backed (.rodata) enum option entry emitted at compile time by obd.py / schema_helpers.py.
struct EnumEntry {
  uint16_t value;
  const char *label;
};

/// Look up an enum label in a Flash-backed EnumEntry table.
const char *lookup_enum_label(const EnumEntry *table, size_t len,
                              int32_t raw_val);

/// Return true if an EnumEntry table represents a strict boolean {0, 1} enum
/// (contains both 0 and 1, and no other values).
bool is_boolean_enum_table(const EnumEntry *table, size_t len);

/// Reflected CRC-16 (poly 0xA001, init 0xFFFF) used by BDR DirectChannel frames.
uint16_t crc16_ccitt(const uint8_t *data, size_t len);

/// 32-round TEA block cipher used for Service 3 and RUB v2.01 challenge-response.
void tea_encrypt(uint8_t auth_level, uint32_t id1, uint32_t id2,
                 uint32_t &out_v0, uint32_t &out_v1);

/// Wrap a raw CAN-IP / RUB payload in a DirectChannel frame (0x01 prefix + big-endian CRC16).
std::vector<uint8_t> wrap_direct_channel_frame(const uint8_t *payload, size_t len);

/// Wrap a raw CAN-IP / RUB payload into a caller-provided buffer (avoids heap reallocation).
void wrap_direct_channel_frame_into(const uint8_t *payload, size_t len,
                                    std::vector<uint8_t> &out_frame);

/// Decode a Little-Endian numeric or enum datapoint payload into a scaled float and raw enum integer.
/// Validates exact byte length and standard BDR invalid/unplugged sentinels.
/// When `out_is_sentinel` is non-null, sets it to true iff the payload had a valid wire length
/// and matched the type's BDR invalid/unplugged sentinel (e.g. 0x8000 for I16, 0xFFFF for U16).
/// 0x502B min/max bounds are enforced only on writable UI limits / writes, never to drop read values.
bool decode_numeric_datapoint(BdrDataType data_type, float scale,
                              const uint8_t *data, size_t data_len,
                              float &out_numeric, int32_t &out_raw_enum,
                              uint8_t expected_len = 0,
                              bool *out_is_sentinel = nullptr);

/// Encode a scaled float value into Little-Endian wire bytes according to BdrDataType.
bool encode_numeric_datapoint(BdrDataType data_type, float scale, float value,
                              std::vector<uint8_t> &out_bytes,
                              uint8_t wire_size = 0);

/// Encode an enum integer value into 1-byte or 2-byte Little-Endian wire bytes.
bool encode_enum_datapoint(int32_t raw_value, uint8_t wire_size,
                           std::vector<uint8_t> &out_bytes);

/// Decode a VisibleString payload into a validated printable UTF-8 string.
/// Returns false if the payload contains invalid UTF-8 / control characters or a 4-byte error word.
bool decode_visible_string(const uint8_t *data, size_t data_len,
                           uint8_t expected_max_len, std::string &out_str);

/// Return the maximum byte length <= max_bytes of `s` that ends on a valid UTF-8 codepoint boundary.
/// Returns 0 if `s` is empty or contains any control character (< 0x20 or 0x7F) or invalid UTF-8 sequence.
size_t utf8_safe_truncate_len(const std::string &s, size_t max_bytes);

/// Structured representation of a CANopen CiA 301 TIME_OF_DAY payload.
struct BdrDateTime {
  uint16_t year{0};
  uint8_t month{0};
  uint8_t day{0};
  uint8_t hour{0};
  uint8_t minute{0};
  uint8_t second{0};
  bool has_date{false};
  bool is_unset{false};
};

/// Decode a CANopen CiA 301 TIME_OF_DAY (6 bytes: uint32_t ms_since_midnight + uint16_t days_since_1984)
/// or 2-byte [hour, minute] payload into structured fields.
bool decode_time_of_day_parts(const uint8_t *data, size_t data_len,
                              BdrDateTime &out_dt);

/// Decode a CANopen CiA 301 TIME_OF_DAY (6 bytes: uint32_t ms_since_midnight + uint16_t days_since_1984)
/// or 2-byte [hour, minute] payload into an ISO/time string (or "Not set" when all 6 bytes are zero).
bool decode_time_of_day(const uint8_t *data, size_t data_len,
                        std::string &out_str);

/// Encode a calendar date and time (1984-01-01 through 2163-06-05) into a 6-byte
/// Little-Endian CANopen CiA 301 TIME_OF_DAY payload.
bool encode_time_of_day(uint16_t year, uint8_t month, uint8_t day,
                        uint8_t hour, uint8_t minute, uint8_t second,
                        std::vector<uint8_t> &out_bytes);

/// Single switchpoint entry inside a 19-byte BDR daily TimeProgram schedule.
struct BdrTimeProgramSwitch {
  uint8_t hour{0};
  uint8_t minute{0};
  uint8_t activity{0};      // 4-bit raw switchActivity index (0..15)
  uint16_t temp_tenths{0};  // Temperature in 0.1 °C units (0 when unset/unused)
};

/// Structured representation of a 19-byte BDR daily TimeProgram payload.
struct BdrTimeProgram {
  uint8_t count{0};  // 0..6 active switchpoints
  BdrTimeProgramSwitch switches[TIME_PROGRAM_MAX_SWITCHES]{};
};

/// Decode a 19-byte BDR TimeProgram schedule payload into structured switchpoints.
/// Layout: byte[0] = nrOfSwitchesDefined (0..6), followed by 6 × 3-byte entries:
///   bits 0..11 (LE uint16): temperature in 0.1 °C
///   bits 12..15: raw 4-bit switchActivity index (0..15)
///   byte[+2]: time since midnight in 10-minute increments (0..144)
bool decode_time_program_parts(const uint8_t *data, size_t data_len,
                               BdrTimeProgram &out_prog);

/// Decode a 19-byte BDR TimeProgram schedule payload into a compact, locale-independent string
/// ("06:00 0 50, 07:00 1 55", "06:00 1, 22:00 0" when temp=0, or "Empty").
bool decode_time_program(const uint8_t *data, size_t data_len,
                         std::string &out_str);

/// Parse a compact TimeProgram string ("HH:MM <act> [<temp>], ..." or "Empty") into
/// chronologically sorted switchpoints.
/// Enforces 0..6 switches, 10-minute increments (00:00..24:00), no duplicate timestamps,
/// activity 0..15, and explicit temperatures strictly in [10.0, 75.0] °C.
bool parse_time_program(const std::string &str, BdrTimeProgram &out_prog,
                        bool out_has_temp[TIME_PROGRAM_MAX_SWITCHES]);

/// Read-modify-write encoder for a 19-byte BDR TimeProgram payload.
/// Starts from `prev_raw` (must be 19 bytes from a prior boiler read), updates byte[0]
/// (`nrOfSwitchesDefined`) and active switch slots `0..parsed.count-1`, preserves
/// omitted switchpoint temperatures from `prev_raw` (matching `(time, activity)`, then
/// `activity`, else 0), and leaves unused trailing bytes intact.
bool encode_time_program(const uint8_t *prev_raw, size_t prev_raw_len,
                         const BdrTimeProgram &parsed,
                         const bool has_explicit_temp[TIME_PROGRAM_MAX_SWITCHES],
                         std::vector<uint8_t> &out_bytes);

/// Classify a 32-bit CANopen SDO abort code into permanent, auth/access, GetList-incompatible, or transient.
SdoAbortCategory classify_sdo_abort(uint32_t abort_code);

/// Return human-readable description for ESP-IDF BLE SMP authentication failure reason (0x4D + SMP code).
const char *ble_auth_fail_reason_str(uint8_t reason);

/// Return true if BLE auth failure is a transient timeout/busy error where stored bond key is still valid.
bool is_transient_ble_auth_failure(uint8_t reason);

/// Return human-readable description for a 32-bit CANopen SDO abort code.
const char *sdo_abort_code_str(uint32_t abort_code);

}  // namespace esphome::bdr_ble
