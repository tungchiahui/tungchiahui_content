#include <cmath>
#include <vector>
#include "hardware_interface/system_interface.hpp"
#include "pluginlib/class_list_macros.hpp"
#include "wheel_demo/model.hpp"

namespace wheel_demo {
using Callback = hardware_interface::CallbackReturn;
using Result = hardware_interface::return_type;

class WheelSystem final : public hardware_interface::SystemInterface {
public:
  Callback on_init(const hardware_interface::HardwareInfo & info) override {
    if (hardware_interface::SystemInterface::on_init(info) != Callback::SUCCESS ||
        info_.joints.size() != 4) {
      return Callback::ERROR;
    }
    for (const auto & j : info_.joints) {
      if (j.command_interfaces.size() != 1 ||
          j.command_interfaces[0].name != "velocity" ||
          j.state_interfaces.size() != 2 ||
          j.state_interfaces[0].name != "position" ||
          j.state_interfaces[1].name != "velocity") {
        return Callback::ERROR;
      }
    }
    return Callback::SUCCESS;
  }

  std::vector<hardware_interface::StateInterface>
  export_state_interfaces() override {
    std::vector<hardware_interface::StateInterface> out;
    for (std::size_t i = 0; i < 4; ++i) {
      const auto & name = info_.joints[i].name;
      out.emplace_back(name, "position", &model_.position[i]);
      out.emplace_back(name, "velocity", &model_.velocity[i]);
    }
    return out;
  }

  std::vector<hardware_interface::CommandInterface>
  export_command_interfaces() override {
    std::vector<hardware_interface::CommandInterface> out;
    for (std::size_t i = 0; i < 4; ++i) {
      out.emplace_back(info_.joints[i].name, "velocity", &model_.command[i]);
    }
    return out;
  }

  Callback on_activate(const rclcpp_lifecycle::State &) override {
    model_.stop();
    active_ = true;
    return Callback::SUCCESS;
  }

  Callback on_deactivate(const rclcpp_lifecycle::State &) override {
    active_ = false;
    model_.stop();
    return Callback::SUCCESS;
  }

  Result read(const rclcpp::Time &, const rclcpp::Duration & period) override {
    if (active_ && period.seconds() > 0.0) {
      model_.read(period.seconds());
    }
    return Result::OK;
  }

  Result write(const rclcpp::Time &, const rclcpp::Duration &) override {
    if (!active_) return Result::OK;
    for (double v : model_.command) {
      if (!std::isfinite(v)) {
        model_.stop();
        return Result::ERROR;
      }
    }
    model_.write();
    return Result::OK;
  }

private:
  Model model_{};
  bool active_{false};
};
}  // namespace wheel_demo

PLUGINLIB_EXPORT_CLASS(wheel_demo::WheelSystem, hardware_interface::SystemInterface)
