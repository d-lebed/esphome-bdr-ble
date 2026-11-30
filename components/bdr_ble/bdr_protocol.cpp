#include "bdr_protocol.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace esphome::bdr_ble {

uint16_t crc16_ccitt(const uint8_t *data, size_t len) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (int b = 0; b < 8; b++) {
      if (crc & 1) {
        crc = static_cast<uint16_t>((crc >> 1) ^ 0xA001);
      } else {
        crc = static_cast<uint16_t>(crc >> 1);
      }
    }
  }
  return crc;
}

void tea_encrypt(uint8_t auth_level, uint32_t id1, uint32_t id2,
                 uint32_t &out_v0, uint32_t &out_v1) {
  uint32_t v0 = auth_level;
  uint32_t v1 = auth_level;
  const uint32_t k0 = 0x15EFA43Fu;
  const uint32_t k1 = id1;
  const uint32_t k2 = id2;
  const uint32_t k3 = auth_level;
  const uint32_t delta = 0x9E3779B9u;
  uint32_t sum = 0;

  for (int i = 0; i < 32; i++) {
    sum += delta;
    v0 += (((v1 << 4) + k0) ^ (v1 + sum)) ^ ((v1 >> 5) + k1);
    v1 += (((v0 << 4) + k2) ^ (v0 + sum)) ^ ((v0 >> 5) + k3);
  }
  out_v0 = v0;
  out_v1 = v1;
}

void wrap_direct_channel_frame_into(const uint8_t *payload, size_t len,
                                    std::vector<uint8_t> &out_frame) {
  out_frame.resize(len + 3);
  out_frame[0] = DIRECT_CHANNEL_CAN;
  if (len > 0 && payload != nullptr) {
    std::memcpy(&out_frame[1], payload, len);
  }
  uint16_t crc = crc16_ccitt(out_frame.data(), len + 1);
  out_frame[1 + len] = static_cast<uint8_t>((crc >> 8) & 0xFF);
  out_frame[2 + len] = static_cast<uint8_t>(crc & 0xFF);
}

std::vector<uint8_t> wrap_direct_channel_frame(const uint8_t *payload,
                                               size_t len) {
  std::vector<uint8_t> frame;
  wrap_direct_channel_frame_into(payload, len, frame);
  return frame;
}

namespace {

bool check_unsigned_bounds(uint32_t val, bool has_bounds, uint32_t raw_min,
                           uint32_t raw_max) {
  if (!has_bounds || raw_min == 0xFFFFFFFFUL || raw_max == 0xFFFFFFFFUL ||
      raw_min > raw_max) {
    return true;
  }
  return val >= raw_min && val <= raw_max;
}

bool check_signed_bounds(int32_t val, bool has_bounds, uint32_t raw_min,
                         uint32_t raw_max) {
  if (!has_bounds || (raw_min == 0xFFFFFFFFUL && raw_max == 0xFFFFFFFFUL)) {
    return true;
  }
  int32_t s_min = static_cast<int32_t>(raw_min);
  int32_t s_max = static_cast<int32_t>(raw_max);
  if (s_min > s_max) {
    return true;
  }
  return val >= s_min && val <= s_max;
}

}  // namespace

const char *lookup_enum_label(const EnumEntry *table, size_t len,
                              int32_t raw_val) {
  if (table == nullptr || len == 0 || raw_val < 0 || raw_val > 0xFFFF) {
    return nullptr;
  }
  uint16_t target = static_cast<uint16_t>(raw_val);
  for (size_t i = 0; i < len; i++) {
    if (table[i].value == target) {
      return table[i].label;
    }
  }
  return nullptr;
}

bool is_boolean_enum_table(const EnumEntry *table, size_t len) {
  if (table == nullptr || len == 0) {
    return false;
  }
  bool has_zero = false;
  bool has_one = false;
  for (size_t i = 0; i < len; i++) {
    if (table[i].value == 0) {
      has_zero = true;
    } else if (table[i].value == 1) {
      has_one = true;
    } else {
      return false;
    }
  }
  return has_zero && has_one;
}

