---
title: "11.2 ForwardCommandController"
visibility: public
---

给两个关节发 `[0.3, -0.2]`，消息里没写关节名。凭什么第一个数就给 joint1？

## 数组下标由谁决定？

按[第十一章的实验准备](/wiki/2023-12-30-ros2-tutorial/1500-0050-1100-controllers)启动 mini。打开 controllers.yaml，先找实例名，再看它自己的参数。

```yaml
controller_manager:
  ros__parameters:
    forward_position_controller:
      type: forward_command_controller/ForwardCommandController

forward_position_controller:
  ros__parameters:
    joints: [joint1, joint2]
    interface_name: position
```

把 `joints` 中的每个名字和 `interface_name` 拼起来，就得到了这次要写的接口。`data[0]` 给 `joint1/position`，`data[1]` 给 `joint2/position`。交换 YAML 里的关节顺序，同一条消息控制的方向就可能变了。

```bash
ros2 topic info /forward_position_controller/commands -v
ros2 topic pub --once /forward_position_controller/commands \
  std_msgs/msg/Float64MultiArray "{data: [0.3, -0.2]}"
```

插件订阅的 `~/commands` 中，波浪号代表节点的私有命名空间。这里节点名是 forward_position_controller，所以得到上面的完整路径。这个输入没有每次执行的成功回执。想知道到没到，另开终端观察 `ros2 topic echo /joint_states`，再发一次回零命令。

```bash
ros2 topic pub --once /forward_position_controller/commands \
  std_msgs/msg/Float64MultiArray "{data: [0.0, 0.0]}"
```

## 只发一次，谁让它慢慢转？

订阅回调把消息交给实时缓冲区。控制循环里的 update 取到数组，检查长度，再按配置顺序写命令接口。MiniSystem 的 write 保存目标，下次 read 才计算模拟关节的新位置。

看一眼模拟硬件的计算，下面把向量简化成了单个关节。

```cpp
const double alpha = 1.0 - std::exp(-dt / 0.2);
const double step = alpha * (target - position);
position += step;
velocity = step / dt;
```

假设起点是零，目标为 0.3 rad，控制周期恰好 0.01 s。第一次响应时 alpha 约为 0.0488，只走了 0.0146 rad。经过 0.2 s，位置约为 0.190 rad。**指令一步跳到了 0.3，反馈才是逐渐靠近的那条曲线。** 这段动态特性来自 MiniSystem。

## C++ 里要发什么？

下面是已有 rclcpp 节点内的片段，工程需依赖 std_msgs。把发布器保存在成员变量中，初始化时创建，在订阅端就绪后由按钮或定时器回调调用 publish。

```cpp
// #include <std_msgs/msg/float64_multi_array.hpp>
using Command = std_msgs::msg::Float64MultiArray;
// 类成员
rclcpp::Publisher<Command>::SharedPtr command_pub_;

// 节点构造函数内
command_pub_ = create_publisher<Command>("/forward_position_controller/commands", 10);

// 回调内
Command cmd;
cmd.data = {0.3, -0.2};
command_pub_->publish(cmd);
```

## 两个常见问题

- 只发 `[0.3]` 能让 joint2 原地不动吗？这个实例需要两个值，长度不匹配会报错。要只管 joint1，可以单独配置只申请 joint1 的实例，先释放冲突的命令接口。
- 把 position 改成 velocity 就能调速吗？先看 URDF。MiniSystem 有 velocity **状态**接口，硬件却没有导出 velocity **命令**接口。可以换回第六章的模拟轮子练习速度转发。

参考 [Humble 命令转发器文档](https://control.ros.org/humble/doc/ros2_controllers/forward_command_controller/doc/userdoc.html)。

---

[常用控制器与广播器详解](/wiki/2023-12-30-ros2-tutorial/1500-0050-1100-controllers) · 下一篇 [11.3 JointStateBroadcaster](/wiki/2023-12-30-ros2-tutorial/1500-0050-1100-0300-jointstatebroadcaster)
