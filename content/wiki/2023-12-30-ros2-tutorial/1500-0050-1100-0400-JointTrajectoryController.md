---
title: "11.4 JointTrajectoryController"
visibility: public
---

沿用 11.2 的两个角度。这次给你一个要求，让 joint1 和 joint2 在第 2 秒分别到达 0.3 rad 和 −0.2 rad，第 5 秒一起回零。

用11.2 的命令转发器，先发 `[0.3, -0.2]`，睡眠 2 秒，再发 `[0.0, 0.0]`，行不行？

想想 MiniSystem 的响应。第一条消息刚到，目标就跳到了 0.3 rad。等你睡醒，关节早就接近目标了。第二条消息发出去，关节又马上开始回零。你指定了两次**发消息的时刻**，却没指定关节沿途该走到哪儿。

## 1. 控制器从哪儿拿到时间？

```bash
ros2 interface show trajectory_msgs/msg/JointTrajectory
ros2 interface show trajectory_msgs/msg/JointTrajectoryPoint
ros2 interface show control_msgs/action/FollowJointTrajectory
```

把 JointTrajectory 想成一张表。`joint_names` 决定列的顺序，`points` 里的每一个 JointTrajectoryPoint 占一行。下面只填 positions，时间从同一个轨迹起点算起。

| time_from_start | joint1 位置（rad） | joint2 位置（rad） |
| --- | --- | --- |
| 2 s | 0.3 | −0.2 |
| 5 s | 0.0 | 0.0 |

第二段用时 5 − 2 = 3 s。假如把最后一个时间写成 3 s，希望它再走 3 秒，实际只留了 1 秒。各点的时间必须严格递增。这里 header.stamp 保持零值，请控制器尽快开始执行。

## 2. 第 3 秒，谁来补这个点？

默认使用 splines 插值。在两个只给位置的点之间做线性插值。第 3 秒已经走完第二段的三分之一。

- joint1 的参考位置为 `0.3 + (0.0 - 0.3) × 1/3 = 0.2 rad`。
- joint2 的参考位置为 `-0.2 + (0.0 + 0.2) × 1/3 ≈ -0.133 rad`。

如果管理器按 100 Hz 更新，两点间约有 300 个控制周期。上游发这两个点就够了，控制器每次 update 根据当前轨迹时间采样。循环偶尔晚到，取样时刻也随之变化。

| 相邻两点都提供的字段 | 默认样条插值 | 在连接处能约束什么 |
| --- | --- | --- |
| positions | 线性 | 位置 |
| positions、velocities | 三次 | 位置和速度 |
| positions、velocities、accelerations | 五次 | 位置、速度和加速度 |

第 2 秒处关节要掉头。只填位置，两边线段的斜率可以突变。若希望在那里平滑停下再返回，可以给各点补齐速度，并把掉头点速度设为零。此时再拿直线公式算第 3 秒，就不对了。省略 velocities 和显式写 `[0.0, 0.0]` 有不同含义。

## 3. 和转发器共用一套硬件

在[本章的 mini 工程](/wiki/2023-12-30-ros2-tutorial/1500-0050-1100-controllers)中，每个关节导出一个 position 命令接口和 position、velocity 两个状态接口。下面摘自同一份 controllers.yaml。

```yaml
controller_manager:
  ros__parameters:
    trajectory_controller:
      type: joint_trajectory_controller/JointTrajectoryController

trajectory_controller:
  ros__parameters:
    joints: [joint1, joint2]
    command_interfaces: [position]
    state_interfaces: [position, velocity]
    allow_partial_joints_goal: false
    constraints:
      goal_time: 2.0
      stopped_velocity_tolerance: 0.05
      joint1: {trajectory: 0.3, goal: 0.03}
      joint2: {trajectory: 0.3, goal: 0.03}
```

当前配置把插值后的位置写给硬件，硬件负责跟踪。控制器还会读实际位置和速度，检查执行情况。不能因为它读了速度，就推断它在给电机发速度指令。

重新启动 mini 或确认 11.3 的两个插件都已恢复 active。首次加载后，在同一次切换中交接两个位置命令接口。

```bash
ros2 control load_controller trajectory_controller --set-state inactive
ros2 control switch_controllers \
  --deactivate forward_position_controller \
  --activate trajectory_controller --strict
ros2 control list_controllers
ros2 action list -t
```

预期 trajectory_controller 和 joint_state_broadcaster 为 active，forward_position_controller 为 inactive。已经加载的实例不用重复 load。

## 4. 用 Action 发一次，看看它跟没跟上

```bash
ros2 action send_goal /trajectory_controller/follow_joint_trajectory \
  control_msgs/action/FollowJointTrajectory \
  "{trajectory: {joint_names: [joint1, joint2], points: [
    {positions: [0.3, -0.2], time_from_start: {sec: 2}},
    {positions: [0.0, 0.0], time_from_start: {sec: 5}}
  ]}}" --feedback
```

先看 goal 是否被接受，再看 feedback，最后看结果。接受目标时，关节可能还没开始动。

