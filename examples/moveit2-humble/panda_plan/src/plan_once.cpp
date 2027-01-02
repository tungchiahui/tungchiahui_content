#include <exception>
#include <iostream>
#include <map>
#include <string>
#include <rclcpp/rclcpp.hpp>
#include <moveit/move_group_interface/move_group_interface.h>

using Arm = moveit::planning_interface::MoveGroupInterface;

int run(const rclcpp::Node::SharedPtr& node)
{
    Arm arm(node, "panda_arm");
    arm.setMaxVelocityScalingFactor(0.1);
    arm.setMaxAccelerationScalingFactor(0.1);

    const std::map<std::string, double> target{
        {"panda_joint1", 0.30}, {"panda_joint2", -0.7854},
        {"panda_joint3", 0.0},  {"panda_joint4", -2.3562},
        {"panda_joint5", 0.0},  {"panda_joint6", 1.5708},
        {"panda_joint7", 0.7854}
    };
    if (!arm.setJointValueTarget(target)) {
        std::cerr << "Invalid joint target\n";
        return 1;
    }

    Arm::Plan plan;
    const auto result = arm.plan(plan);
    if (!result) {
        std::cerr << "Planning failed: " << result.val << '\n';
        return 2;
    }

    const auto& traj = plan.trajectory_.joint_trajectory;
    if (traj.points.empty()) {
        std::cerr << "Empty trajectory\n";
        return 3;
    }
    const auto& first = traj.points.front();
    const auto& last = traj.points.back();
    const auto& t = last.time_from_start;
    std::cout << "Planning: " << plan.planning_time_ << " s\n"
              << "Points: " << traj.points.size() << '\n'
              << "Motion: " << t.sec + t.nanosec * 1e-9 << " s\n";
    for (std::size_t i = 0; i < traj.joint_names.size(); ++i) {
        std::cout << traj.joint_names[i] << ": " << first.positions.at(i)
                  << " -> " << last.positions.at(i) << " rad\n";
    }

    std::cout << "Type go to execute in simulation: " << std::flush;
    std::string answer;
    if (!std::getline(std::cin, answer) || answer != "go") {
        std::cout << "Plan only\n";
        return 0;
    }
    const auto status = arm.execute(plan);
    if (!status) {
        std::cerr << "Execution failed: " << status.val << '\n';
        return 4;
    }
    std::cout << "Execution succeeded\n";
    return 0;
}

int main(int argc, char** argv)
{
    rclcpp::init(argc, argv);
    int rc = 1;
    try {
        rclcpp::NodeOptions options;
        options.automatically_declare_parameters_from_overrides(true);
        auto node = rclcpp::Node::make_shared("panda_plan", options);
        rc = run(node);
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
    }
    rclcpp::shutdown();
    return rc;
}
