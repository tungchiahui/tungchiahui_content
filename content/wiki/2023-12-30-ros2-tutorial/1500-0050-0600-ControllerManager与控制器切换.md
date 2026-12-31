---
title: "Controller Manager、YAML 与控制器切换"
visibility: public
---

上一章我们追到了 `info_.joints[0].name`，知道左前轮的名字是 `fl_joint`。现在反过来问，往 `/wheels/commands` 发 `[10, 0, 0, 0]`，**究竟是谁决定第一个 10 交给左前轮？**

先给结论。在第四章的 `ForwardCommandController` 里，数组下标由控制器的 `joints` 列表决定。控制器按名字申请接口，硬件插件再把这个名字绑定到自己的变量。两边下标恰好相同，容易让人误以为它们必须相同。

## 6.1 为什么 YAML 里写了两遍 wheels？

这是第四章 [controllers.yaml](https://github.com/tungchiahui/tungchiahui_content/blob/main/examples/ros2-control-humble/wheel_demo/config/controllers.yaml) 的完整内容。

```yaml
controller_manager:
  ros__parameters:
    update_rate: 250
    joint_state_broadcaster:
      type: joint_state_broadcaster/JointStateBroadcaster
    wheels:
      type: forward_command_controller/ForwardCommandController

wheels:
  ros__parameters:
    joints: [fl_joint, fr_joint, rl_joint, rr_joint]
    interface_name: velocity
```

先用一句话读完这份配置。管理器以 250 Hz 为目标频率运行，名叫 `wheels` 的控制器使用速度转发插件，按左前、右前、左后、右后的顺序接收四个角速度。

为什么要分成上下两段？看参数属于哪个节点就明白了。

| 参数属于谁 | 参数名 | 回答的问题 |
| --- | --- | --- |
| `/controller_manager` | `update_rate` | 整个控制循环多久执行一次？ |
| `/controller_manager` | `wheels.type` | 需要创建 wheels 时，加载哪个插件类？ |
| `/wheels` | `joints` | 这个实例要控制哪些关节，顺序是什么？ |
| `/wheels` | `interface_name` | 对每个关节写入哪一种命令？ |

用你熟悉的 C++ 打个比方。上面一段给工厂一个类型名，下面一段给创建出来的对象传配置。同一个类可以创建两个实例。稍后我们就用它再创建一个只管左前轮的 `left_test`。

**只在 YAML 里写好 `wheels.type`，控制器就会自己跑起来吗？** 不会。你只是告诉管理器去哪里找这个类，还需要有人发起加载、配置和激活请求。

## 6.2 谁在运行？谁只是来发请求？

第四章的 Launch 文件里有三行值得放在一起看。这里省略了日志和重映射参数。

```python
Node(package='controller_manager', executable='ros2_control_node',
     parameters=[config]),
spawn('joint_state_broadcaster'),
spawn('wheels'),
```

`ros2_control_node` 是可执行程序。[它的 main()](https://github.com/ros-controls/ros2_control/blob/humble/controller_manager/src/ros2_control_node.cpp) 创建 Controller Manager 节点，把它交给 Executor，并启动控制线程执行 `read → update → write`。

`spawn('wheels')` 是我们在 Launch 文件里写的辅助函数。它启动另一个可执行程序 `spawner`。这个程序通过 ROS 2 服务请求管理器加载控制器，默认完成激活后就可以退出。

```mermaid
flowchart TD
    L["demo.launch.py"] --> P["ros2_control_node 进程"]
    L --> S["spawner wheels 临时进程"]
    P --> M["/controller_manager 节点"]
    S -->|服务请求| M
    M -->|加载并管理| W["/wheels 控制器节点"]
    M -->|加载并管理| J["/joint_state_broadcaster 节点"]
    M --> R["Resource Manager"]
    R --> H["WheelSystem 硬件插件"]
```

所以看到 `spawner` 正常退出时，先别急着排查崩溃。执行 `ros2 control list_controllers`，如果 `wheels` 还是 `active`，就说明控制器仍由管理器托管。**ROS 2 节点和 Linux 进程不必一一对应。** 在这个示例中，管理器和两个控制器节点都运行在同一个进程内。

## 6.3 加载、配置、激活到底差在哪儿？

假设现在要创建 `wheels`，我们跟着 [Humble 的 spawner](https://github.com/ros-controls/ros2_control/blob/humble/controller_manager/controller_manager/spawner.py) 走一遍。

```mermaid
sequenceDiagram
    participant S as spawner
    participant M as Controller Manager
    participant W as wheels
    participant R as Resource Manager
    S->>M: load_controller
    M->>W: 根据 type 创建并初始化插件
    M-->>S: unconfigured
    S->>M: configure_controller
    M->>W: 读取参数，建立命令订阅
    M-->>S: inactive
    S->>M: switch_controller 请求激活
    M->>R: 申请四个速度命令接口
    R-->>M: 借出接口句柄
    M->>W: assign_interfaces 后激活
    M-->>S: active
```

图中返回的状态表示各步成功后的结果，实际服务响应并不一定包含这些状态字符串。

| 阶段 | 管理器和控制器做了什么 | 此时能给轮子写命令吗 |
| --- | --- | --- |
| Load | 根据 `wheels.type` 用 pluginlib 创建实例，进入 `unconfigured` | 不能 |
| Configure | 读取关节列表、准备接口名、订阅 `~/commands`，进入 `inactive` | 不能 |
| Activate | 借到命令接口，交给控制器，激活后参与周期更新 | 能，在 `update()` 中写入 |

这就解释了一个挺容易误判的现象。你用 `ros2 topic info /wheels/commands` 发现有订阅者，发了速度却没有反应。订阅可以在配置阶段就建好，这时控制器可能仍是 `inactive`。

在一个尚未加载该控制器的环境中，`spawner --load-only` 停在第一步，`spawner --inactive` 停在第二步，默认走完第三步。别对已经由第四章 Launch 启动的 `wheels` 重复执行这三种命令。

## 6.4 第一个 10 是怎样写进硬件的？

[ForwardCommandController](https://github.com/ros-controls/ros2_controllers/blob/humble/forward_command_controller/src/forward_command_controller.cpp) 根据 YAML 做的关键操作可以简化为下面几行。

```cpp
for (const auto & joint : params_.joints) {
  command_interface_types_.push_back(joint + "/" + params_.interface_name);
}
```

当 `interface_name` 为 `velocity` 时，四个字符串按顺序就是 `fl_joint/velocity`、`fr_joint/velocity`、`rl_joint/velocity` 和 `rr_joint/velocity`。

激活时，[Controller Manager](https://github.com/ros-controls/ros2_control/blob/humble/controller_manager/src/controller_manager.cpp) 根据控制器声明的名字，调用 `claim_command_interface()` 借出接口，再用 `assign_interfaces()` 交给控制器。收到消息以后，[转发控制器的 update()](https://github.com/ros-controls/ros2_controllers/blob/humble/forward_command_controller/src/forward_controllers_base.cpp) 检查数组长度，然后逐项写入。

```cpp
command_interfaces_[index].set_value((*joint_commands)->data[index]);
```

现在只交换 YAML 中前两个名字，保持 Xacro 和 C++ 原样。

```yaml
joints: [fr_joint, fl_joint, rl_joint, rr_joint]
```

对于同一条 `[10, 0, 0, 0]`，结果就变了。

```mermaid
flowchart TD
    A["消息 data[0] = 10"] --> B["原配置第一个是 fl_joint"]
    A --> C["交换后第一个是 fr_joint"]
    B --> D["fl_joint/velocity"]
    C --> E["fr_joint/velocity"]
    D --> F["model_.command[0] = 10"]
    E --> G["model_.command[1] = 10"]
```

看右边这条路径。**消息的第 0 项写进了硬件数组的第 1 项。** 控制器通过名称找到右前轮，右前轮在硬件插件中仍绑定到 `&model_.command[1]`。这就是上一章留下的答案。下面的实验继续使用原配置，无需真的改文件。

## 6.5 实验：从四轮控制切换到单轮调试

假设左前轮编码器方向可疑，你想只给它发一个速度，其他三个轮子保持静止，同时继续看四轮反馈。我们复用同一个插件类，创建第二个控制器 `left_test`。

> [!WARNING]
> 只在第四章的模拟硬件上实验。Humble 的这个转发控制器停用时会重置收到的消息缓存，代码里没有把四个硬件命令逐个写零。第四章的 Model 还会保留旧速度。切换前先发零，看到反馈为零再继续。

**第一步，启动第四章的工程。** 假设工作区已编译，在终端 A 执行。

```bash
source /opt/ros/humble/setup.bash
source ~/wheel_ws/install/setup.bash
export ROS_DOMAIN_ID=73
ros2 launch wheel_demo demo.launch.py
```

终端 B 同样加载环境，先验证两段 YAML 的归属。

```bash
source /opt/ros/humble/setup.bash
source ~/wheel_ws/install/setup.bash
export ROS_DOMAIN_ID=73
ros2 param get /controller_manager wheels.type
ros2 param get /wheels joints
ros2 control list_controllers
ros2 control list_hardware_interfaces
```

**第二步，只配置单轮控制器，先不激活。** 下面在终端 B 创建临时配置，不改原工程。

```bash
cat > /tmp/left_test.yaml <<'YAML'
left_test:
  ros__parameters:
    joints: [fl_joint]
    interface_name: velocity
YAML

ros2 run controller_manager spawner left_test \
  -c /controller_manager --inactive \
  --controller-type forward_command_controller/ForwardCommandController \
  --param-file /tmp/left_test.yaml

ros2 control list_controllers
```

预期 `wheels` 和 `joint_state_broadcaster` 都是 `active`，`left_test` 是 `inactive`。两个控制器可以同时加载、配置。冲突发生在它们同时申请 `fl_joint/velocity` 的写权限时。状态广播器只读反馈，可以一直运行。

**第三步，停车并交接接口。** 先执行下面两条，确认四个速度都为零。

```bash
ros2 topic pub --once /wheels/commands std_msgs/msg/Float64MultiArray \
  '{data: [0.0, 0.0, 0.0, 0.0]}'
ros2 topic echo /joint_states --once
```

把停用旧控制器和激活新控制器放在同一个切换请求里。

```bash
ros2 control switch_controllers --strict --deactivate wheels --activate left_test
ros2 control list_controllers
ros2 control list_hardware_interfaces
```

| 检查项 | 切换前 | 成功切换后 |
| --- | --- | --- |
| `wheels` | active | inactive |
| `left_test` | inactive | active |
| 左前轮速度命令接口 | wheels 占用 | left_test 占用 |
| 其余三个速度命令接口 | wheels 占用 | 无人占用 |
| `joint_state_broadcaster` | active | active |

这里有个细节。两次看左前轮，可能都显示 `claimed`。这个标记只说明有人占用，想确认是谁，还要结合控制器状态和所申请的接口看。切换失败时先重新查询状态，不要继续发非零命令。

**第四步，单独给左前轮发速度。**

```bash
ros2 topic pub --once /left_test/commands std_msgs/msg/Float64MultiArray \
  '{data: [5.0]}'
ros2 topic echo /joint_states --once
```

为什么这次只发一个数？因为 `left_test` 只申请了一个接口。找出 `name` 中 `fl_joint` 的下标，查看 `velocity` 同一下标的值，预期为 5 rad/s。其他三个速度应保持为零。

**第五步，停下左前轮，确认反馈归零后再恢复四轮控制。**

```bash
ros2 topic pub --once /left_test/commands std_msgs/msg/Float64MultiArray \
  '{data: [0.0]}'
ros2 topic echo /joint_states --once
```

```bash
ros2 control switch_controllers --strict --deactivate left_test --activate wheels
ros2 control list_controllers
ros2 control unload_controller left_test
```

## 6.6 以后遇到“话题有数据，轮子没动”，先查什么？

按一条命令实际经过的顺序查，通常比直接翻串口代码快。

| 想确认的事 | 检查方法 |
| --- | --- |
| 控制器实例存在且已激活吗？ | `ros2 control list_controllers` |
| 第一个数给哪个轮子，数组要多长？ | `ros2 param get /wheels joints` |
| 目标话题有没有订阅者？ | `ros2 topic info /wheels/commands` |
| 速度命令接口是否存在、是否被借走？ | `ros2 control list_hardware_interfaces` |
| 硬件本身是否激活？ | `ros2 control list_hardware_components` |
| 电机反馈是否真的变化？ | 对照 `/joint_states` 的 name、velocity 和 position |

最后想想，刚才从四轮控制换成单轮调试，为什么不用重启 STM32，也不用重建硬件插件？因为这次改变的是**哪个控制器有权写哪些接口**。硬件一直在那里，状态广播器也能一直读反馈。

下一章沿着这个思路写自己的麦轮控制器。把四个轮速换成 `vx、vy、wz` 作为输入，看看订阅回调和 `update()` 各自应该做什么。