| 反馈 | 第 3 秒附近该看什么 |
| --- | --- |
| desired.positions | 第一个值应接近上面算出的 0.2 rad |
| actual.positions | 关节正在回转，模拟反馈可能还大于 0.2 rad |
| error.positions | 参考位置减实际位置，此时可能为负 |

第 5 秒到达参考终点，为什么可能还没收到成功结果？模拟硬件有滞后。按这里的默认容差，两个关节的位置误差要各自满足 0.03 rad 的目标容差，还要满足 0.05 rad/s 的停止速度要求。goal_time 允许额外等待 2 s。它不会把原定的 5 s 轨迹拉长成 7 s。

- 执行中报 `PATH_TOLERANCE_VIOLATED`，对照 desired 和 actual 看从哪一段开始跟不上。检查时间、单位和硬件响应。
- 到终点报 `GOAL_TOLERANCE_VIOLATED`，检查最终位置、停止速度和额外等待时间。
- 请求就被拒绝，先核对两个关节名、每行数组长度和时间顺序。当前配置要求带齐两个关节。

## 5. 换成 Topic，少了什么？

等待前一个任务结束，再发同一张表。注意最外面少了一层 trajectory。

```bash
ros2 topic pub --once /trajectory_controller/joint_trajectory \
  trajectory_msgs/msg/JointTrajectory \
  "{joint_names: [joint1, joint2], points: [
    {positions: [0.3, -0.2], time_from_start: {sec: 2}},
    {positions: [0.0, 0.0], time_from_start: {sec: 5}}
  ]}"
```

Topic 能送进轨迹，但没有跟这次请求绑定的接受、取消和完成结果。做抓取时，如果夹爪必须等手臂到位才能闭合，应该检查 Action 的最终状态及结果。不要在 Action 执行中随手发 Topic，新的轨迹可能替换正在执行的轨迹。

## 6. C++ 里那张表怎么填？

下面是 rclcpp 节点里的轨迹构造与发送片段。假设节点已创建、执行器正在 spin，client 是已连接并持续存活的 Action 客户端。工程依赖 rclcpp_action、control_msgs 和 trajectory_msgs。

```cpp
#include <control_msgs/action/follow_joint_trajectory.hpp>
#include <rclcpp_action/rclcpp_action.hpp>
#include <trajectory_msgs/msg/joint_trajectory_point.hpp>

using Follow = control_msgs::action::FollowJointTrajectory;
using Client = rclcpp_action::Client<Follow>;

auto send_round_trip(const Client::SharedPtr & client)
{
  Follow::Goal goal;
  auto & trajectory = goal.trajectory;
  trajectory.joint_names = {"joint1", "joint2"};

  trajectory_msgs::msg::JointTrajectoryPoint point;
  point.positions = {0.3, -0.2};
  point.time_from_start.sec = 2;
  trajectory.points.push_back(point);

  point.positions = {0.0, 0.0};
  point.time_from_start.sec = 5;
  trajectory.points.push_back(point);

  return client->async_send_goal(goal);
}
```

第一次 push_back 把点复制进容器，后面改 point 不会覆盖第一行。返回的 future 就绪后拿到的是目标句柄。空句柄表示被拒绝，有效句柄还要交给 `client->async_get_result(handle)` 等待最终结果。不要在同一个互斥回调组里阻塞等待自己的结果回调。

## 7. MoveIt 2 接走了哪部分工作？

刚才你亲手填了两行。换成 Panda，七个关节要绕过桌上的障碍物，中间填多少行，每行角度是多少，什么时候经过？这些由 MoveIt 2 的规划和时间参数化过程处理。在后面的 Panda 示例中，执行时仍通过 FollowJointTrajectory 发送给轨迹控制器。

```mermaid
sequenceDiagram
    participant M as MoveIt 2
    participant C as 轨迹控制器
    participant H as 模拟硬件
    M->>C: 发送带时间的关节轨迹
    C-->>M: 接受目标
    loop 控制周期
        H-->>C: 读取位置和速度
        C->>H: 写入当前参考位置
    end
    C-->>M: 返回执行结果
```

图里省略了负责调度 read、update、write 的 Controller Manager。轨迹控制器拿到的表里没有桌子和障碍物。手写一条能执行成功的轨迹，也不能证明它沿途避开了桌子。

回到转发器实验前，等动作结束，再切回去。

```bash
ros2 control switch_controllers \
  --deactivate trajectory_controller \
  --activate forward_position_controller --strict
```

继续查阅 [双关节工程的切换与源码示例](/wiki/2023-12-30-ros2-tutorial/1500-0100-1300-joint-trajectory-controller)、[Humble 控制器接口](https://control.ros.org/humble/doc/ros2_controllers/joint_trajectory_controller/doc/userdoc.html)和[轨迹插值示意图](https://control.ros.org/humble/doc/ros2_controllers/joint_trajectory_controller/doc/trajectory.html)。

---

[常用控制器与广播器详解](/wiki/2023-12-30-ros2-tutorial/1500-0050-1100-controllers) · 接着读 [MoveIt 2 第一章　规划与执行](/wiki/2023-12-30-ros2-tutorial/1600-0200-0100-gui-hua-yu-zhi-xing)
