#include <algorithm>
#include <cmath>
#include <exception>
#include <iostream>
#include <string>
#include <thread>
#include <vector>
#include <Eigen/Geometry>
#include <tf2/LinearMath/Matrix3x3.hpp>
#include <tf2/LinearMath/Quaternion.hpp>
#include <geometry_msgs/msg/pose.hpp>
#include <moveit/move_group_interface/move_group_interface.h>
#include <moveit_msgs/msg/robot_trajectory.hpp>
#include <rclcpp/rclcpp.hpp>

using Arm = moveit::planning_interface::MoveGroupInterface;
using Trajectory = moveit_msgs::msg::RobotTrajectory;

double lateral_mm(double dy, double dz)
{
    return 1000.0 * std::hypot(dy, dz);
}

void inspect(const char* label, const Trajectory& path,
             moveit::core::RobotState state, const std::string& tip)
{
    const auto& tr = path.joint_trajectory;
    if (tr.points.empty()) return;
    const Eigen::Vector3d origin = state.getGlobalLinkTransform(tip).translation();
    double peak = 0.0;
    double dx = 0.0;
    for (const auto& point : tr.points) {
        for (std::size_t i = 0; i < tr.joint_names.size(); ++i)
            state.setVariablePosition(tr.joint_names[i], point.positions.at(i));
        state.update();
        const Eigen::Vector3d delta = state.getGlobalLinkTransform(tip).translation() - origin;
        peak = std::max(peak, lateral_mm(delta.y(), delta.z()));
        dx = delta.x();
    }
    std::cout << label << " points=" << tr.points.size()
              << " final_dx_mm=" << dx * 1000.0
              << " max_yz_mm=" << peak << '\n';
}

int run(const rclcpp::Node::SharedPtr& node)
{
    Arm arm(node, "panda_arm");
    auto start = arm.getCurrentState(5.0);
    const auto tip = arm.getEndEffectorLink();
    if (!start || tip.empty()) {
        std::cerr << "Missing current state or tip link\n";
        return 1;
    }
    const auto frame = start->getRobotModel()->getModelFrame();
    arm.setPoseReferenceFrame(frame);
    arm.setStartState(*start);
    const auto& tf = start->getGlobalLinkTransform(tip);
    // 正运动学已经给出了旋转矩阵，直接取出四元数以保持当前姿态
    const Eigen::Matrix3d r = tf.rotation();
    tf2::Matrix3x3 rotation(
        r(0, 0), r(0, 1), r(0, 2),
        r(1, 0), r(1, 1), r(1, 2),
        r(2, 0), r(2, 1), r(2, 2));
    tf2::Quaternion q;
    rotation.getRotation(q);
    geometry_msgs::msg::Pose goal;
    goal.position.x = tf.translation().x() + 0.10;
    goal.position.y = tf.translation().y();
    goal.position.z = tf.translation().z();
    goal.orientation.x = q.x();
    goal.orientation.y = q.y();
    goal.orientation.z = q.z();
    goal.orientation.w = q.w();
    std::cout << "frame=" << frame << " tip=" << tip << '\n';

    Arm::Plan pose_plan;
    const bool ok = arm.setPoseTarget(goal, tip) && arm.plan(pose_plan) &&
                    !pose_plan.trajectory_.joint_trajectory.points.empty();
    if (ok) inspect("pose", pose_plan.trajectory_, *start, tip);
    else std::cerr << "Pose planning failed\n";
    arm.clearPoseTargets();

    const std::vector<geometry_msgs::msg::Pose> waypoints{goal};
    Trajectory line;
    const double fraction = arm.computeCartesianPath(waypoints, 0.005, 0.0, line, true);
    std::cout << "fraction=" << fraction << '\n';
    inspect("cartesian", line, *start, tip);
    if (fraction != 1.0 || line.joint_trajectory.points.empty()) {
        std::cerr << "Incomplete Cartesian path, skipping execution\n";
        return 2;
    }
    std::cout << "Simulation only. Type go to execute Cartesian path: " << std::flush;
    std::string answer;
    if (std::getline(std::cin, answer) && answer == "go") {
        const auto status = arm.execute(line);
        std::cout << "Execution code=" << status.val << '\n';
        if (!status) return 3;
    }
    return ok ? 0 : 4;
}

int main(int argc, char** argv)
{
    rclcpp::init(argc, argv);
    auto node = rclcpp::Node::make_shared("compare_paths");
    rclcpp::executors::SingleThreadedExecutor executor;
    executor.add_node(node);
    std::thread worker([&executor] { executor.spin(); });
    int rc = 1;
    try {
        rc = run(node);
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
    }
    rclcpp::shutdown();
    worker.join();
    return rc;
}
