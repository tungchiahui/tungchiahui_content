#include <geometry_msgs/msg/pose.hpp>
#include <iostream>
#include <chrono>
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>
#include <Eigen/Geometry>
#include <rclcpp/rclcpp.hpp>
#include <tf2/LinearMath/Quaternion.hpp>
#include <shape_msgs/msg/solid_primitive.hpp>
#include <moveit_msgs/msg/collision_object.hpp>
#include <moveit/planning_scene/planning_scene.h>
#include <moveit/move_group_interface/move_group_interface.h>
#include <moveit/planning_scene_interface/planning_scene_interface.h>

using Arm = moveit::planning_interface::MoveGroupInterface;
using World = moveit::planning_interface::PlanningSceneInterface;
using Object = moveit_msgs::msg::CollisionObject;
using State = moveit::core::RobotState;
using Scene = planning_scene::PlanningScene;

bool hit(Scene& scene, State& state, bool self_only = false)
{
    collision_detection::CollisionRequest req;
    collision_detection::CollisionResult res;
    req.contacts = true;
    req.max_contacts = 100;
    req.max_contacts_per_pair = 1;
    state.update();
    if (self_only) scene.checkSelfCollision(req, res, state);
    else scene.checkCollision(req, res, state);
    for (const auto& entry : res.contacts)
        std::cout << entry.first.first << " <-> " << entry.first.second << '\n';
    return res.collision;
}

State sample(const State& start, const Arm::Plan& plan, std::size_t index)
{
    State state(start);
    const auto& tr = plan.trajectory_.joint_trajectory;
    for (std::size_t j = 0; j < tr.joint_names.size(); ++j)
        state.setVariablePosition(tr.joint_names[j], tr.points.at(index).positions.at(j));
    state.update();
    return state;
}

template<class Points>
double path_length(const Points& points)
{
    double sum = 0.0;
    for (std::size_t k = 1; k < points.size(); ++k) {
        double squared = 0.0;
        for (std::size_t j = 0; j < points[k].positions.size(); ++j) {
            const double dq = points[k].positions[j] - points[k-1].positions.at(j);
            squared += dq * dq;
        }
        sum += std::sqrt(squared);
    }
    return sum;
}

int compare_planners(Arm& arm, Scene& local, const State& start)
{
    using Clock = std::chrono::steady_clock;
    const std::vector<std::string> ids{
        "RRTkConfigDefault", "RRTConnectkConfigDefault", "RRTstarkConfigDefault"};
    arm.setPlanningPipelineId("ompl");
    arm.setNumPlanningAttempts(1);
    arm.setPlanningTime(2.0);
    std::cout << "CSV,trial,planner,code,wall_ms,points,colliding_samples,length_rad\n";
    int passed = 0;
    for (int trial = 0; trial < 10; ++trial) {
        for (std::size_t j = 0; j < ids.size(); ++j) {
            const auto& id = ids[(trial + j) % ids.size()];
            arm.setPlannerId(id);
            arm.setStartState(start);
            Arm::Plan plan;
            const auto t0 = Clock::now();
            const auto status = arm.plan(plan);
            const double ms = std::chrono::duration<double, std::milli>(Clock::now()-t0).count();
            const auto& pts = plan.trajectory_.joint_trajectory.points;
            int collisions = -1;
            double length = -1.0;
            if (status && !pts.empty()) {
                collisions = 0;
                for (std::size_t k = 0; k < pts.size(); ++k) {
                    auto state = sample(start, plan, k);
                    if (hit(local, state)) ++collisions;
                }
                length = path_length(pts);
                if (collisions == 0) ++passed;
            }
            std::cout << "CSV," << trial + 1 << ',' << id << ',' << status.val << ','
                      << ms << ',' << pts.size() << ',' << collisions << ',' << length << std::endl;
        }
    }
    std::cout << "Passed " << passed << "/30\n";
    return passed == 30 ? 0 : 4;
}

void pause_demo()
{
    std::cout << "Press Enter to continue... " << std::flush;
    std::string line;
    std::getline(std::cin, line);
}

