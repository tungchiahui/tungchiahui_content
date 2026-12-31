#include <array>
#include <memory>
#include <string>
#include "controller_interface/controller_interface.hpp"
#include "geometry_msgs/msg/twist.hpp"
#include "pluginlib/class_list_macros.hpp"
#include "realtime_tools/realtime_buffer.hpp"
#include "wheel_demo/mecanum.hpp"

namespace wheel_demo {
using Callback = controller_interface::CallbackReturn;
using Config = controller_interface::InterfaceConfiguration;
using Mode = controller_interface::interface_configuration_type;
using Twist = geometry_msgs::msg::Twist;

class MecanumController final : public controller_interface::ControllerInterface {
public:
  Callback on_init() override { return Callback::SUCCESS; }

  Config command_interface_configuration() const override {
    return {Mode::INDIVIDUAL, {names_.begin(), names_.end()}};
  }

  Config state_interface_configuration() const override {
    return {Mode::NONE, {}};
  }

  Callback on_configure(const rclcpp_lifecycle::State &) override {
    sub_ = get_node()->create_subscription<Twist>(
      "/cmd_vel", rclcpp::QoS(1),
      [buffer = buffer_](Twist::ConstSharedPtr msg) {
        buffer->writeFromNonRT(TwistSample{
          msg->linear.x, msg->linear.y, msg->angular.z, Clock::now()});
      });
    return Callback::SUCCESS;
  }

  Callback on_activate(const rclcpp_lifecycle::State &) override {
    if (command_interfaces_.size() != names_.size()) return Callback::ERROR;
    for (std::size_t i = 0; i < names_.size(); ++i) {
      std::size_t j = 0;
      while (j < names_.size() && command_interfaces_[j].get_name() != names_[i]) ++j;
      if (j == names_.size()) return Callback::ERROR;
      slot_[i] = j;
    }
    send({});
    activated_ = Clock::now();
    return Callback::SUCCESS;
  }

  controller_interface::return_type update(
    const rclcpp::Time &, const rclcpp::Duration &) override {
    const TwistSample cmd = *buffer_->readFromRT();
    send(targets(cmd, Clock::now(), activated_));
    return controller_interface::return_type::OK;
  }

  Callback on_deactivate(const rclcpp_lifecycle::State &) override {
    send({});
    return Callback::SUCCESS;
  }

  Callback on_cleanup(const rclcpp_lifecycle::State &) override {
    sub_.reset();
    return Callback::SUCCESS;
  }

private:
  void send(const Speeds & w) {
    for (std::size_t i = 0; i < w.size(); ++i) {
      command_interfaces_[slot_[i]].set_value(w[i]);
    }
  }
  const std::array<std::string, 4> names_{
    "fl_joint/velocity", "fr_joint/velocity", "rl_joint/velocity", "rr_joint/velocity"};
  std::array<std::size_t, 4> slot_{};
  Clock::time_point activated_{};
  std::shared_ptr<realtime_tools::RealtimeBuffer<TwistSample>> buffer_ =
    std::make_shared<realtime_tools::RealtimeBuffer<TwistSample>>(TwistSample{});
  rclcpp::Subscription<Twist>::SharedPtr sub_;
};
}  // namespace wheel_demo

PLUGINLIB_EXPORT_CLASS(wheel_demo::MecanumController, controller_interface::ControllerInterface)