bool decode_numeric_datapoint(BdrDataType data_type, float scale,
                              const uint8_t *data, size_t data_len,
                              float &out_numeric, int32_t &out_raw_enum,
                              uint8_t expected_len, bool has_bounds,
                              uint32_t raw_min, uint32_t raw_max) {
  out_numeric = 0.0f;
  out_raw_enum = 0;
  if (data == nullptr || data_len == 0) {
    return false;
  }
  if (expected_len > 0 && data_len != expected_len) {
    return false;
  }

  switch (data_type) {
    case BDR_TYPE_U8:
      if (data_len == 1 && data[0] != 0xFF) {
        uint32_t v = data[0];
        if (!check_unsigned_bounds(v, has_bounds, raw_min, raw_max)) {
          return false;
        }
        out_numeric = static_cast<float>(v) * scale;
        return true;
      }
      return false;

    case BDR_TYPE_I8:
      if (data_len == 1) {
        int8_t v = static_cast<int8_t>(data[0]);
        if (v != -128 && check_signed_bounds(v, has_bounds, raw_min, raw_max)) {
          out_numeric = static_cast<float>(v) * scale;
          return true;
        }
      }
      return false;

    case BDR_TYPE_U16:
      if (data_len == 2) {
        uint16_t v = static_cast<uint16_t>(data[0]) |
                     (static_cast<uint16_t>(data[1]) << 8);
        if (v != 0xFFFF &&
            check_unsigned_bounds(v, has_bounds, raw_min, raw_max)) {
          out_numeric = static_cast<float>(v) * scale;
          return true;
        }
      }
      return false;

    case BDR_TYPE_I16:
      if (data_len == 2) {
        int16_t v = static_cast<int16_t>(
            static_cast<uint16_t>(data[0]) |
            (static_cast<uint16_t>(data[1]) << 8));
        if (v != -32768 &&
            check_signed_bounds(v, has_bounds, raw_min, raw_max)) {
          out_numeric = static_cast<float>(v) * scale;
          return true;
        }
      }
      return false;

    case BDR_TYPE_U32:
      if (data_len == 4) {
        uint32_t v = static_cast<uint32_t>(data[0]) |
                     (static_cast<uint32_t>(data[1]) << 8) |
                     (static_cast<uint32_t>(data[2]) << 16) |
                     (static_cast<uint32_t>(data[3]) << 24);
        if (v != 0xFFFFFFFFUL &&
            check_unsigned_bounds(v, has_bounds, raw_min, raw_max)) {
          out_numeric = static_cast<float>(v) * scale;
          return true;
        }
      } else if (data_len == 2 && expected_len == 2) {
        uint16_t v = static_cast<uint16_t>(data[0]) |
                     (static_cast<uint16_t>(data[1]) << 8);
        if (v != 0xFFFF &&
            check_unsigned_bounds(v, has_bounds, raw_min, raw_max)) {
          out_numeric = static_cast<float>(v) * scale;
          return true;
        }
      }
      return false;

    case BDR_TYPE_I32:
      if (data_len == 4) {
        int32_t v = static_cast<int32_t>(
            static_cast<uint32_t>(data[0]) |
            (static_cast<uint32_t>(data[1]) << 8) |
            (static_cast<uint32_t>(data[2]) << 16) |
            (static_cast<uint32_t>(data[3]) << 24));
        if (v != static_cast<int32_t>(0x80000000UL) &&
            check_signed_bounds(v, has_bounds, raw_min, raw_max)) {
          out_numeric = static_cast<float>(v) * scale;
          return true;
        }
      }
      return false;

    case BDR_TYPE_ENUM:
      if (data_len == 2) {
        uint16_t u = static_cast<uint16_t>(data[0]) |
                     (static_cast<uint16_t>(data[1]) << 8);
        if (u == 0xFFFF ||
            !check_unsigned_bounds(u, has_bounds, raw_min, raw_max)) {
          return false;
        }
        out_raw_enum = static_cast<int32_t>(u);
      } else if (data_len == 1) {
        if (!check_unsigned_bounds(data[0], has_bounds, raw_min, raw_max)) {
          return false;
        }
        out_raw_enum = data[0];
      } else {
        return false;
      }
      out_numeric = static_cast<float>(out_raw_enum);
      return true;

    default:
      return false;
  }
}

bool encode_enum_datapoint(int32_t raw_value, uint8_t wire_size,
                           std::vector<uint8_t> &out_bytes) {
  out_bytes.clear();
  if (raw_value < 0) {
    return false;
  }
  if (wire_size == 2 || (wire_size == 0 && raw_value > 254)) {
    if (raw_value > 65534) {
      return false;
    }
    out_bytes.push_back(static_cast<uint8_t>(raw_value & 0xFF));
    out_bytes.push_back(static_cast<uint8_t>((raw_value >> 8) & 0xFF));
    return true;
  }
  if (raw_value > 254) {
    return false;
  }
  out_bytes.push_back(static_cast<uint8_t>(raw_value & 0xFF));
  return true;
}