int run(const rclcpp::Node::SharedPtr& node)
{
    Arm arm(node, "panda_arm");
    World world;
    auto model = arm.getRobotModel();
    Scene local(model);
    State start(model);
    start.setToDefaultValues();
    const auto* group = model->getJointModelGroup("panda_arm");
    if (!group || !start.setToDefaultValues(group, "ready"))
        throw std::runtime_error("Missing panda_arm or ready");
    start.setVariablePosition("panda_joint1", -0.8);
    State goal(start);
    goal.setVariablePosition("panda_joint1", 0.8);
    if (hit(local, start, true) || hit(local, goal, true))
        throw std::runtime_error("Self collision at an endpoint");

    std::vector<double> target;
    goal.copyJointGroupPositions(group, target);
    arm.setStartState(start);
    arm.setPlanningTime(8.0);
    if (!arm.setJointValueTarget(target)) throw std::runtime_error("Invalid target");
    const bool compare = node->declare_parameter<bool>("compare_planners", false);
    State mid(start);
    if (compare) {
        mid.setVariablePosition("panda_joint1", 0.0);
        mid.update();
        if (hit(local, mid)) throw std::runtime_error("Midpoint already collides");
    } else {
        Arm::Plan before;
        if (!arm.plan(before)) throw std::runtime_error("Baseline planning failed");
        const auto count = before.trajectory_.joint_trajectory.points.size();
        if (count < 3) throw std::runtime_error("Too few samples");
        mid = sample(start, before, count / 2);
        if (hit(local, mid)) throw std::runtime_error("Baseline midpoint already collides");
        std::cout << "Baseline points=" << count << ", sample=" << count / 2 << '\n';
        pause_demo();
    }

    Object box;
    box.id = "panda_lesson7_block";
    box.header.frame_id = model->getModelFrame();
    box.operation = Object::ADD;
    shape_msgs::msg::SolidPrimitive shape;
    shape.type = shape_msgs::msg::SolidPrimitive::BOX;
    shape.dimensions = {0.08, 0.08, 0.08};
    box.primitives.push_back(shape);
    const Eigen::Vector3d center = mid.getGlobalLinkTransform("panda_hand") *
                                   Eigen::Vector3d(0, 0, 0.035);
    geometry_msgs::msg::Pose pose;
    pose.position.x = center.x();
    pose.position.y = center.y();
    pose.position.z = center.z();
    tf2::Quaternion q;
    q.setRPY(0.0, 0.0, 0.0);
    pose.orientation.x = q.x();
    pose.orientation.y = q.y();
    pose.orientation.z = q.z();
    pose.orientation.w = q.w();
    box.primitive_poses.push_back(pose);

    if (!local.processCollisionObjectMsg(box)) throw std::runtime_error("Local ADD failed");
    if (hit(local, start) || hit(local, goal))
        throw std::runtime_error("Box blocks an endpoint");
    std::cout << "Old sample with box:\n";
    if (!hit(local, mid)) throw std::runtime_error("Box missed the hand");
    if (!world.getObjects({box.id}).empty() || !world.getAttachedObjects({box.id}).empty())
        throw std::runtime_error("Object ID in use; restart the isolated demo");
    if (!world.applyCollisionObject(box)) throw std::runtime_error("Remote ADD failed");

    Object remove;
    remove.header = box.header;
    remove.id = box.id;
    remove.operation = Object::REMOVE;
    int rc = 0;
    try {
        if (compare) {
            rc = compare_planners(arm, local, start);
        } else {
            Arm::Plan after;
            if (!arm.plan(after) || after.trajectory_.joint_trajectory.points.empty()) {
                std::cerr << "Replanning failed\n";
                rc = 2;
            } else {
                const auto n = after.trajectory_.joint_trajectory.points.size();
                std::size_t collisions = 0;
                for (std::size_t i = 0; i < n; ++i) {
                    auto state = sample(start, after, i);
                    if (hit(local, state)) ++collisions;
                }
                std::cout << "Replanned points=" << n << ", colliding samples=" << collisions << '\n';
                if (collisions) rc = 3;
            }
            pause_demo();
        }
    } catch (...) {
        world.applyCollisionObject(remove);
        throw;
    }
    if (!world.applyCollisionObject(remove)) throw std::runtime_error("Remote REMOVE failed");
    return rc;
}

int main(int argc, char** argv)
{
    rclcpp::init(argc, argv);
    int rc = 1;
    try {
        rc = run(rclcpp::Node::make_shared("scene_demo"));
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << '\n';
    }
    rclcpp::shutdown();
    return rc;
}
