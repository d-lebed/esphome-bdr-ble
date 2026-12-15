#include "../components/bdr_ble/bdr_protocol.h"
#include "../components/bdr_ble/bdr_transport.h"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace esphome::bdr_ble;

namespace {

bool approx_eq(float a, float b, float eps = 1e-4f) {
  return std::fabs(a - b) <= eps;
}

void test_crc16_and_framing() {
  // RUB v2.01 Challenge Request: 02 01 00 02 00 03
  const uint8_t rub_chal[6] = {0x02, 0x01, 0x00, 0x02, 0x00, 0x03};
  auto frame = wrap_direct_channel_frame(rub_chal, sizeof(rub_chal));
  assert(frame.size() == 9);
  assert(frame[0] == DIRECT_CHANNEL_CAN);
  uint16_t calc = crc16_ccitt(frame.data(), frame.size() - 2);
  uint16_t wire_crc =
      (static_cast<uint16_t>(frame[frame.size() - 2]) << 8) |
      frame[frame.size() - 1];
  assert(calc == wire_crc);

  // Verify in-place wrapper produces identical bytes
  std::vector<uint8_t> reuse_buf;
  wrap_direct_channel_frame_into(rub_chal, sizeof(rub_chal), reuse_buf);
  assert(reuse_buf == frame);
}

void test_tea_cipher() {
  // Deterministic 32-round TEA verification for Service 3 (LE) & RUB v2.01 (BE)
  uint32_t v0 = 0, v1 = 0;
  tea_encrypt(4, 0x12345678UL, 0x9ABCDEF0UL, v0, v1);
  assert(v0 != 0 && v1 != 0);

  uint32_t v0_repeat = 0, v1_repeat = 0;
  tea_encrypt(4, 0x12345678UL, 0x9ABCDEF0UL, v0_repeat, v1_repeat);
  assert(v0 == v0_repeat && v1 == v1_repeat);

  // Different auth level or challenge produces distinct output
  uint32_t v0_lvl1 = 0, v1_lvl1 = 0;
  tea_encrypt(1, 0x12345678UL, 0x9ABCDEF0UL, v0_lvl1, v1_lvl1);
  assert(v0 != v0_lvl1 || v1 != v1_lvl1);
}

void test_numeric_codecs_and_bounds() {
  float val = 0.0f;
  int32_t raw_enum = 0;

  // U8 valid & 0xFF sentinel
  const uint8_t u8_ok[1] = {200};
  const uint8_t u8_sentinel[1] = {0xFF};
  assert(decode_numeric_datapoint(BDR_TYPE_U8, 0.5f, u8_ok, 1, val, raw_enum));
  assert(approx_eq(val, 100.0f));
  assert(!decode_numeric_datapoint(BDR_TYPE_U8, 0.5f, u8_sentinel, 1, val,
                                   raw_enum));

  // I8 valid & -128 (0x80) sentinel
  const uint8_t i8_ok[1] = {static_cast<uint8_t>(-20)};
  const uint8_t i8_sentinel[1] = {0x80};
  assert(decode_numeric_datapoint(BDR_TYPE_I8, 1.0f, i8_ok, 1, val, raw_enum));
  assert(approx_eq(val, -20.0f));
  assert(!decode_numeric_datapoint(BDR_TYPE_I8, 1.0f, i8_sentinel, 1, val,
                                   raw_enum));

  // U16 & I16 sentinels and signed negative temperature
  const uint8_t i16_neg[2] = {0xCE, 0xFF};  // -50 -> -5.0 °C at 0.1 scale
  const uint8_t i16_sentinel[2] = {0x00, 0x80};
  assert(
      decode_numeric_datapoint(BDR_TYPE_I16, 0.1f, i16_neg, 2, val, raw_enum));
  assert(approx_eq(val, -5.0f));
  assert(!decode_numeric_datapoint(BDR_TYPE_I16, 0.1f, i16_sentinel, 2, val,
                                   raw_enum));

  // CRITICAL-02: Legitimate high U32 >= 0x30000000UL must succeed when not 0xFFFFFFFF
  const uint8_t u32_high[4] = {0x01, 0x00, 0xA7, 0x34};  // 0x34A70001UL
  const uint8_t u32_sentinel[4] = {0xFF, 0xFF, 0xFF, 0xFF};
  assert(decode_numeric_datapoint(BDR_TYPE_U32, 1.0f, u32_high, 4, val,
                                  raw_enum));
  assert(!decode_numeric_datapoint(BDR_TYPE_U32, 1.0f, u32_sentinel, 4, val,
                                   raw_enum));

  // Issue #3: U16 signals (e.g. HM031 0x431F COP) decode purely by wire length & sentinels,
  // never dropped by mismatched 0x502B descriptor min/max ranges
  const uint8_t hm031_cop[2] = {0xDA, 0x0D};  // 3546 * 0.001 = 3.546
  const uint8_t u16_sentinel[2] = {0xFF, 0xFF};
  assert(decode_numeric_datapoint(BDR_TYPE_U16, 0.001f, hm031_cop, 2, val,
                                  raw_enum, 2));
  assert(approx_eq(val, 3.546f));
  assert(!decode_numeric_datapoint(BDR_TYPE_U16, 0.001f, u16_sentinel, 2, val,
                                   raw_enum, 2));

  // CRITICAL-02: Exact byte length enforcement via expected_len
  assert(!decode_numeric_datapoint(BDR_TYPE_U32, 1.0f, i16_neg, 2, val,
                                   raw_enum, 4));
  // When 0x502B explicitly reports expected_len == 2 on a U32 entry, 2-byte value is accepted
  const uint8_t u16_val[2] = {0x64, 0x00};
  assert(decode_numeric_datapoint(BDR_TYPE_U32, 1.0f, u16_val, 2, val, raw_enum,
                                  2));
  assert(approx_eq(val, 100.0f));

  // I32 valid & INT32_MIN sentinel
  const uint8_t i32_500[4] = {0xF4, 0x01, 0x00, 0x00};
  const uint8_t i32_sentinel[4] = {0x00, 0x00, 0x00, 0x80};
  assert(decode_numeric_datapoint(BDR_TYPE_I32, 1.0f, i32_500, 4, val, raw_enum,
                                  4));
  assert(approx_eq(val, 500.0f));
  assert(!decode_numeric_datapoint(BDR_TYPE_I32, 1.0f, i32_sentinel, 4, val,
                                   raw_enum, 4));

  // Explicit invalid/unplugged sentinel flag distinguishes unset boiler readings from length errors
  bool is_sentinel = false;
  assert(decode_numeric_datapoint(BDR_TYPE_U8, 0.5f, u8_ok, 1, val, raw_enum, 0,
                                  &is_sentinel));
  assert(!is_sentinel);
  assert(!decode_numeric_datapoint(BDR_TYPE_U8, 0.5f, u8_sentinel, 1, val,
                                   raw_enum, 0, &is_sentinel));
  assert(is_sentinel);
  assert(!decode_numeric_datapoint(BDR_TYPE_I8, 1.0f, i8_sentinel, 1, val,
                                   raw_enum, 0, &is_sentinel));
  assert(is_sentinel);
  assert(!decode_numeric_datapoint(BDR_TYPE_U16, 0.01f, u16_sentinel, 2, val,
                                   raw_enum, 2, &is_sentinel));
  assert(is_sentinel);
  assert(!decode_numeric_datapoint(BDR_TYPE_I16, 0.01f, i16_sentinel, 2, val,
                                   raw_enum, 2, &is_sentinel));
  assert(is_sentinel);
  assert(!decode_numeric_datapoint(BDR_TYPE_U32, 1.0f, u32_sentinel, 4, val,
                                   raw_enum, 4, &is_sentinel));
  assert(is_sentinel);
  assert(!decode_numeric_datapoint(BDR_TYPE_U32, 1.0f, u16_sentinel, 2, val,
                                   raw_enum, 2, &is_sentinel));
  assert(is_sentinel);
  assert(!decode_numeric_datapoint(BDR_TYPE_I32, 1.0f, i32_sentinel, 4, val,
                                   raw_enum, 4, &is_sentinel));
  assert(is_sentinel);
  assert(!decode_numeric_datapoint(BDR_TYPE_ENUM, 1.0f, u16_sentinel, 2, val,
                                   raw_enum, 2, &is_sentinel));
  assert(is_sentinel);
  // Wire-length mismatch must NOT be treated as an invalid/unset sentinel
  assert(!decode_numeric_datapoint(BDR_TYPE_I16, 0.01f, u8_sentinel, 1, val,
                                   raw_enum, 2, &is_sentinel));
  assert(!is_sentinel);
  assert(!decode_numeric_datapoint(BDR_TYPE_U32, 1.0f, u16_sentinel, 2, val,
                                   raw_enum, 4, &is_sentinel));
  assert(!is_sentinel);

  // Signed -1 (0xFFFFFFFF) min/max bounds from 0x502B must be recognized for writable limits
  assert(!has_descriptor_limits(0xFFFFFFFFUL, 0xFFFFFFFFUL, true));
  assert(!has_descriptor_limits(0xFFFFFFFFUL, 0xFFFFFFFFUL, false));
  assert(has_descriptor_limits(static_cast<uint32_t>(static_cast<int32_t>(-20)),
                               0xFFFFFFFFUL, true));
  assert(has_descriptor_limits(0xFFFFFFFFUL, 10UL, true));
  assert(!has_descriptor_limits(0UL, 0xFFFFFFFFUL, false));
  assert(!has_descriptor_limits(0xFFFFFFFFUL, 10UL, false));
  assert(has_descriptor_limits(0UL, 10UL, false));

  // Encode 1-byte and 2-byte enums (HIGH-07)
  std::vector<uint8_t> encoded;
  assert(encode_enum_datapoint(3, 1, encoded));
  assert(encoded.size() == 1 && encoded[0] == 3);
  assert(encode_enum_datapoint(3, 2, encoded));
  assert(encoded.size() == 2 && encoded[0] == 3 && encoded[1] == 0);
  assert(encode_enum_datapoint(300, 0, encoded));
  assert(encoded.size() == 2 && encoded[0] == 0x2C && encoded[1] == 0x01);
  assert(!encode_enum_datapoint(0xFFFF, 2, encoded));  // 0xFFFF sentinel rejected
}

void test_visible_string_and_utf8_truncate() {
  // Valid ASCII & UTF-8 (Polish, French, German)
  assert(utf8_safe_truncate_len("Salon", 10) == 5);
  // "Piętro" = 'P'(1) 'i'(1) 'ę'(2: C4 99) 't'(1) 'r'(1) 'o'(1) = 7 bytes
  std::string pl = "Pi\xC4\x99tro";
  assert(pl.size() == 7);
  assert(utf8_safe_truncate_len(pl, 3) == 2);  // Must not cut inside 'ę'
  assert(utf8_safe_truncate_len(pl, 4) == 4);  // Includes full 'ę'
  assert(utf8_safe_truncate_len(pl, 20) == 7);

  // "Küche" = 'K'(1) 'ü'(2: C3 BC) 'c'(1) 'h'(1) 'e'(1) = 6 bytes
  std::string de = "K\xC3\xBC" "che";
  assert(utf8_safe_truncate_len(de, 2) == 1);
  assert(utf8_safe_truncate_len(de, 3) == 3);

  // "Chaudière" = "Chaudi"(6) + 'è'(2: C3 A8) + "re"(2) = 10 bytes
  std::string fr = "Chaudi\xC3\xA8re";
  assert(utf8_safe_truncate_len(fr, 7) == 6);
  assert(utf8_safe_truncate_len(fr, 8) == 8);

  // Control characters and invalid UTF-8 rejected
  assert(utf8_safe_truncate_len("Bad\nName", 10) == 0);
  assert(utf8_safe_truncate_len("Bad\x01Name", 10) == 0);
  assert(utf8_safe_truncate_len("Bad\xC3Name", 10) == 0);

  // decode_visible_string: rejects 4-byte binary error word when expected_max_len != 4
  std::string out;
  const uint8_t err_word[4] = {0x41, 0x42, 0x43, 0x44};
  assert(!decode_visible_string(err_word, 4, 20, out));
  assert(decode_visible_string(err_word, 4, 4, out));
  assert(out == "ABCD");

  // Null-padded UTF-8 string
  uint8_t padded[10] = {'P', 'i', 0xC4, 0x99, 't', 'r', 'o', 0, 0, 0};
  assert(decode_visible_string(padded, sizeof(padded), 10, out));
  assert(out == pl);
}

void test_time_of_day() {
  std::string out;
  // 6-byte CiA 301 TIME_OF_DAY: 14:30:00 (52,200,000 ms = 0x031C7F00), days = 0
  const uint32_t ms_14_30 = (14UL * 3600UL + 30UL * 60UL) * 1000UL;
  const uint8_t tod_time_only[6] = {
      static_cast<uint8_t>(ms_14_30 & 0xFF),
      static_cast<uint8_t>((ms_14_30 >> 8) & 0xFF),
      static_cast<uint8_t>((ms_14_30 >> 16) & 0xFF),
      static_cast<uint8_t>((ms_14_30 >> 24) & 0xFF),
      0x00,
      0x00,
  };
  assert(decode_time_of_day(tod_time_only, 6, out));
  assert(out == "14:30");

  // With date: 1984-01-02 (1 day since 1984-01-01) at 08:15
  const uint32_t ms_08_15 = (8UL * 3600UL + 15UL * 60UL) * 1000UL;
  const uint8_t tod_with_date[6] = {
      static_cast<uint8_t>(ms_08_15 & 0xFF),
      static_cast<uint8_t>((ms_08_15 >> 8) & 0xFF),
      static_cast<uint8_t>((ms_08_15 >> 16) & 0xFF),
      static_cast<uint8_t>((ms_08_15 >> 24) & 0xFF),
      0x01,
      0x00,
  };
  assert(decode_time_of_day(tod_with_date, 6, out));
  assert(out == "1984-01-02 08:15");

  // Unset all-zero 6-byte CiA 301 TIME_OF_DAY (days = 0, ms = 0) -> "Not set"
  const uint8_t tod_unset[6] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
  assert(decode_time_of_day(tod_unset, 6, out));
  assert(out == "Not set");

  // Modern date at midnight: 2026-11-26 00:00 (15670 days since 1984-01-01, ms = 0)
  const uint16_t days_2026_11_26 = 15670;
  const uint8_t tod_date_midnight[6] = {
      0x00,
      0x00,
      0x00,
      0x00,
      static_cast<uint8_t>(days_2026_11_26 & 0xFF),
      static_cast<uint8_t>((days_2026_11_26 >> 8) & 0xFF),
  };
  assert(decode_time_of_day(tod_date_midnight, 6, out));
  assert(out == "2026-11-26 00:00");

  // Modern date with time & seconds: 2026-11-26 14:15:30
  const uint32_t ms_14_15_30 = (14UL * 3600UL + 15UL * 60UL + 30UL) * 1000UL;
  const uint8_t tod_date_hms[6] = {
      static_cast<uint8_t>(ms_14_15_30 & 0xFF),
      static_cast<uint8_t>((ms_14_15_30 >> 8) & 0xFF),
      static_cast<uint8_t>((ms_14_15_30 >> 16) & 0xFF),
      static_cast<uint8_t>((ms_14_15_30 >> 24) & 0xFF),
      static_cast<uint8_t>(days_2026_11_26 & 0xFF),
      static_cast<uint8_t>((days_2026_11_26 >> 8) & 0xFF),
  };
  assert(decode_time_of_day(tod_date_hms, 6, out));
  assert(out == "2026-11-26 14:15:30");

  // Sentinel 0xFFFFFFFF / 0xFFFF rejected
  const uint8_t tod_sentinel[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
  assert(!decode_time_of_day(tod_sentinel, 6, out));

  // 2-byte fallback
  const uint8_t tod_2b[2] = {6, 45};
  assert(decode_time_of_day(tod_2b, 2, out));
  assert(out == "06:45");

  // Structured parts + encode_time_of_day round-trips
  BdrDateTime parts;
  assert(decode_time_of_day_parts(tod_unset, 6, parts));
  assert(parts.is_unset && !parts.has_date);

  assert(decode_time_of_day_parts(tod_date_hms, 6, parts));
  assert(!parts.is_unset && parts.has_date);
  assert(parts.year == 2026 && parts.month == 11 && parts.day == 26);
  assert(parts.hour == 14 && parts.minute == 15 && parts.second == 30);

  std::vector<uint8_t> encoded;
  assert(encode_time_of_day(2026, 11, 26, 14, 15, 30, encoded));
  assert(encoded.size() == 6);
  assert(std::memcmp(encoded.data(), tod_date_hms, 6) == 0);

  // Leap year round-trip: 2024-02-29 23:59:59
  assert(encode_time_of_day(2024, 2, 29, 23, 59, 59, encoded));
  assert(decode_time_of_day(encoded.data(), encoded.size(), out));
  assert(out == "2024-02-29 23:59:59");

  // Non-leap Feb 29 rejected, pre-1984 rejected, >2163-06-05 rejected
  assert(!encode_time_of_day(2025, 2, 29, 0, 0, 0, encoded));
  assert(!encode_time_of_day(1983, 12, 31, 0, 0, 0, encoded));
  assert(!encode_time_of_day(2163, 6, 6, 0, 0, 0, encoded));
  assert(encode_time_of_day(2163, 6, 5, 0, 0, 0, encoded));
  assert(decode_time_of_day(encoded.data(), encoded.size(), out));
  assert(out == "2163-06-05 00:00");
}

void test_sdo_abort_classification() {
  assert(classify_sdo_abort(SDO_ABORT_OBJECT_NOT_EXIST) ==
         SdoAbortCategory::PERMANENT_UNSUPPORTED);
  assert(classify_sdo_abort(SDO_ABORT_SUBINDEX_NOT_EXIST) ==
         SdoAbortCategory::PERMANENT_UNSUPPORTED);
  assert(classify_sdo_abort(SDO_ABORT_UNSUPPORTED_ACCESS) ==
         SdoAbortCategory::AUTH_OR_ACCESS_DENIED);
  assert(classify_sdo_abort(SDO_ABORT_TYPE_MISMATCH) ==
         SdoAbortCategory::GET_LIST_INCOMPATIBLE);
  assert(classify_sdo_abort(SDO_ABORT_TIMEOUT) ==
         SdoAbortCategory::TRANSIENT_ERROR);
  assert(classify_sdo_abort(SDO_ABORT_GENERAL_ERROR) ==
         SdoAbortCategory::TRANSIENT_ERROR);
}

void test_direct_channel_transport() {
  DirectChannelTransport tr;
  tr.reserve_buffers();

  // 1) Multi-fragment TX (30-byte payload -> 33-byte frame -> 2 chunks: 0x00 (19B) + 0xFF (14B))
  std::vector<uint8_t> payload(30, 0x42);
  uint8_t pkt[1 + DIRECT_TX_MAX_CHUNK_DATA];
  size_t pkt_len = 0;

  assert(tr.begin_tx(payload.data(), payload.size(), pkt, pkt_len));
  assert(tr.is_tx_in_progress());
  assert(pkt_len == 20);
  assert(pkt[0] == 0x00);

  // HIGH-06: Reject concurrent begin_tx while tx_in_progress is true
  uint8_t dummy_pkt[1 + DIRECT_TX_MAX_CHUNK_DATA];
  size_t dummy_len = 0;
  assert(!tr.begin_tx(payload.data(), payload.size(), dummy_pkt, dummy_len));

  // Feed chunk 1 into RX side as well
  const uint8_t *rx_payload = nullptr;
  size_t rx_payload_len = 0;
  uint16_t rx_crc = 0, calc_crc = 0;
  bool stale = false;
  assert(tr.feed_rx_segment(pkt, pkt_len, 100, rx_payload, rx_payload_len,
                            rx_crc, calc_crc, stale) ==
         RxSegmentStatus::INCOMPLETE);
  assert(tr.is_rx_busy(150));

  // Second (final) TX chunk
  assert(tr.next_tx_fragment(pkt, pkt_len));
  assert(pkt_len == 15);
  assert(pkt[0] == SEGMENT_FINAL);
  assert(!tr.next_tx_fragment(dummy_pkt, dummy_len));
  assert(!tr.is_tx_in_progress());

  // Feed final chunk into RX side -> FRAME_READY with exact 30-byte inner payload
  assert(tr.feed_rx_segment(pkt, pkt_len, 120, rx_payload, rx_payload_len,
                            rx_crc, calc_crc, stale) ==
         RxSegmentStatus::FRAME_READY);
  assert(!tr.is_rx_busy(150));
  assert(rx_payload_len == payload.size());
  assert(std::memcmp(rx_payload, payload.data(), payload.size()) == 0);

  // Large >2 kB RX frame (e.g. ~2.3 kB 0x502B descriptor block with 150 entries)
  std::vector<uint8_t> big_payload(2300);
  for (size_t i = 0; i < big_payload.size(); i++) {
    big_payload[i] = static_cast<uint8_t>((i * 7 + 3) & 0xFF);
  }
  std::vector<uint8_t> big_frame;
  wrap_direct_channel_frame_into(big_payload.data(), big_payload.size(),
                                 big_frame);
  size_t off = 0;
  uint8_t seg_idx = 0;
  uint32_t ts = 200;
  while (off < big_frame.size()) {
    size_t rem = big_frame.size() - off;
    bool is_last = (rem <= DIRECT_TX_MAX_CHUNK_DATA);
    size_t chunk = is_last ? rem : DIRECT_TX_MAX_CHUNK_DATA;
    uint8_t seg_pkt[1 + DIRECT_TX_MAX_CHUNK_DATA];
    seg_pkt[0] = is_last ? SEGMENT_FINAL : seg_idx++;
    std::memcpy(&seg_pkt[1], big_frame.data() + off, chunk);
    off += chunk;
    auto st = tr.feed_rx_segment(seg_pkt, chunk + 1, ts, rx_payload,
                                 rx_payload_len, rx_crc, calc_crc, stale);
    ts += 10;
    if (is_last) {
      assert(st == RxSegmentStatus::FRAME_READY);
      assert(rx_payload_len == big_payload.size());
      assert(std::memcmp(rx_payload, big_payload.data(), big_payload.size()) ==
             0);
    } else {
      assert(st == RxSegmentStatus::INCOMPLETE);
    }
  }
}

void test_snapshot_auth_level_filtering() {
  assert(!is_snapshot_subindex_for_auth_level(0, 5));
  assert(!is_snapshot_subindex_for_auth_level(16, 5));
  assert(!is_snapshot_subindex_for_auth_level(1, 0));

  // auth_level 1: only 1, 6, 11
  for (uint8_t s = 1; s <= 15; s++) {
    bool expected = (s == 1 || s == 6 || s == 11);
    assert(is_snapshot_subindex_for_auth_level(s, 1) == expected);
  }
  // auth_level 3: 1..3, 6..8, 11..13 (9 of 15)
  int count_l3 = 0;
  for (uint8_t s = 1; s <= 15; s++) {
    if (is_snapshot_subindex_for_auth_level(s, 3)) {
      count_l3++;
    }
  }
  assert(count_l3 == 9);
  assert(!is_snapshot_subindex_for_auth_level(4, 3));
  assert(!is_snapshot_subindex_for_auth_level(5, 3));
  assert(is_snapshot_subindex_for_auth_level(4, 4));
  assert(!is_snapshot_subindex_for_auth_level(5, 4));
  assert(is_snapshot_subindex_for_auth_level(15, 5));
}

void test_rx_watchdog_calculation() {
  // No active poll groups -> disabled (0)
  assert(compute_rx_watchdog_ms(0) == 0);
  // Fast polling clamps to minimum 180 s
  assert(compute_rx_watchdog_ms(5000) == RX_WATCHDOG_MIN_MS);
  assert(compute_rx_watchdog_ms(10000) == RX_WATCHDOG_MIN_MS);
  assert(compute_rx_watchdog_ms(30000) == RX_WATCHDOG_MIN_MS);
  // Slower polling scales to 4 * interval + 30 s
  assert(compute_rx_watchdog_ms(60000) == 270000UL);
  assert(compute_rx_watchdog_ms(300000) == 1230000UL);
  // Overflow cap for very large intervals
  assert(compute_rx_watchdog_ms(3600000) == 3630000UL);
}

void test_known_supported_datapoint_guard() {
  // Any datapoint that previously succeeded is always known-supported
  assert(is_known_supported_datapoint(true, 0, 1));
  assert(is_known_supported_datapoint(true, 5, 1));

  // Level 1..auth_level datapoints advertised in 0x502B are known-supported even before first read
  assert(is_known_supported_datapoint(false, 1, 1));
  assert(is_known_supported_datapoint(false, 1, 3));
  assert(is_known_supported_datapoint(false, 3, 3));

  // Undiscovered (level 0) or above configured auth_level are not known-supported
  assert(!is_known_supported_datapoint(false, 0, 3));
  assert(!is_known_supported_datapoint(false, 4, 3));
  assert(!is_known_supported_datapoint(false, 1, 0));

  assert(MAX_CONSECUTIVE_UNSUPPORTED == 3);
  assert(MAX_CONSECUTIVE_UNSUPPORTED_DISCOVERED == 10);
  assert(KNOWN_DATAPOINT_ABORT_LOG_INTERVAL == 30);

  // Tier 1: Write-only (0x06010001) disables read polling immediately (1 strike),
  // regardless of ever_succeeded or 0x502B presence (writes remain enabled).
  assert(compute_unsupported_strike_limit(false, 0, 4, SDO_ABORT_WRITE_ONLY) ==
         1);
  assert(compute_unsupported_strike_limit(false, 1, 4, SDO_ABORT_WRITE_ONLY) ==
         1);
  assert(compute_unsupported_strike_limit(true, 1, 4, SDO_ABORT_WRITE_ONLY) ==
         1);

  // Tier 2: Previously succeeded datapoints never auto-skip (limit 0) on non-write-only aborts
  assert(compute_unsupported_strike_limit(true, 0, 1,
                                          SDO_ABORT_OBJECT_NOT_EXIST) == 0);
  assert(compute_unsupported_strike_limit(true, 2, 4,
                                          SDO_ABORT_SUBINDEX_NOT_EXIST) == 0);
  assert(compute_unsupported_strike_limit(true, 1, 4,
                                          SDO_ABORT_UNSUPPORTED_ACCESS) == 0);

  // Tier 3: Advertised in 0x502B at <= auth_level, never succeeded -> 10 strikes
  assert(compute_unsupported_strike_limit(false, 1, 1,
                                          SDO_ABORT_OBJECT_NOT_EXIST) == 10);
  assert(compute_unsupported_strike_limit(false, 3, 4,
                                          SDO_ABORT_SUBINDEX_NOT_EXIST) == 10);
  assert(compute_unsupported_strike_limit(false, 4, 4,
                                          SDO_ABORT_UNSUPPORTED_ACCESS) == 10);

  // Tier 4: Unknown (not in 0x502B or above auth_level), never succeeded -> 3 strikes
  assert(compute_unsupported_strike_limit(false, 0, 4,
                                          SDO_ABORT_OBJECT_NOT_EXIST) == 3);
  assert(compute_unsupported_strike_limit(false, 4, 3,
                                          SDO_ABORT_OBJECT_NOT_EXIST) == 3);
  assert(compute_unsupported_strike_limit(false, 1, 0,
                                          SDO_ABORT_SUBINDEX_NOT_EXIST) == 3);

  // WARN log rate-limiting for previously succeeded datapoints, including past 255 saturation
  uint8_t strikes = 0;
  uint8_t warn_phase = 0;
  for (uint32_t n = 1; n <= 330; n++) {
    bool warned = advance_known_datapoint_abort_warn(strikes, warn_phase);
    bool expected_warn =
        (n == 1) || ((n % KNOWN_DATAPOINT_ABORT_LOG_INTERVAL) == 0);
    assert(warned == expected_warn);
    assert(strikes == (n < 255 ? static_cast<uint8_t>(n) : 255));
  }
  // Resetting after recovery warns immediately on the next outage's first abort
  strikes = 0;
  warn_phase = 0;
  assert(advance_known_datapoint_abort_warn(strikes, warn_phase));
  assert(strikes == 1 && warn_phase == 1);
}

void test_get_list_batch_sizing() {
  // Auto batch sizing tiers based on largest poll group size
  assert(compute_auto_batch_size(0) == 16);
  assert(compute_auto_batch_size(12) == 16);
  assert(compute_auto_batch_size(24) == 16);
  assert(compute_auto_batch_size(25) == 32);
  assert(compute_auto_batch_size(64) == 32);
  assert(compute_auto_batch_size(65) == 48);
  assert(compute_auto_batch_size(128) == 48);
  assert(compute_auto_batch_size(129) == 64);
  assert(compute_auto_batch_size(250) == 64);

  // Scaled response byte budget (15 B/item, clamped to [240, 1518])
  assert(compute_get_list_response_budget(1) == 240);
  assert(compute_get_list_response_budget(16) == 240);
  assert(compute_get_list_response_budget(32) == 480);
  assert(compute_get_list_response_budget(48) == 720);
  assert(compute_get_list_response_budget(64) == 960);
  assert(compute_get_list_response_budget(100) == 1500);
  assert(compute_get_list_response_budget(120) ==
         GET_LIST_PROTOCOL_MAX_RESPONSE_BYTES);

  // GetList timeout scaling
  assert(compute_get_list_timeout_ms(16) == REQUEST_TIMEOUT_MS);
  assert(compute_get_list_timeout_ms(32) == REQUEST_TIMEOUT_MS);
  assert(compute_get_list_timeout_ms(48) == REQUEST_TIMEOUT_MS + 16UL * 60UL);
  assert(compute_get_list_timeout_ms(100) == REQUEST_TIMEOUT_MS + 68UL * 60UL);
}

void test_poll_coalescing_and_phase_lock() {
  // Lead window: min(10% of interval, 1000 ms)
  assert(compute_coalesce_lead_ms(1000) == 100);
  assert(compute_coalesce_lead_ms(5000) == 500);
  assert(compute_coalesce_lead_ms(10000) == 1000);
  assert(compute_coalesce_lead_ms(60000) == 1000);

  // Initial anchor (0) is always due & coalesceable
  assert(is_poll_group_due(0, 10000, 1000));
  assert(is_poll_group_coalesceable(0, 60000, 1000));

  // Early coalescing within 1000 ms lead window for 60s group
  assert(!is_poll_group_due(1000, 60000, 60500));
  assert(is_poll_group_coalesceable(1000, 60000, 60500));
  assert(!is_poll_group_coalesceable(1000, 60000, 59999));

  // Advance anchor on early coalescing -> next anchor is 500 ms in the future;
  // must NOT underflow or appear due immediately afterwards!
  uint32_t next_anchor = advance_poll_cycle_anchor(1000, 60000, 60500);
  assert(next_anchor == 61000);
  assert(!is_poll_group_due(next_anchor, 60000, 60600));
  assert(!is_poll_group_coalesceable(next_anchor, 60000, 60600));

  // Stale (>2 periods behind) re-anchors cleanly to now
  assert(advance_poll_cycle_anchor(1000, 10000, 30000) == 30000);

  // 32-bit millis() wraparound safety
  uint32_t near_wrap = 0xFFFFFF00U;
  uint32_t before_due = static_cast<uint32_t>(near_wrap + 9999U);
  uint32_t at_due = static_cast<uint32_t>(near_wrap + 10000U);
  uint32_t after_due = static_cast<uint32_t>(near_wrap + 10020U);
  assert(!is_poll_group_due(near_wrap, 10000, before_due));
  assert(is_poll_group_due(near_wrap, 10000, at_due));
  uint32_t wrapped_next =
      advance_poll_cycle_anchor(near_wrap, 10000, after_due);
  assert(wrapped_next == at_due);
  // Exact zero wraparound clamps to 1
  assert(advance_poll_cycle_anchor(0xFFFFD8F0U, 10000, 0x00000010U) == 1U);

  // Simulate 10s, 30s, 60s groups from t=1000ms through t=61000ms
  uint32_t a10 = 0, a30 = 0, a60 = 0;
  auto step = [&](uint32_t now, bool exp10, bool exp30, bool exp60) {
    bool due = is_poll_group_due(a10, 10000, now) ||
               is_poll_group_due(a30, 30000, now) ||
               is_poll_group_due(a60, 60000, now);
    assert(due);
    bool c10 = is_poll_group_coalesceable(a10, 10000, now);
    bool c30 = is_poll_group_coalesceable(a30, 30000, now);
    bool c60 = is_poll_group_coalesceable(a60, 60000, now);
    assert(c10 == exp10 && c30 == exp30 && c60 == exp60);
    if (c10) a10 = advance_poll_cycle_anchor(a10, 10000, now);
    if (c30) a30 = advance_poll_cycle_anchor(a30, 30000, now);
    if (c60) a60 = advance_poll_cycle_anchor(a60, 60000, now);
  };
  step(1000, true, true, true);     // t=0s:  10s + 30s + 60s
  step(11040, true, false, false);  // t=10s (+40ms jitter): 10s
  step(21020, true, false, false);  // t=20s (+20ms jitter): 10s
  step(31050, true, true, false);   // t=30s: 10s + 30s coalesced!
  step(41010, true, false, false);  // t=40s: 10s
  step(51030, true, false, false);  // t=50s: 10s
  step(61025, true, true, true);    // t=60s: 10s + 30s + 60s coalesced!
}

void test_boolean_enum_table() {
  static constexpr EnumEntry kBool01[] = {{0, "Off"}, {1, "On"}};
  static constexpr EnumEntry kBool10[] = {{1, "On"}, {0, "Off"}};
  static constexpr EnumEntry kSingleOne[] = {{1, "OnlyOne"}};
  static constexpr EnumEntry kMulti012[] = {{0, "Off"}, {1, "Heat"}, {2, "Cool"}};
  static constexpr EnumEntry kWith255[] = {
      {0, "None"}, {1, "Gas"}, {255, "Unknown"}};
  static constexpr EnumEntry kZeroTwo[] = {{0, "A"}, {2, "B"}};

  assert(is_boolean_enum_table(kBool01, 2));
  assert(is_boolean_enum_table(kBool10, 2));
  assert(!is_boolean_enum_table(kSingleOne, 1));
  assert(!is_boolean_enum_table(kMulti012, 3));
  assert(!is_boolean_enum_table(kWith255, 3));
  assert(!is_boolean_enum_table(kZeroTwo, 2));
  assert(!is_boolean_enum_table(nullptr, 2));
  assert(!is_boolean_enum_table(kBool01, 0));

  assert(std::strcmp(lookup_enum_label(kMulti012, 3, 1), "Heat") == 0);
  assert(lookup_enum_label(kMulti012, 3, 0xFF) == nullptr);
  assert(std::strcmp(lookup_enum_label(kWith255, 3, 0xFF), "Unknown") == 0);
}

void test_access_denied_reauth_guard() {
  // Granted auth level clamps configured level when lower
  assert(effective_rub_auth_level(4, 0) == 4);
  assert(effective_rub_auth_level(4, 4) == 4);
  assert(effective_rub_auth_level(4, 2) == 2);
  assert(effective_rub_auth_level(2, 4) == 2);

  // First 0x06010000 on known-supported datapoint triggers RUB re-auth
  assert(should_reauth_on_access_denied(true, 0, 4, 4, false, 0));
  assert(should_reauth_on_access_denied(false, 2, 4, 4, false, 0));
  assert(should_reauth_on_access_denied(false, 2, 4, 2, false, 1));

  // Level higher than RUB_ACK granted level does NOT trigger RUB re-auth
  assert(!should_reauth_on_access_denied(false, 3, 4, 2, false, 0));

  // Repeat 0x06010000 on same datapoint after re-auth is blocked
  assert(!should_reauth_on_access_denied(false, 2, 4, 4, true, 0));
  assert(!should_reauth_on_access_denied(true, 2, 4, 4, true, 0));

  // Per-sweep re-auth cap blocks further re-auth storms
  assert(!should_reauth_on_access_denied(true, 2, 4, 4, false,
                                         MAX_ACCESS_DENIED_REAUTHS));
}

void test_matching_get_list_response() {
  // Valid full response (count == expected == 4)
  uint8_t resp[17] = {
      0x02, 0x01, 0x00, 0x00, 0x09, 0x03,  // header
      0x04,                                 // count = 4
      0x01, 0x01, 0x50, 0x1E, 0x00, 0x00, 0x00, 0x02,  // item 0: N1 0x501E:00
      0xE4, 0x00,
  };
  assert(is_matching_get_list_response(true, 4, 0x01, 0x501E, 0x00, resp,
                                       sizeof(resp)));

  // Valid partial response (0 < count < expected)
  resp[6] = 0x02;
  assert(is_matching_get_list_response(true, 4, 0x01, 0x501E, 0x00, resp,
                                       sizeof(resp)));
  resp[6] = 0x01;
  assert(is_matching_get_list_response(true, 4, 0x01, 0x501E, 0x00, resp,
                                       sizeof(resp)));

  // Reject count == 0 and count > expected
  resp[6] = 0x00;
  assert(!is_matching_get_list_response(true, 4, 0x01, 0x501E, 0x00, resp,
                                        sizeof(resp)));
  resp[6] = 0x05;
  assert(!is_matching_get_list_response(true, 4, 0x01, 0x501E, 0x00, resp,
                                        sizeof(resp)));

  // Reject short payload (< 15 bytes), non-GET_LIST active request, or wrong first item
  resp[6] = 0x02;
  assert(!is_matching_get_list_response(true, 4, 0x01, 0x501E, 0x00, resp, 14));
  assert(!is_matching_get_list_response(false, 4, 0x01, 0x501E, 0x00, resp,
                                        sizeof(resp)));
  assert(!is_matching_get_list_response(true, 4, 0x01, 0x501F, 0x00, resp,
                                        sizeof(resp)));
  assert(!is_matching_get_list_response(true, 4, 0x04, 0x501E, 0x00, resp,
                                        sizeof(resp)));
}

void test_time_program() {
  auto pack_switch = [](uint8_t *buf, uint8_t idx, uint16_t temp_tenths,
                        uint8_t activity, uint8_t time_slot) {
    size_t off = 1U + static_cast<size_t>(idx) * 3U;
    uint16_t word = static_cast<uint16_t>((temp_tenths & 0x0FFFU) |
                                          ((activity & 0x0FU) << 12));
    buf[off] = static_cast<uint8_t>(word & 0xFFU);
    buf[off + 1] = static_cast<uint8_t>((word >> 8) & 0xFFU);
    buf[off + 2] = time_slot;
  };

  std::string out;
  BdrTimeProgram prog;

  // Empty schedule (0 switches)
  uint8_t empty_buf[19] = {};
  assert(decode_time_program_parts(empty_buf, sizeof(empty_buf), prog));
  assert(prog.count == 0);
  assert(decode_time_program(empty_buf, sizeof(empty_buf), out));
  assert(out == "Empty");

  // Activity-only schedule: 06:00 2 (slot 36), 22:00 1 (slot 132)
  uint8_t act_buf[19] = {};
  act_buf[0] = 2;
  pack_switch(act_buf, 0, 0, 2, 36);
  pack_switch(act_buf, 1, 0, 1, 132);
  assert(decode_time_program_parts(act_buf, sizeof(act_buf), prog));
  assert(prog.count == 2);
  assert(prog.switches[0].hour == 6 && prog.switches[0].minute == 0 &&
         prog.switches[0].activity == 2 && prog.switches[0].temp_tenths == 0);
  assert(prog.switches[1].hour == 22 && prog.switches[1].minute == 0 &&
         prog.switches[1].activity == 1 && prog.switches[1].temp_tenths == 0);
  assert(decode_time_program(act_buf, sizeof(act_buf), out));
  assert(out == "06:00 2, 22:00 1");

  // Schedule with explicit temperatures (whole drops .0, fractional keeps .5)
  uint8_t temp_buf[19] = {};
  temp_buf[0] = 2;
  pack_switch(temp_buf, 0, 215, 5, 39);
  pack_switch(temp_buf, 1, 180, 0, 136);
  assert(decode_time_program(temp_buf, sizeof(temp_buf), out));
  assert(out == "06:30 5 21.5, 22:40 0 18");

  // All 6 switches including 0x0FFF sentinel temp and 24:00 (slot 144)
  uint8_t full_buf[19] = {};
  full_buf[0] = 6;
  pack_switch(full_buf, 0, 0x0FFF, 0, 0);    // 00:00 0 (sentinel temp ignored)
  pack_switch(full_buf, 1, 200, 1, 36);      // 06:00 1 20
  pack_switch(full_buf, 2, 0, 3, 72);        // 12:00 3
  pack_switch(full_buf, 3, 215, 5, 102);     // 17:00 5 21.5
  pack_switch(full_buf, 4, 550, 1, 132);     // 22:00 1 55
  pack_switch(full_buf, 5, 0, 0, 144);       // 24:00 0
  assert(decode_time_program(full_buf, sizeof(full_buf), out));
  assert(out ==
         "00:00 0, 06:00 1 20, 12:00 3, 17:00 5 21.5, 22:00 1 55, 24:00 0");
  assert(out.size() < 128);

  // Reject invalid lengths, null pointer, count > 6, and time_slot > 144
  assert(!decode_time_program(nullptr, 19, out));
  assert(!decode_time_program(empty_buf, 4, out));
  assert(!decode_time_program(empty_buf, 18, out));
  uint8_t too_long[20] = {};
  assert(!decode_time_program(too_long, sizeof(too_long), out));

  uint8_t bad_count[19] = {};
  bad_count[0] = 7;
  assert(!decode_time_program(bad_count, sizeof(bad_count), out));
  bad_count[0] = 0xFF;
  assert(!decode_time_program(bad_count, sizeof(bad_count), out));

  uint8_t bad_time[19] = {};
  bad_time[0] = 1;
  pack_switch(bad_time, 0, 0, 2, 145);
  assert(!decode_time_program(bad_time, sizeof(bad_time), out));

  // --- Parser & Read-Modify-Write Encoder tests ---
  BdrTimeProgram parsed;
  bool has_temp[TIME_PROGRAM_MAX_SWITCHES] = {};
  std::vector<uint8_t> encoded;

  // Empty & whitespace
  assert(parse_time_program("Empty", parsed, has_temp));
  assert(parsed.count == 0);
  assert(parse_time_program("   ", parsed, has_temp));
  assert(parsed.count == 0);

  // Unsorted input is chronologically sorted; H:MM and optional °C accepted; bounds 10..75 accepted
  assert(parse_time_program("22:00 0 10.0, 6:00 1 75, 15:30 5 22.5°C, 24:00 0",
                            parsed, has_temp));
  assert(parsed.count == 4);
  assert(parsed.switches[0].hour == 6 && parsed.switches[0].minute == 0 &&
         parsed.switches[0].activity == 1 && parsed.switches[0].temp_tenths == 750 &&
         has_temp[0]);
  assert(parsed.switches[1].hour == 15 && parsed.switches[1].minute == 30 &&
         parsed.switches[1].activity == 5 && parsed.switches[1].temp_tenths == 225 &&
         has_temp[1]);
  assert(parsed.switches[2].hour == 22 && parsed.switches[2].minute == 0 &&
         parsed.switches[2].activity == 0 && parsed.switches[2].temp_tenths == 100 &&
         has_temp[2]);
  assert(parsed.switches[3].hour == 24 && parsed.switches[3].minute == 0 &&
         parsed.switches[3].activity == 0 && !has_temp[3]);

  // Reject out-of-range temperatures (< 10 or > 75), non-10-min times, duplicates, >6 items, bad activity
  assert(!parse_time_program("06:00 0 9.9", parsed, has_temp));
  assert(!parse_time_program("06:00 0 0", parsed, has_temp));
  assert(!parse_time_program("06:00 0 75.1", parsed, has_temp));
  assert(!parse_time_program("06:00 0 80", parsed, has_temp));
  assert(!parse_time_program("06:05 0 50", parsed, has_temp));
  assert(!parse_time_program("24:10 0 50", parsed, has_temp));
  assert(!parse_time_program("06:00 16 50", parsed, has_temp));
  assert(!parse_time_program("06:00 0 50, 06:00 1 55", parsed, has_temp));
  assert(!parse_time_program("06:00 0 50,", parsed, has_temp));
  assert(!parse_time_program(
      "01:00 0, 02:00 1, 03:00 0, 04:00 1, 05:00 0, 06:00 1, 07:00 0", parsed,
      has_temp));

  // RMW encoder requires a 19-byte prior read buffer
  assert(parse_time_program("06:00 0, 15:00 1", parsed, has_temp));
  assert(!encode_time_program(nullptr, 19, parsed, has_temp, encoded));
  assert(!encode_time_program(empty_buf, 18, parsed, has_temp, encoded));

  // RMW preserves cached temperatures for omitted temps and leaves untouched trailing slots intact
  uint8_t prev_dhw[19] = {};
  prev_dhw[0] = 4;
  pack_switch(prev_dhw, 0, 500, 0, 36);   // 06:00 0 50
  pack_switch(prev_dhw, 1, 550, 1, 90);   // 15:00 1 55
  pack_switch(prev_dhw, 2, 500, 0, 102);  // 17:00 0 50
  pack_switch(prev_dhw, 3, 550, 1, 132);  // 22:00 1 55
  prev_dhw[16] = 0xAA;  // sentinel trailing bytes in unused slot 5
  prev_dhw[17] = 0xBB;
  prev_dhw[18] = 0xCC;

  // Shrink from 4 -> 2 switches without specifying temps: preserves 50 and 55 + trailing slots 2..5
  assert(parse_time_program("07:00 0, 18:00 1", parsed, has_temp));
  assert(encode_time_program(prev_dhw, sizeof(prev_dhw), parsed, has_temp,
                             encoded));
  assert(encoded.size() == 19);
  assert(encoded[0] == 2);
  assert(encoded[7] == prev_dhw[7] && encoded[8] == prev_dhw[8] &&
         encoded[9] == prev_dhw[9]);  // slot 2 untouched
  assert(encoded[16] == 0xAA && encoded[17] == 0xBB &&
         encoded[18] == 0xCC);        // slot 5 untouched
  assert(decode_time_program(encoded.data(), encoded.size(), out));
  assert(out == "07:00 0 50, 18:00 1 55");

  // Explicit Custom activity temp (act=5, 22.5°C) overrides; unseen act without temp stays 0
  assert(parse_time_program("06:00 1, 18:00 5 22.5, 22:00 2", parsed, has_temp));
  assert(encode_time_program(prev_dhw, sizeof(prev_dhw), parsed, has_temp,
                             encoded));
  assert(decode_time_program(encoded.data(), encoded.size(), out));
  assert(out == "06:00 1 55, 18:00 5 22.5, 22:00 2");

  // Identical edit produces byte-for-byte identical buffer (enables no-op write skip)
  assert(parse_time_program("06:00 0 50, 15:00 1 55, 17:00 0 50, 22:00 1 55",
                            parsed, has_temp));
  assert(encode_time_program(prev_dhw, sizeof(prev_dhw), parsed, has_temp,
                             encoded));
  assert(std::memcmp(encoded.data(), prev_dhw, 19) == 0);
}

void test_snapshot_timeout_and_retries() {
  assert(SNAPSHOT_DESCRIPTOR_TIMEOUT_MS == 12000);
  assert(SNAPSHOT_MAX_RETRIES == 2);
  assert(compute_snapshot_request_timeout_ms(INDEX_AP_MENU_DESCRIPTOR) ==
         12000);
  assert(compute_snapshot_request_timeout_ms(INDEX_CAN_VENDOR_ID) ==
         REQUEST_TIMEOUT_MS);
  assert(compute_snapshot_request_timeout_ms(INDEX_DEVICE_INFO) ==
         REQUEST_TIMEOUT_MS);
  assert(compute_snapshot_request_timeout_ms(INDEX_AP_MENU_SUPPORTED_STRUCT) ==
         REQUEST_TIMEOUT_MS);
  assert(compute_snapshot_request_timeout_ms(INDEX_AP_MENU_USED_STRUCT) ==
         REQUEST_TIMEOUT_MS);
}

void test_hub_config_and_write_policy() {
  HubConfig cfg;
  assert(cfg.get_default_node_id() == 0x01);
  assert(cfg.get_auth_level() == 1);
  assert(cfg.get_max_write_level() == 1);
  assert(cfg.get_batch_size() == 0);
  assert(!cfg.get_has_pin());
  cfg.set_default_node_id(4);
  cfg.set_batch_size(32);
  cfg.set_pin(123456);
  assert(cfg.get_default_node_id() == 4);
  assert(cfg.get_batch_size() == 32);
  assert(cfg.get_has_pin() && cfg.get_pin() == 123456);

  // Default policy (auth_level=1, max_write_level=1)
  assert(is_write_level_allowed(1, 1, 1));
  assert(is_write_level_allowed(0, 1, 1));  // old firmware without 0x502B; boiler enforces L1
  assert(!is_write_level_allowed(2, 1, 1));
  assert(!is_write_level_allowed(3, 1, 1));
  assert(!is_write_level_allowed(4, 1, 1));

  // Elevated read-only monitoring (auth_level=3, max_write_level=1)
  assert(is_write_level_allowed(1, 3, 1));   // L1 write still allowed
  assert(!is_write_level_allowed(2, 3, 1));  // L2 write blocked
  assert(!is_write_level_allowed(3, 3, 1));  // L3 write blocked
  assert(!is_write_level_allowed(4, 3, 1));  // L4 write blocked
  assert(!is_write_level_allowed(0, 3, 1));  // unknown/unverified level fail-closed

  // Pure read-only mode (max_write_level=0)
  cfg.set_max_write_level(0);
  assert(cfg.get_max_write_level() == 0);
  assert(!is_write_level_allowed(1, 1, 0));
  assert(!is_write_level_allowed(0, 1, 0));

  // Raised write policy (e.g. local C++ override auth_level=3, max_write_level=3)
  cfg.set_auth_level(3);
  cfg.set_max_write_level(3);
  assert(cfg.get_auth_level() == 3);
  assert(cfg.get_max_write_level() == 3);
  assert(is_write_level_allowed(1, 3, 3));
  assert(is_write_level_allowed(2, 3, 3));
  assert(is_write_level_allowed(3, 3, 3));
  assert(is_write_level_allowed(0, 3, 3));
  assert(!is_write_level_allowed(4, 3, 3));
}

}  // namespace

int main() {
  test_crc16_and_framing();
  test_tea_cipher();
  test_numeric_codecs_and_bounds();
  test_visible_string_and_utf8_truncate();
  test_time_of_day();
  test_time_program();
  test_sdo_abort_classification();
  test_direct_channel_transport();
  test_snapshot_auth_level_filtering();
  test_snapshot_timeout_and_retries();
  test_rx_watchdog_calculation();
  test_known_supported_datapoint_guard();
  test_get_list_batch_sizing();
  test_poll_coalescing_and_phase_lock();
  test_boolean_enum_table();
  test_access_denied_reauth_guard();
  test_matching_get_list_response();
  test_hub_config_and_write_policy();
  std::printf("All bdr_protocol & bdr_transport unit tests passed!\n");
  return 0;
}