bool encode_numeric_datapoint(BdrDataType data_type, float scale, float value,
                              std::vector<uint8_t> &out_bytes,
                              uint8_t wire_size) {
  out_bytes.clear();
  if (!std::isfinite(value) || !std::isfinite(scale) || scale <= 0.0f) {
    return false;
  }
  int64_t raw = static_cast<int64_t>(std::llround(value / scale));

  switch (data_type) {
    case BDR_TYPE_ENUM:
      if (raw < 0 || raw > 65534) {
        return false;
      }
      return encode_enum_datapoint(static_cast<int32_t>(raw), wire_size,
                                   out_bytes);

    case BDR_TYPE_U8:
      // 0xFF is the BDR invalid/unplugged sentinel for U8
      if (raw < 0 || raw > 254) {
        return false;
      }
      out_bytes.push_back(static_cast<uint8_t>(raw & 0xFF));
      return true;

    case BDR_TYPE_I8:
      // -128 (0x80) is the BDR invalid/unplugged sentinel for I8
      if (raw < -127 || raw > 127) {
        return false;
      }
      out_bytes.push_back(static_cast<uint8_t>(raw & 0xFF));
      return true;

    case BDR_TYPE_U16:
      // 0xFFFF is the BDR invalid/unplugged sentinel for U16
      if (raw < 0 || raw > 65534) {
        return false;
      }
      out_bytes.push_back(static_cast<uint8_t>(raw & 0xFF));
      out_bytes.push_back(static_cast<uint8_t>((raw >> 8) & 0xFF));
      return true;

    case BDR_TYPE_I16:
      // -32768 (0x8000) is the BDR invalid/unplugged sentinel for I16
      if (raw < -32767 || raw > 32767) {
        return false;
      }
      out_bytes.push_back(static_cast<uint8_t>(raw & 0xFF));
      out_bytes.push_back(static_cast<uint8_t>((raw >> 8) & 0xFF));
      return true;

    case BDR_TYPE_U32:
      // 0xFFFFFFFF is the BDR invalid/unplugged sentinel for U32
      if (raw < 0 || raw > 0xFFFFFFFELL) {
        return false;
      }
      out_bytes.push_back(static_cast<uint8_t>(raw & 0xFF));
      out_bytes.push_back(static_cast<uint8_t>((raw >> 8) & 0xFF));
      out_bytes.push_back(static_cast<uint8_t>((raw >> 16) & 0xFF));
      out_bytes.push_back(static_cast<uint8_t>((raw >> 24) & 0xFF));
      return true;

    case BDR_TYPE_I32:
      // -2147483648 (0x80000000) is the BDR invalid/unplugged sentinel for I32
      if (raw < -2147483647LL || raw > 2147483647LL) {
        return false;
      }
      out_bytes.push_back(static_cast<uint8_t>(raw & 0xFF));
      out_bytes.push_back(static_cast<uint8_t>((raw >> 8) & 0xFF));
      out_bytes.push_back(static_cast<uint8_t>((raw >> 16) & 0xFF));
      out_bytes.push_back(static_cast<uint8_t>((raw >> 24) & 0xFF));
      return true;

    default:
      return false;
  }
}

namespace {

size_t utf8_codepoint_len(const uint8_t *p, size_t rem) {
  if (rem == 0) {
    return 0;
  }
  uint8_t c = p[0];
  if (c >= 0x20 && c <= 0x7E) {
    return 1;
  }
  if ((c & 0xE0) == 0xC0 && c >= 0xC2) {
    if (rem >= 2 && (p[1] & 0xC0) == 0x80) {
      return 2;
    }
    return 0;
  }
  if ((c & 0xF0) == 0xE0) {
    if (rem >= 3 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80) {
      if (c == 0xE0 && p[1] < 0xA0) return 0;  // overlong
      if (c == 0xED && p[1] >= 0xA0) return 0;  // UTF-16 surrogate
      return 3;
    }
    return 0;
  }
  if ((c & 0xF8) == 0xF0 && c <= 0xF4) {
    if (rem >= 4 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80 &&
        (p[3] & 0xC0) == 0x80) {
      if (c == 0xF0 && p[1] < 0x90) return 0;  // overlong
      if (c == 0xF4 && p[1] >= 0x90) return 0;  // > U+10FFFF
      return 4;
    }
    return 0;
  }
  return 0;
}

}  // namespace

size_t utf8_safe_truncate_len(const std::string &s, size_t max_bytes) {
  if (s.empty() || max_bytes == 0) {
    return 0;
  }
  const auto *bytes = reinterpret_cast<const uint8_t *>(s.data());
  const size_t total = s.size();

  // Validate entire input string for control chars or invalid UTF-8 sequences,
  // and track the largest valid codepoint boundary <= max_bytes.
  size_t safe_len = 0;
  size_t i = 0;
  while (i < total) {
    size_t cp_len = utf8_codepoint_len(bytes + i, total - i);
    if (cp_len == 0) {
      return 0;
    }
    if (i + cp_len <= max_bytes) {
      safe_len = i + cp_len;
    }
    i += cp_len;
  }
  return safe_len;
}

bool decode_visible_string(const uint8_t *data, size_t data_len,
                           uint8_t expected_max_len, std::string &out_str) {
  out_str.clear();
  if (data == nullptr || data_len == 0) {
    return false;
  }
  // Reject 4-byte error/status words masquerading as fixed-length VisibleString responses
  if (expected_max_len > 0 && expected_max_len != 4 && data_len == 4) {
    return false;
  }

  size_t slen = 0;
  while (slen < data_len && data[slen] != 0) {
    slen++;
  }

  size_t i = 0;
  while (i < slen) {
    size_t cp_len = utf8_codepoint_len(data + i, slen - i);
    if (cp_len == 0) {
      return false;
    }
    i += cp_len;
  }

  out_str.assign(reinterpret_cast<const char *>(data), slen);
  return true;
}

