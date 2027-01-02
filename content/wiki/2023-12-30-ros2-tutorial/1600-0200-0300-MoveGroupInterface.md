---
title: "MoveGroupInterface 与第一个 C++ 程序"
visibility: public
---

上一章我们在 RViz 里点了 Plan，动画播完才点 Execute。今天把这两个按钮换成 C++，在中间停下来，看看七个关节到底准备怎么转。

## 3.1 只看这段代码，轨迹存在哪里？

```cpp
using Arm = moveit::planning_interface::MoveGroupInterface;
Arm arm(node, "panda_arm");
Arm::Plan plan;
const auto result = arm.plan(plan);
```

第一行给类取个短名字。下面三行分别创建客户端、准备一个装规划结果的对象、发起规划请求。实际调用前还需要设置目标，完整代码在后面。

先猜一下，打印轨迹应该看 `result` 还是 `plan`？打开 [Humble 头文件](https://github.com/moveit/moveit2/blob/humble/moveit_ros/planning_interface/move_group_interface/include/moveit/move_group_interface/move_group_interface.h)，找到两个函数声明。

```cpp
moveit::core::MoveItErrorCode plan(Plan& plan);
moveit::core::MoveItErrorCode execute(const Plan& plan);
```

你写串口解析函数时，可能让函数返回校验结果，用引用把解析出来的数据带回去。这里也一样。返回值告诉你规划是否成功，非 const 引用允许函数把轨迹写进调用者准备好的对象。执行时参数变成了 const 引用，执行接口读取这份计划。

```mermaid
sequenceDiagram
    participant A as C++ 程序
    participant M as move_group
    participant C as 手臂控制器
    A->>M: 请求规划
    M-->>A: 错误码与规划结果
    Note over A: 打印轨迹并等待输入
    opt 输入 go
        A->>M: 执行保存的轨迹
        M->>C: FollowJointTrajectory
        C-->>M: 控制器执行结果
        M-->>A: 执行状态
    end
```

## 3.2 先定一个方便检查的目标

沿用第二章的 Panda 模拟示例。把第一关节的目标设为 0.30 rad，约 17.2°，其余六个关节给一组接近 ready 姿态的固定值。这里给的是绝对角度。假设起点是 0.10 rad，第一关节的净变化就约为 0.20 rad。起点不同，其他关节也可能动。

目标用关节名和角度配对。读取结果时再按返回的 joint_names 顺序解释 positions，不能拿 map 的遍历顺序去猜轨迹数组下标。

## 3.3 创建自己的功能包

使用 Ubuntu 22.04、ROS 2 Humble 和第二章的工作区。只运行模拟示例，不接实机。可以直接取[配套源码](https://github.com/tungchiahui/tungchiahui_content/tree/main/examples/moveit2-humble/panda_plan)，也可以从空目录开始创建下面三个文件。

```bash
mkdir -p ~/ws_moveit/src/panda_plan/src
cd ~/ws_moveit/src/panda_plan
```

### package.xml

```xml
<?xml version="1.0"?>
<package format="3">
  <name>panda_plan</name>
  <version>0.1.0</version>
  <description>Panda trajectory inspection for ROS 2 Humble</description>
  <maintainer email="maintainer@example.com">Tutorial Maintainer</maintainer>
  <license>Apache-2.0</license>
  <buildtool_depend>ament_cmake</buildtool_depend>
  <depend>rclcpp</depend>
  <depend>moveit_ros_planning_interface</depend>
  <export><build_type>ament_cmake</build_type></export>
</package>
```

### CMakeLists.txt

```cmake
cmake_minimum_required(VERSION 3.8)
project(panda_plan)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(moveit_ros_planning_interface REQUIRED)

add_executable(plan_once src/plan_once.cpp)
target_compile_features(plan_once PRIVATE cxx_std_17)
ament_target_dependencies(plan_once rclcpp moveit_ros_planning_interface)
install(TARGETS plan_once DESTINATION lib/${PROJECT_NAME})
ament_package()
```

### src/plan_once.cpp

```cpp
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
```

## 3.4 编译和运行

终端 1 保持第二章的 demo 运行。已经启动过就别再开一套。

```bash
source /opt/ros/humble/setup.bash
source ~/ws_moveit/install/setup.bash
ros2 launch moveit2_tutorials demo.launch.py
```

终端 2 编译自己的包。这里复用了第二章已经编译好的依赖。

```bash
cd ~/ws_moveit
source /opt/ros/humble/setup.bash
source install/setup.bash
colcon build --packages-select panda_plan
source install/setup.bash
ros2 run panda_plan plan_once
```

程序停在输入提示时，终端 3 观察控制器。

```bash
source /opt/ros/humble/setup.bash
source ~/ws_moveit/install/setup.bash
ros2 topic echo /panda_arm_controller/follow_joint_trajectory/_action/status action_msgs/msg/GoalStatusArray
```

第一次直接回车，预期显示 Plan only，手臂控制器没有因为这次规划收到新任务。第二次重新运行 `ros2 run panda_plan plan_once`，输入 `go` 回车，观察新 goal ID。两次运行分别规划，第二次执行的是第二次打印的轨迹。等待输入时别用 RViz 移动机械臂，否则原计划的起点可能已经过期。

## 3.5 为什么有两个时间？

假设规划耗时 0.02 s，最后一个点的 time_from_start 是 1 秒加 500000000 纳秒。机械臂预计运动多久？

```cpp
const auto& traj = plan.trajectory_.joint_trajectory;
const auto& t = traj.points.back().time_from_start;
double seconds = t.sec + t.nanosec * 1e-9;
```

这里假设已检查轨迹非空。规划器花了 20 ms 算出一条预计持续 1.5 s 的轨迹。实际执行花多久还得测量，两个值都不包含你等着输入 go 的时间。

| 字段 | 含义 |
| --- | --- |
| `plan.planning_time_` | 规划结果报告的计算时间，单位 s |
| `traj.joint_names[i]` | 第 i 列属于哪个关节 |
| `traj.points[k].positions[i]` | 第 k 个点上该转动关节的角度，单位 rad |
| `traj.points[k].time_from_start` | 从运动开始到第 k 个点的累计时间 |

## 3.6 留一个能自己验证的问题

执行成功以后，原样再跑一次。第一关节还会再转 0.30 rad 吗？看打印的首末角度。若已到达目标，通常只剩很小的差值，也可能没有有效运动。再把目标改成 −0.30 rad，重新编译运行，预期净变化约为 −0.60 rad。

如果程序在创建 arm 时就报模型错误，先检查第二章的 demo 是否启动、两个终端的 ROS_DOMAIN_ID 是否一致，以及 `ros2 topic list` 里有没有 /robot_description 和 /robot_description_semantic。若规划成功却执行失败，回到第二章检查控制器和起点反馈。

最后想一想，第一关节从 +0.30 rad 转到 −0.30 rad，其余关节假设完全保持不动，离旋转轴有一定距离的夹爪会走直线吗？它会沿圆弧运动。接着看[第四章　关节目标、位姿目标与笛卡尔直线运动](/wiki/2023-12-30-ros2-tutorial/1600-0200-0400-cartesian)，用正运动学量一下末端偏离直线多少毫米。

参考 [MoveIt 2 Humble 第一个 C++ 项目](https://moveit.picknik.ai/humble/doc/tutorials/your_first_project/your_first_project.html)和 [MoveGroupInterface 示例](https://moveit.picknik.ai/humble/doc/examples/move_group_interface/move_group_interface_tutorial.html)。
