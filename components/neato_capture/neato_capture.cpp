#include "neato_capture.h"

#include "esphome/core/hal.h"
#include "esphome/core/log.h"

#include <cstdio>

namespace esphome {
namespace neato_capture {

static const char *const TAG = "neato_capture";

void NeatoCaptureComponent::dump_config() { ESP_LOGCONFIG(TAG, "Neato ESP32 capture bridge"); }

void NeatoCaptureComponent::start() {
  if (this->active_)
    return;
  ESP_LOGI(TAG, "starting ESP32-owned capture");
  this->active_ = true;
  this->seq_ = 0;
  this->group_start_ms_ = 0;
  this->frame_count_ = 0;
  this->frames_json_.clear();
  this->ready_payload_.clear();
}

void NeatoCaptureComponent::stop() {
  if (!this->active_)
    return;
  ESP_LOGI(TAG, "stopping ESP32-owned capture");
  if (this->frame_count_ > 0 && this->ready_payload_.empty())
    this->seal_group_();
  this->active_ = false;
}

void NeatoCaptureComponent::capture_frame(const std::string &command, const std::string &raw) {
  if (!this->active_)
    return;
  if (!this->ready_payload_.empty()) {
    ESP_LOGW(TAG, "dropping frame while previous payload waits to upload");
    return;
  }
  this->append_frame_(command, raw);
  if (command == "GetLDSScan" || this->frame_count_ >= 8)
    this->seal_group_();
}

std::string NeatoCaptureComponent::take_payload() {
  std::string payload;
  payload.swap(this->ready_payload_);
  return payload;
}

std::string NeatoCaptureComponent::escape_json_(const std::string &value) {
  std::string out;
  out.reserve(value.size() + 16);
  for (char ch : value) {
    switch (ch) {
      case '\\':
        out += "\\\\";
        break;
      case '"':
        out += "\\\"";
        break;
      case '\b':
        out += "\\b";
        break;
      case '\f':
        out += "\\f";
        break;
      case '\n':
        out += "\\n";
        break;
      case '\r':
        out += "\\r";
        break;
      case '\t':
        out += "\\t";
        break;
      default:
        if (static_cast<unsigned char>(ch) < 0x20) {
          char buf[7];
          snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned char>(ch));
          out += buf;
        } else {
          out += ch;
        }
        break;
    }
  }
  return out;
}

void NeatoCaptureComponent::append_frame_(const std::string &command, const std::string &raw) {
  const uint32_t now_ms = millis();
  if (this->frame_count_ == 0) {
    this->group_start_ms_ = now_ms;
    this->frames_json_.clear();
  } else {
    this->frames_json_ += ",";
  }
  this->frames_json_ += "{\"command\":\"";
  this->frames_json_ += this->escape_json_(command);
  this->frames_json_ += "\",\"received_ms\":";
  this->frames_json_ += std::to_string(now_ms);
  this->frames_json_ += ",\"raw\":\"";
  this->frames_json_ += this->escape_json_(raw);
  this->frames_json_ += "\"}";
  this->frame_count_++;
}

void NeatoCaptureComponent::seal_group_() {
  if (this->frame_count_ == 0)
    return;
  this->seq_++;
  this->ready_payload_ = "{\"seq\":";
  this->ready_payload_ += std::to_string(this->seq_);
  this->ready_payload_ += ",\"stamp_ms\":";
  this->ready_payload_ += std::to_string(this->group_start_ms_);
  this->ready_payload_ += ",\"frames\":[";
  this->ready_payload_ += this->frames_json_;
  this->ready_payload_ += "]}";
  this->frames_json_.clear();
  this->frame_count_ = 0;
}

}  // namespace neato_capture
}  // namespace esphome