namespace {

uint8_t gregorian_days_in_month(uint16_t year, uint8_t month) {
  static constexpr uint8_t kDays[12] = {31, 28, 31, 30, 31, 30,
                                        31, 31, 30, 31, 30, 31};
  if (month < 1 || month > 12) {
    return 0;
  }
  if (month == 2) {
    bool leap = (year % 4 == 0) && ((year % 100 != 0) || (year % 400 == 0));
    return leap ? 29 : 28;
  }
  return kDays[month - 1];
}

}  // namespace

bool decode_time_of_day_parts(const uint8_t *data, size_t data_len,
                              BdrDateTime &out_dt) {
  out_dt = {};
  if (data == nullptr) {
    return false;
  }

  // CANopen CiA 301 TIME_OF_DAY (6 bytes LE):
  // bytes[0..3]: uint32_t LE (bits 0..27 = milliseconds since midnight)
  // bytes[4..5]: uint16_t LE (days since January 1, 1984)
  if (data_len == 6) {
    uint32_t raw_u32 = static_cast<uint32_t>(data[0]) |
                       (static_cast<uint32_t>(data[1]) << 8) |
                       (static_cast<uint32_t>(data[2]) << 16) |
                       (static_cast<uint32_t>(data[3]) << 24);
    uint16_t days_since_1984 = static_cast<uint16_t>(data[4]) |
                               (static_cast<uint16_t>(data[5]) << 8);
    if (raw_u32 == 0xFFFFFFFFUL || days_since_1984 == 0xFFFFU) {
      return false;
    }

    uint32_t ms_since_midnight = raw_u32 & 0x0FFFFFFFUL;
    if (ms_since_midnight >= 86400000UL) {
      return false;
    }

    // All-zero CiA 301 TIME_OF_DAY (days == 0 && ms == 0) represents an unset
    // timestamp (e.g. unconfigured holiday or mode-change end time), not midnight.
    if (days_since_1984 == 0 && ms_since_midnight == 0) {
      out_dt.is_unset = true;
      return true;
    }

    uint32_t total_sec = ms_since_midnight / 1000UL;
    out_dt.hour = static_cast<uint8_t>(total_sec / 3600UL);
    out_dt.minute = static_cast<uint8_t>((total_sec % 3600UL) / 60UL);
    out_dt.second = static_cast<uint8_t>(total_sec % 60UL);

    if (days_since_1984 == 0) {
      out_dt.has_date = false;
      return true;
    }

    // Civil date from days since 1984-01-01 (1984-01-01 is 5113 days after 1970-01-01)
    int32_t z = static_cast<int32_t>(days_since_1984) + 5113 + 719468;
    int32_t era = (z >= 0 ? z : z - 146096) / 146097;
    uint32_t doe = static_cast<uint32_t>(z - era * 146097);
    uint32_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    int32_t y = static_cast<int32_t>(yoe) + era * 400;
    uint32_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    uint32_t mp = (5 * doy + 2) / 153;
    unsigned d = static_cast<unsigned>(doy - (153 * mp + 2) / 5 + 1);
    unsigned m = static_cast<unsigned>(mp < 10 ? mp + 3 : mp - 9);
    y += (m <= 2) ? 1 : 0;

    out_dt.year = static_cast<uint16_t>(y);
    out_dt.month = static_cast<uint8_t>(m);
    out_dt.day = static_cast<uint8_t>(d);
    out_dt.has_date = true;
    return true;
  }

  // Legacy 2-byte [hour, minute] fallback
  if (data_len == 2) {
    if (data[0] < 24 && data[1] < 60) {
      out_dt.hour = data[0];
      out_dt.minute = data[1];
      out_dt.second = 0;
      out_dt.has_date = false;
      return true;
    }
  }
  return false;
}

bool decode_time_of_day(const uint8_t *data, size_t data_len,
                        std::string &out_str) {
  out_str.clear();
  BdrDateTime dt;
  if (!decode_time_of_day_parts(data, data_len, dt)) {
    return false;
  }
  if (dt.is_unset) {
    out_str = "Not set";
    return true;
  }

  char buf[32];
  if (!dt.has_date) {
    if (dt.second == 0) {
      snprintf(buf, sizeof(buf), "%02u:%02u",
               static_cast<unsigned>(dt.hour),
               static_cast<unsigned>(dt.minute));
    } else {
      snprintf(buf, sizeof(buf), "%02u:%02u:%02u",
               static_cast<unsigned>(dt.hour),
               static_cast<unsigned>(dt.minute),
               static_cast<unsigned>(dt.second));
    }
  } else if (dt.second == 0) {
    snprintf(buf, sizeof(buf), "%04u-%02u-%02u %02u:%02u",
             static_cast<unsigned>(dt.year), static_cast<unsigned>(dt.month),
             static_cast<unsigned>(dt.day), static_cast<unsigned>(dt.hour),
             static_cast<unsigned>(dt.minute));
  } else {
    snprintf(buf, sizeof(buf), "%04u-%02u-%02u %02u:%02u:%02u",
             static_cast<unsigned>(dt.year), static_cast<unsigned>(dt.month),
             static_cast<unsigned>(dt.day), static_cast<unsigned>(dt.hour),
             static_cast<unsigned>(dt.minute),
             static_cast<unsigned>(dt.second));
  }
  out_str = buf;
  return true;
}

