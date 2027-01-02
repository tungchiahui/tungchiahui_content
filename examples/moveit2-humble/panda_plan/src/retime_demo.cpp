#include <cmath>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <rclcpp/rclcpp.hpp>
#include <moveit/move_group_interface/move_group_interface.h>
#include <moveit/robot_trajectory/robot_trajectory.h>
#include <moveit/trajectory_processing/time_optimal_trajectory_generation.h>

double ideal_time(double distance, double v, double a)
{
    if (distance <= v * v / a)
        return 2.0 * std::sqrt(distance / a);
    return distance / v + v / a;
}

void compare(const moveit::core::RobotModelConstPtr& model, double v, double a)
{
    const auto* group = model->getJointModelGroup("panda_arm");
    moveit::core::RobotState state(model);
    state.setToDefaultValues();
    if (!group || !state.setToDefaultValues(group, "ready"))
        throw std::runtime_error("Missing panda_arm or ready");

    robot_trajectory::RobotTrajectory path(model, group);
    constexpr double from = -1.0, to = 1.0;
    for (double angle : {from, to}) {
        state.setVariablePosition("panda_joint1", angle);
        state.update();
        path.addSuffixWayPoint(state, 0.0);
    }

    std::unordered_map<std::string, double> vmax, amax;
    for (const auto& name : group->getVariableNames()) {
        vmax[name] = v;
        amax[name] = a;
    }
    trajectory_processing::TimeOptimalTrajectoryGeneration totg;
    if (!totg.computeTimeStamps(path, vmax, amax) || path.getWayPointCount() < 2)
        throw std::runtime_error("TOTG failed");

    std::cout << "v=" << v << " a=" << a
              << " ideal_s=" << ideal_time(std::abs(to - from), v, a)
              << " totg_s=" << path.getDuration()
              << " points=" << path.getWayPointCount() << '\n';
    std::cout << "t_s,q_rad,v_rad_s,a_rad_s2\n";
    for (std::size_t i = 0; i < path.getWayPointCount(); ++i) {
        const auto& point = path.getWayPoint(i);
        std::cout << path.getWayPointDurationFromStart(i) << ','
                  << point.getVariablePosition("panda_joint1") << ','
                  << point.getVariableVelocity("panda_joint1") << ','
                  << point.getVariableAcceleration("panda_joint1") << '\n';
    }
}

int main(int argc, char** argv)
{
    rclcpp::init(argc, argv);
    int rc = 0;
    try {
        auto node = rclcpp::Node::make_shared("retime_demo");
        moveit::planning_interface::MoveGroupInterface arm(node, "panda_arm");
        const auto model = arm.getRobotModel();
        compare(model, 1.0, 2.0);
        compare(model, 0.5, 1.0);
        compare(model, 0.5, 0.5);
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        rc = 1;
    }
    rclcpp::shutdown();
    return rc;
}
