#pragma once

#include "esphome/core/component.h"

#include <string>

namespace esphome {
namespace neato_capture {

class NeatoCaptureComponent : public Component {
 public:
  void setup() override {}
  void dump_config() override;

  void start();
  void stop();
  bool is_active() const { return this->active_; }

  void capture_frame(const std::string &command, const std::string &raw);
  bool has_payload() const { return !this->ready_payload_.empty(); }
  std::string take_payload();

 protected:
  static std::string escape_json_(const std::string &value);
  void append_frame_(const std::string &command, const std::string &raw);
  void seal_group_();

  bool active_{false};
  uint32_t seq_{0};
  uint32_t group_start_ms_{0};
  uint32_t frame_count_{0};
  std::string frames_json_;
  std::string ready_payload_;
};

}  // namespace neato_capture
}  // namespace esphome