bool encode_time_of_day(uint16_t year, uint8_t month, uint8_t day,
                        uint8_t hour, uint8_t minute, uint8_t second,
                        std::vector<uint8_t> &out_bytes) {
  out_bytes.clear();
  if (year < 1984 || year > 2163 || month < 1 || month > 12 ||
      day < 1 || day > gregorian_days_in_month(year, month) ||
      hour > 23 || minute > 59 || second > 59) {
    return false;
  }

  // Days since 1970-01-01 (Howard Hinnant's civil-to-days algorithm),
  // then offset from CiA 301 epoch 1984-01-01 (5113 days after 1970-01-01).
  int32_t y = static_cast<int32_t>(year) - (month <= 2 ? 1 : 0);
  int32_t era = (y >= 0 ? y : y - 399) / 400;
  uint32_t yoe = static_cast<uint32_t>(y - era * 400);
  uint32_t doy = (153U * (static_cast<uint32_t>(month) + (month > 2 ? -3 : 9)) +
                  2U) /
                     5U +
                 static_cast<uint32_t>(day) - 1U;
  uint32_t doe = yoe * 365U + yoe / 4U - yoe / 100U + doy;
  int32_t days_since_1970 =
      era * 146097 + static_cast<int32_t>(doe) - 719468;
  int32_t days_since_1984 = days_since_1970 - 5113;
  // 0xFFFF is the invalid sentinel; max valid CiA 301 day count is 65534 (2163-06-05)
  if (days_since_1984 < 0 || days_since_1984 > 65534) {
    return false;
  }

  uint32_t ms_since_midnight =
      (static_cast<uint32_t>(hour) * 3600UL +
       static_cast<uint32_t>(minute) * 60UL +
       static_cast<uint32_t>(second)) *
      1000UL;
  uint16_t days_u16 = static_cast<uint16_t>(days_since_1984);

  out_bytes.resize(6);
  out_bytes[0] = static_cast<uint8_t>(ms_since_midnight & 0xFFU);
  out_bytes[1] = static_cast<uint8_t>((ms_since_midnight >> 8) & 0xFFU);
  out_bytes[2] = static_cast<uint8_t>((ms_since_midnight >> 16) & 0xFFU);
  out_bytes[3] = static_cast<uint8_t>((ms_since_midnight >> 24) & 0x0FU);
  out_bytes[4] = static_cast<uint8_t>(days_u16 & 0xFFU);
  out_bytes[5] = static_cast<uint8_t>((days_u16 >> 8) & 0xFFU);
  return true;
}

bool decode_time_program_parts(const uint8_t *data, size_t data_len,
                               BdrTimeProgram &out_prog) {
  out_prog = {};
  if (data == nullptr || data_len != TIME_PROGRAM_PAYLOAD_LEN) {
    return false;
  }

  uint8_t count = data[0];
  if (count > TIME_PROGRAM_MAX_SWITCHES) {
    return false;
  }

  for (uint8_t i = 0; i < count; i++) {
    size_t off = 1U + static_cast<size_t>(i) * 3U;
    uint16_t word = static_cast<uint16_t>(data[off]) |
                    (static_cast<uint16_t>(data[off + 1]) << 8);
    uint8_t time_slot = data[off + 2];
    if (time_slot > 144U) {
      return false;
    }

    uint16_t temp_tenths = word & 0x0FFFU;
    uint8_t activity = static_cast<uint8_t>((word >> 12) & 0x0FU);
    uint16_t total_min = static_cast<uint16_t>(time_slot) * 10U;

    out_prog.switches[i].hour = static_cast<uint8_t>(total_min / 60U);
    out_prog.switches[i].minute = static_cast<uint8_t>(total_min % 60U);
    out_prog.switches[i].activity = activity;
    out_prog.switches[i].temp_tenths =
        (temp_tenths <= 1000U) ? temp_tenths : 0U;
  }

  out_prog.count = count;
  return true;
}

bool decode_time_program(const uint8_t *data, size_t data_len,
                         std::string &out_str) {
  out_str.clear();
  BdrTimeProgram prog;
  if (!decode_time_program_parts(data, data_len, prog)) {
    return false;
  }
  if (prog.count == 0) {
    out_str = "Empty";
    return true;
  }

  char entry[32];
  for (uint8_t i = 0; i < prog.count; i++) {
    const auto &sw = prog.switches[i];
    if (sw.temp_tenths > 0) {
      if ((sw.temp_tenths % 10U) == 0) {
        snprintf(entry, sizeof(entry), "%02u:%02u %u %u",
                 static_cast<unsigned>(sw.hour),
                 static_cast<unsigned>(sw.minute),
                 static_cast<unsigned>(sw.activity),
                 static_cast<unsigned>(sw.temp_tenths / 10U));
      } else {
        snprintf(entry, sizeof(entry), "%02u:%02u %u %u.%u",
                 static_cast<unsigned>(sw.hour),
                 static_cast<unsigned>(sw.minute),
                 static_cast<unsigned>(sw.activity),
                 static_cast<unsigned>(sw.temp_tenths / 10U),
                 static_cast<unsigned>(sw.temp_tenths % 10U));
      }
    } else {
      snprintf(entry, sizeof(entry), "%02u:%02u %u",
               static_cast<unsigned>(sw.hour),
               static_cast<unsigned>(sw.minute),
               static_cast<unsigned>(sw.activity));
    }

    if (i > 0) {
      out_str += ", ";
    }
    out_str += entry;
  }
  return true;
}

