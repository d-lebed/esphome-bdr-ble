#include "bdr_ble_text.h"
#include "../bdr_protocol.h"

#include <cstring>
#include <vector>

namespace esphome::bdr_ble {

void BdrBleText::control(const std::string &value) {
  if (this->parent_ == nullptr || this->max_len_ == 0) {
    return;
  }
  uint8_t resolved_node = (this->node_id_ == 0xFF)
                              ? this->parent_->get_default_node_id()
                              : this->node_id_;

  if (this->data_type_ == BDR_TYPE_TIME_PROGRAM) {
    uint8_t prev_raw[TIME_PROGRAM_PAYLOAD_LEN] = {};
    if (!this->parent_->get_cached_time_program(
            resolved_node, this->index_, static_cast<uint8_t>(this->sub_index_),
            prev_raw)) {
      ESP_LOGW(TAG,
               "Rejecting TimeProgram write for 0x%04X:%02X before initial read from boiler",
               this->index_, static_cast<unsigned>(this->sub_index_));
      if (this->has_state()) {
        this->publish_state(this->state);
      }
      return;
    }

    BdrTimeProgram parsed;
    bool has_temp[TIME_PROGRAM_MAX_SWITCHES] = {};
    if (!parse_time_program(value, parsed, has_temp)) {
      ESP_LOGW(TAG,
               "Rejecting invalid TimeProgram input for 0x%04X:%02X: '%s' "
               "(expected 'HH:MM <act> [<10..75>]' up to 6 entries on 10-min steps, or 'Empty')",
               this->index_, static_cast<unsigned>(this->sub_index_),
               value.c_str());
      if (this->has_state()) {
        this->publish_state(this->state);
      }
      return;
    }

    std::vector<uint8_t> bytes;
    if (!encode_time_program(prev_raw, TIME_PROGRAM_PAYLOAD_LEN, parsed,
                             has_temp, bytes)) {
      ESP_LOGW(TAG, "Failed to encode TimeProgram write for 0x%04X:%02X",
               this->index_, static_cast<unsigned>(this->sub_index_));
      if (this->has_state()) {
        this->publish_state(this->state);
      }
      return;
    }

    // Skip BLE write if the resulting 19-byte schedule is byte-identical to boiler state
    if (bytes.size() == TIME_PROGRAM_PAYLOAD_LEN &&
        std::memcmp(bytes.data(), prev_raw, TIME_PROGRAM_PAYLOAD_LEN) == 0) {
      ESP_LOGD(TAG, "TimeProgram 0x%04X:%02X unchanged; skipping BLE write",
               this->index_, static_cast<unsigned>(this->sub_index_));
      if (this->has_state()) {
        this->publish_state(this->state);
      }
      return;
    }

    if (!this->parent_->queue_write_datapoint(
            resolved_node, this->index_,
            static_cast<uint8_t>(this->sub_index_), bytes)) {
      ESP_LOGW(TAG, "Write for 0x%04X:%02X rejected (BLE not connected)",
               this->index_, static_cast<unsigned>(this->sub_index_));
      if (this->has_state()) {
        this->publish_state(this->state);
      }
    }
    return;
  }

  size_t copy_len = utf8_safe_truncate_len(value, this->max_len_);
  if (!value.empty() && copy_len == 0) {
    ESP_LOGW(TAG,
             "Rejecting text write for 0x%04X:%02X containing invalid UTF-8 or control characters",
             this->index_, static_cast<unsigned>(this->sub_index_));
    return;
  }

  std::vector<uint8_t> bytes(this->max_len_, 0x00);
  if (copy_len > 0) {
    std::memcpy(bytes.data(), value.data(), copy_len);
  }

  if (!this->parent_->queue_write_datapoint(
          resolved_node, this->index_,
          static_cast<uint8_t>(this->sub_index_), bytes)) {
    ESP_LOGW(TAG, "Write for 0x%04X:%02X rejected (BLE not connected)",
             this->index_, static_cast<unsigned>(this->sub_index_));
  }
}

}  // namespace esphome::bdr_ble
