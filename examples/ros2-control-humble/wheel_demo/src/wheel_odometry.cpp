#include <memory>
#include <tf2/LinearMath/Quaternion.hpp>
#include <string>
#include "controller_interface/controller_interface.hpp"
#include "nav_msgs/msg/odometry.hpp"
#include "tf2_msgs/msg/tf_message.hpp"
#include "pluginlib/class_list_macros.hpp"
#include "realtime_tools/realtime_publisher.hpp"
#include "wheel_demo/odometry.hpp"

namespace wheel_demo {
class WheelOdometry final : public controller_interface::ControllerInterface {
  using Callback = controller_interface::CallbackReturn;
  using Config = controller_interface::InterfaceConfiguration;
  using Mode = controller_interface::interface_configuration_type;
  using Result = controller_interface::return_type;
  using Odom = nav_msgs::msg::Odometry;
  using TF = tf2_msgs::msg::TFMessage;
  template<class T> using Pub = realtime_tools::RealtimePublisher<T>;

public:
  Callback on_init() override {
    auto_declare<bool>("publish_tf", true);
    return Callback::SUCCESS;
  }
  Config command_interface_configuration() const override {
    return {Mode::NONE, {}};
  }
  Config state_interface_configuration() const override {
    return {Mode::INDIVIDUAL, {names_.begin(), names_.end()}};
  }
  Callback on_configure(const rclcpp_lifecycle::State &) override {
    odom_ = std::make_unique<Pub<Odom>>(get_node()->create_publisher<Odom>("/odom", 10));

    odom_->msg_.header.frame_id = "odom";
    odom_->msg_.child_frame_id = "base_link";
    // Illustrative twist variances for the simulation, not sensor calibration.
    auto & covariance = odom_->msg_.twist.covariance;
    covariance[0] = 0.03 * 0.03;
    covariance[7] = 0.06 * 0.06;
    covariance[35] = 0.10 * 0.10;
    if (get_node()->get_parameter("publish_tf").as_bool()) {
      tf_ = std::make_unique<Pub<TF>>(get_node()->create_publisher<TF>("/tf", 100));
      tf_->msg_.transforms.resize(1);
      tf_->msg_.transforms[0].header.frame_id = "odom";
      tf_->msg_.transforms[0].child_frame_id = "base_link";
    }
    return Callback::SUCCESS;
  }
  Callback on_activate(const rclcpp_lifecycle::State &) override {
    for (std::size_t i = 0; i < names_.size(); ++i) {
      std::size_t j = 0;
      while (j < state_interfaces_.size() && state_interfaces_[j].get_name() != names_[i]) ++j;
      if (j == state_interfaces_.size()) return Callback::ERROR;
      slot_[i] = j;
    }
    ticks_ = 0;
    return Callback::SUCCESS;
  }
  Callback on_cleanup(const rclcpp_lifecycle::State &) override {
    tf_.reset();
    odom_.reset();
    return Callback::SUCCESS;
  }
  Result update(const rclcpp::Time & time, const rclcpp::Duration & period) override {
    const double dt = period.seconds();
    if (dt <= 0 || dt > 0.1) return Result::OK;
    Speeds w{};
    for (std::size_t i = 0; i < w.size(); ++i) {
      w[i] = state_interfaces_[slot_[i]].get_value();
      if (!std::isfinite(w[i])) return Result::OK;
    }
    const Motion v = forward(w);
    pose_.step(v, dt);
    if (++ticks_ < 5) return Result::OK;
    ticks_ = 0;
    tf2::Quaternion q;
    // 平面底盘只绕 Z 轴旋转，欧拉角单位为 rad
    q.setRPY(0.0, 0.0, pose_.yaw);
    if (odom_->trylock()) {
      auto & m = odom_->msg_;
      m.header.stamp = time;
      m.pose.pose.position.x = pose_.x;
      m.pose.pose.position.y = pose_.y;
      m.pose.pose.orientation.x = q.x();
      m.pose.pose.orientation.y = q.y();
      m.pose.pose.orientation.z = q.z();
      m.pose.pose.orientation.w = q.w();
      m.twist.twist.linear.x = v.vx;
      m.twist.twist.linear.y = v.vy;
      m.twist.twist.angular.z = v.wz;
      odom_->unlockAndPublish();
    }
    if (tf_ && tf_->trylock()) {
      auto & t = tf_->msg_.transforms[0];
      t.header.stamp = time;
      t.transform.translation.x = pose_.x;
      t.transform.translation.y = pose_.y;
      t.transform.rotation.x = q.x();
      t.transform.rotation.y = q.y();
      t.transform.rotation.z = q.z();
      t.transform.rotation.w = q.w();
      tf_->unlockAndPublish();
    }
    return Result::OK;
  }

private:
  const std::array<std::string, 4> names_{
    "fl_joint/velocity", "fr_joint/velocity", "rl_joint/velocity", "rr_joint/velocity"};
  std::array<std::size_t, 4> slot_{};
  Pose pose_{};
  int ticks_{};
  std::unique_ptr<Pub<Odom>> odom_;
  std::unique_ptr<Pub<TF>> tf_;
};
}  // namespace wheel_demo

PLUGINLIB_EXPORT_CLASS(wheel_demo::WheelOdometry, controller_interface::ControllerInterface)