namespace {

bool is_ascii_space(char c) {
  return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

bool is_ascii_digit(char c) { return c >= '0' && c <= '9'; }

bool parse_uint_range(const char *p, size_t len, uint32_t max_val,
                      uint32_t &out_val) {
  if (len == 0 || len > 4) {
    return false;
  }
  uint32_t v = 0;
  for (size_t i = 0; i < len; i++) {
    if (!is_ascii_digit(p[i])) {
      return false;
    }
    v = v * 10U + static_cast<uint32_t>(p[i] - '0');
    if (v > max_val) {
      return false;
    }
  }
  out_val = v;
  return true;
}

bool parse_temp_tenths(const char *p, size_t len, uint16_t &out_tenths) {
  // Tolerate optional trailing "°C" (UTF-8 C2 B0 43) or 'C'/'c'
  if (len >= 3 && static_cast<uint8_t>(p[len - 3]) == 0xC2 &&
      static_cast<uint8_t>(p[len - 2]) == 0xB0 &&
      (p[len - 1] == 'C' || p[len - 1] == 'c')) {
    len -= 3;
  } else if (len >= 1 && (p[len - 1] == 'C' || p[len - 1] == 'c')) {
    len -= 1;
  }
  if (len == 0) {
    return false;
  }

  size_t dot = len;
  for (size_t i = 0; i < len; i++) {
    if (p[i] == '.') {
      if (dot != len) {
        return false;  // multiple dots
      }
      dot = i;
    }
  }

  uint32_t whole = 0;
  uint32_t frac = 0;
  if (dot == len) {
    if (!parse_uint_range(p, len, 100U, whole)) {
      return false;
    }
  } else {
    size_t frac_len = len - dot - 1U;
    if (dot == 0 || frac_len != 1U) {
      return false;  // require whole part and exactly 1 decimal digit
    }
    if (!parse_uint_range(p, dot, 100U, whole) ||
        !parse_uint_range(p + dot + 1U, 1U, 9U, frac)) {
      return false;
    }
  }

  uint32_t tenths = whole * 10U + frac;
  if (tenths < TIME_PROGRAM_MIN_TEMP_TENTHS ||
      tenths > TIME_PROGRAM_MAX_TEMP_TENTHS) {
    return false;
  }
  out_tenths = static_cast<uint16_t>(tenths);
  return true;
}

}  // namespace

bool parse_time_program(const std::string &str, BdrTimeProgram &out_prog,
                        bool out_has_temp[TIME_PROGRAM_MAX_SWITCHES]) {
  out_prog = {};
  if (out_has_temp == nullptr) {
    return false;
  }
  for (uint8_t i = 0; i < TIME_PROGRAM_MAX_SWITCHES; i++) {
    out_has_temp[i] = false;
  }

  size_t start = 0;
  size_t end = str.size();
  while (start < end && is_ascii_space(str[start])) {
    start++;
  }
  while (end > start && is_ascii_space(str[end - 1])) {
    end--;
  }
  if (start == end) {
    return true;  // empty string -> 0 switches
  }

  // Case-insensitive "Empty"
  if (end - start == 5) {
    auto lower = [](char c) -> char {
      return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
    };
    if (lower(str[start + 0]) == 'e' && lower(str[start + 1]) == 'm' &&
        lower(str[start + 2]) == 'p' && lower(str[start + 3]) == 't' &&
        lower(str[start + 4]) == 'y') {
      return true;
    }
  }

  uint8_t count = 0;
  size_t pos = start;
  while (pos <= end) {
    size_t comma = str.find(',', pos);
    size_t seg_end = (comma == std::string::npos || comma > end) ? end : comma;

    size_t s = pos;
    size_t e = seg_end;
    while (s < e && is_ascii_space(str[s])) {
      s++;
    }
    while (e > s && is_ascii_space(str[e - 1])) {
      e--;
    }
    if (s == e || count >= TIME_PROGRAM_MAX_SWITCHES) {
      return false;
    }

    // Split segment into 2 or 3 whitespace-separated tokens: HH:MM <act> [<temp>]
    const char *tok_ptr[4] = {};
    size_t tok_len[4] = {};
    size_t ntok = 0;
    size_t cur = s;
    while (cur < e) {
      while (cur < e && is_ascii_space(str[cur])) {
        cur++;
      }
      if (cur >= e) {
        break;
      }
      if (ntok >= 4) {
        return false;
      }
      size_t t0 = cur;
      while (cur < e && !is_ascii_space(str[cur])) {
        cur++;
      }
      tok_ptr[ntok] = str.data() + t0;
      tok_len[ntok] = cur - t0;
      ntok++;
    }
    if (ntok != 2 && ntok != 3) {
      return false;
    }

    // Token 0: H:MM or HH:MM on 10-minute boundary (00:00..24:00)
    size_t colon = tok_len[0];
    for (size_t k = 0; k < tok_len[0]; k++) {
      if (tok_ptr[0][k] == ':') {
        if (colon != tok_len[0]) {
          return false;
        }
        colon = k;
      }
    }
    if (colon == 0 || colon > 2 || tok_len[0] - colon - 1U != 2U) {
      return false;
    }
    uint32_t hour = 0;
    uint32_t minute = 0;
    if (!parse_uint_range(tok_ptr[0], colon, 24U, hour) ||
        !parse_uint_range(tok_ptr[0] + colon + 1U, 2U, 59U, minute)) {
      return false;
    }
    if ((minute % 10U) != 0 || (hour * 60U + minute) > 1440U) {
      return false;
    }

    // Token 1: activity index 0..15
    uint32_t activity = 0;
    if (!parse_uint_range(tok_ptr[1], tok_len[1], 15U, activity)) {
      return false;
    }

    // Optional Token 2: explicit temperature in [10.0, 75.0] °C
    uint16_t temp_tenths = 0;
    bool has_temp = false;
    if (ntok == 3) {
      if (!parse_temp_tenths(tok_ptr[2], tok_len[2], temp_tenths)) {
        return false;
      }
      has_temp = true;
    }

    out_prog.switches[count].hour = static_cast<uint8_t>(hour);
    out_prog.switches[count].minute = static_cast<uint8_t>(minute);
    out_prog.switches[count].activity = static_cast<uint8_t>(activity);
    out_prog.switches[count].temp_tenths = temp_tenths;
    out_has_temp[count] = has_temp;
    count++;

    if (comma == std::string::npos || comma >= end) {
      break;
    }
    pos = comma + 1U;
  }

  // Insertion-sort switchpoints chronologically (preserving out_has_temp alignment)
  for (uint8_t i = 1; i < count; i++) {
    BdrTimeProgramSwitch key_sw = out_prog.switches[i];
    bool key_has = out_has_temp[i];
    uint16_t key_min = static_cast<uint16_t>(key_sw.hour) * 60U + key_sw.minute;
    int j = static_cast<int>(i) - 1;
    while (j >= 0) {
      uint16_t cur_min =
          static_cast<uint16_t>(out_prog.switches[j].hour) * 60U +
          out_prog.switches[j].minute;
      if (cur_min <= key_min) {
        break;
      }
      out_prog.switches[j + 1] = out_prog.switches[j];
      out_has_temp[j + 1] = out_has_temp[j];
      j--;
    }
    out_prog.switches[j + 1] = key_sw;
    out_has_temp[j + 1] = key_has;
  }

  // Reject duplicate timestamps
  for (uint8_t i = 1; i < count; i++) {
    uint16_t prev_min =
        static_cast<uint16_t>(out_prog.switches[i - 1].hour) * 60U +
        out_prog.switches[i - 1].minute;
    uint16_t cur_min =
        static_cast<uint16_t>(out_prog.switches[i].hour) * 60U +
        out_prog.switches[i].minute;
    if (prev_min == cur_min) {
      return false;
    }
  }

  out_prog.count = count;
  return true;
}

bool encode_time_program(const uint8_t *prev_raw, size_t prev_raw_len,
                         const BdrTimeProgram &parsed,
                         const bool has_explicit_temp[TIME_PROGRAM_MAX_SWITCHES],
                         std::vector<uint8_t> &out_bytes) {
  out_bytes.clear();
  if (prev_raw == nullptr || prev_raw_len != TIME_PROGRAM_PAYLOAD_LEN ||
      has_explicit_temp == nullptr ||
      parsed.count > TIME_PROGRAM_MAX_SWITCHES) {
    return false;
  }

  BdrTimeProgram prev_prog;
  bool have_prev_prog = decode_time_program_parts(prev_raw, prev_raw_len, prev_prog);

  // Start from exact previous 19-byte buffer so unused trailing slots stay untouched
  out_bytes.assign(prev_raw, prev_raw + TIME_PROGRAM_PAYLOAD_LEN);
  out_bytes[0] = parsed.count;

  for (uint8_t i = 0; i < parsed.count; i++) {
    const auto &sw = parsed.switches[i];
    uint16_t total_min = static_cast<uint16_t>(sw.hour) * 60U + sw.minute;
    if ((sw.minute % 10U) != 0 || total_min > 1440U || sw.activity > 15U) {
      out_bytes.clear();
      return false;
    }
    uint8_t time_slot = static_cast<uint8_t>(total_min / 10U);

    uint16_t temp_tenths = 0;
    if (has_explicit_temp[i]) {
      if (sw.temp_tenths < TIME_PROGRAM_MIN_TEMP_TENTHS ||
          sw.temp_tenths > TIME_PROGRAM_MAX_TEMP_TENTHS) {
        out_bytes.clear();
        return false;
      }
      temp_tenths = sw.temp_tenths;
    } else if (have_prev_prog) {
      // Preserve last-read temperature: prefer exact (time, activity) match, then activity match
      for (uint8_t k = 0; k < prev_prog.count; k++) {
        if (prev_prog.switches[k].hour == sw.hour &&
            prev_prog.switches[k].minute == sw.minute &&
            prev_prog.switches[k].activity == sw.activity &&
            prev_prog.switches[k].temp_tenths > 0) {
          temp_tenths = prev_prog.switches[k].temp_tenths;
          break;
        }
      }
      if (temp_tenths == 0) {
        for (uint8_t k = 0; k < prev_prog.count; k++) {
          if (prev_prog.switches[k].activity == sw.activity &&
              prev_prog.switches[k].temp_tenths > 0) {
            temp_tenths = prev_prog.switches[k].temp_tenths;
            break;
          }
        }
      }
    }

    size_t off = 1U + static_cast<size_t>(i) * 3U;
    uint16_t word = static_cast<uint16_t>((temp_tenths & 0x0FFFU) |
                                          ((sw.activity & 0x0FU) << 12));
    out_bytes[off] = static_cast<uint8_t>(word & 0xFFU);
    out_bytes[off + 1] = static_cast<uint8_t>((word >> 8) & 0xFFU);
    out_bytes[off + 2] = time_slot;
  }

  return true;
}

SdoAbortCategory classify_sdo_abort(uint32_t abort_code) {
  switch (abort_code) {
    case SDO_ABORT_OBJECT_NOT_EXIST:
    case SDO_ABORT_SUBINDEX_NOT_EXIST:
    case SDO_ABORT_WRITE_ONLY:
      return SdoAbortCategory::PERMANENT_UNSUPPORTED;

    case SDO_ABORT_UNSUPPORTED_ACCESS:
      return SdoAbortCategory::AUTH_OR_ACCESS_DENIED;

    case SDO_ABORT_PARAM_INCOMPATIBLE:
    case SDO_ABORT_INTERNAL_INCOMPATIBLE:
    case SDO_ABORT_TYPE_MISMATCH:
    case SDO_ABORT_TYPE_LEN_HIGH:
    case SDO_ABORT_TYPE_LEN_LOW:
      return SdoAbortCategory::GET_LIST_INCOMPATIBLE;

    default:
      return SdoAbortCategory::TRANSIENT_ERROR;
  }
}

const char *ble_auth_fail_reason_str(uint8_t reason) {
  switch (reason) {
    case 0x4E:
      return "Passkey Entry Failed";
    case 0x50:
      return "Authentication Requirements";
    case 0x51:
      return "Confirm Value Failed (wrong PIN?)";
    case 0x52:
      return "Pairing Not Supported";
    case 0x53:
      return "Encryption Key Size";
    case 0x55:
      return "Unspecified Reason";
    case 0x56:
      return "Repeated Attempts (60s gateway lockout)";
    case 0x57:
      return "Invalid Parameters";
    case 0x58:
      return "DHKey Check Failed";
    case 0x60:
      return "SMP Busy";
    case 0x61:
      return "Encryption Failed (stale bond?)";
    case 0x63:
      return "SMP Response Timeout";
    case 0x66:
      return "Connection Timeout";
    default:
      return "SMP Error";
  }
}

bool is_transient_ble_auth_failure(uint8_t reason) {
  return reason == 0x60 || reason == 0x63 || reason == 0x66;
}

const char *sdo_abort_code_str(uint32_t abort_code) {
  switch (abort_code) {
    case 0x05030000UL:
      return "Toggle bit not alternated";
    case 0x05040000UL:
      return "SDO protocol timed out";
    case 0x05040001UL:
      return "Command specifier not valid";
    case 0x06010000UL:
      return "Unsupported access to object (check auth_level)";
    case 0x06010001UL:
      return "Attempt to read a write-only object";
    case 0x06010002UL:
      return "Attempt to write a read-only object";
    case 0x06020000UL:
      return "Object does not exist in object dictionary";
    case 0x06040041UL:
      return "Object cannot be mapped to PDO";
    case 0x06040043UL:
      return "General parameter incompatibility";
    case 0x06040047UL:
      return "General internal incompatibility in device";
    case 0x06060000UL:
      return "Access failed due to hardware error";
    case 0x06070010UL:
      return "Data type/length mismatch";
    case 0x06070012UL:
      return "Data type mismatch (length too high)";
    case 0x06070013UL:
      return "Data type mismatch (length too low)";
    case 0x06090011UL:
      return "Sub-index does not exist";
    case 0x06090030UL:
      return "Value out of range";
    case 0x06090031UL:
      return "Value too high";
    case 0x06090032UL:
      return "Value too low";
    case 0x08000000UL:
      return "General SDO error";
    case 0x08000020UL:
      return "Data cannot be transferred or stored";
    case 0x08000021UL:
      return "Data cannot be transferred (local control)";
    case 0x08000022UL:
      return "Data cannot be transferred in present device state";
    case 0x08000024UL:
      return "No data available";
    default:
      return "Unknown SDO abort code";
  }
}

}  // namespace esphome::bdr_ble
