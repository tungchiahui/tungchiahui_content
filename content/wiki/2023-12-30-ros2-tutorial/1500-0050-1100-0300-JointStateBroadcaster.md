---
title: "11.3 JointStateBroadcaster"
visibility: public
---

上一节我们发了两个数，再从 `/joint_states` 里读回两个角度。假如把命令转发器停掉，`/joint_states` 也会停吗？

## 先从发布者查起

保持[双关节模拟工程](/wiki/2023-12-30-ros2-tutorial/1500-0050-1100-controllers)运行。

```bash
ros2 topic info /joint_states -v
ros2 topic echo /joint_states --once
ros2 topic echo /dynamic_joint_states --once
```

默认配置只需要在 Controller Manager 里登记插件类型。启动文件还要通过 spawner 加载并激活它。

```yaml
controller_manager:
  ros__parameters:
    joint_state_broadcaster:
      type: joint_state_broadcaster/JointStateBroadcaster
```

它没有申请命令接口。硬件的 read 更新状态，广播器在 update 里读取并组织消息。即使关节一直停在零位，也可以不断发布新的测量时刻。

| 话题 | 消息类型 | 看什么 |
| --- | --- | --- |
| /joint_states | sensor_msgs/msg/JointState | 标准位置、速度、力矩或力 |
| /dynamic_joint_states | control_msgs/msg/DynamicJointState | 按关节列出接口名和对应值，也能表达自定义状态 |

默认话题在根命名空间。开启 `use_local_topics` 后，到广播器的命名空间下查找。硬件没导出温度状态时，换一个话题也读不到温度。

## 看这条消息，joint1 在哪儿？

下面故意调换了两个关节的顺序，是一道读消息的练习。

```yaml
name: [joint2, joint1]
position: [-0.19, 0.28]
velocity: [-0.05, 0.10]
effort: []
```

joint1 对应下标 1，位置是 0.28 rad，速度是 0.10 rad/s。effort 为空表示没有这组数据，不能由此推断力矩是零。命令数组按转发器的 YAML 排序，读反馈时按**这条消息自己的 name** 对齐。

```cpp
// 订阅回调片段，需 <algorithm> 和 <sensor_msgs/msg/joint_state.hpp>
void on_state(const sensor_msgs::msg::JointState & msg)
{
  const auto it = std::find(msg.name.begin(), msg.name.end(), "joint1");
  if (it == msg.name.end()) return;
  const auto i = static_cast<std::size_t>(it - msg.name.begin());
  if (i >= msg.position.size()) return;
  const double angle_rad = msg.position[i];
  // 在这里使用关节角 angle_rad
  (void)angle_rad;
}
```

## 验证一下，停掉谁会影响显示？

只在 mini 上做。一个终端运行 `ros2 topic hz /joint_states`，另一个终端分步执行，每步后观察几秒。

```bash
ros2 control switch_controllers --deactivate forward_position_controller --strict
ros2 control list_controllers
ros2 control switch_controllers --activate forward_position_controller --strict
```

预期转发器 inactive 期间仍能收到反馈。现在反过来，保持转发器 active，暂时停掉广播器，再恢复。

```bash
ros2 control switch_controllers --deactivate joint_state_broadcaster --strict
ros2 control switch_controllers --activate joint_state_broadcaster --strict
```

如果它是唯一发布者，停用期间就没有新的关节消息。robot_state_publisher 缺少新角度，无法据此更新活动关节的 TF。RViz 里的模型停住了，能据此判断电机停了吗？不能。显示和控制用的是两条路径。

```mermaid
flowchart TD
    A["硬件 read"] --> B["状态接口"]
    B --> C["轨迹控制器"]
    C --> D["命令接口"]
    B --> E["JointStateBroadcaster"]
    E --> F["/joint_states"]
    F --> G["robot_state_publisher"]
    G --> H["动态 TF"]
    F --> I["MoveIt 当前关节状态"]
```

这也解释了为什么轨迹控制器能直接读到反馈，MoveIt 却可能报告当前关节状态过旧。遇到这种现象，检查话题发布者、关节名、时间戳以及各节点是否共用同一时钟。

参考 [Humble 状态广播器文档](https://control.ros.org/humble/doc/ros2_controllers/joint_state_broadcaster/doc/userdoc.html)。

---

[常用控制器与广播器详解](/wiki/2023-12-30-ros2-tutorial/1500-0050-1100-controllers) · 下一篇 [11.4 JointTrajectoryController](/wiki/2023-12-30-ros2-tutorial/1500-0050-1100-0400-jointtrajectorycontroller)
