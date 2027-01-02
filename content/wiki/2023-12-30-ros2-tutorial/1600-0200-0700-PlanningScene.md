---
title: "Planning Scene 与碰撞检测"
visibility: public
---

第六章求出了两组关节角，夹爪位姿相同，肘部附近却相差约 91.5 mm。要是把一根立柱放在其中一个肘部旁边，这两组解还能随便选吗？

这次在 Panda 的模拟场景里做个实验。先算一条轨迹，在它经过的地方放一个盒子，然后保持起点和终点不变，再算一次。我们要看到具体的碰撞双方，不能只凭 RViz 里的动画判断。

## 谁知道盒子在哪里？

你在 RViz 里画了一个 Marker，能看见它，但规划器可能完全不知道它。用 CollisionObject 把几何体加入 move_group 的场景，它才会参与相应的碰撞检查。已知尺寸和位置的物体不需要点云。

| 类型 | 这次怎么用 |
| --- | --- |
| RobotModel | 从 URDF 和 SRDF 得到机器人结构、碰撞模型和规划组 |
| RobotState | 记录某一帧关节角，计算所有连杆的位置 |
| PlanningScene | 在本进程中检查给定姿态是否碰撞 |
| PlanningSceneInterface | 把盒子加入或移出 move_group 维护的场景 |
| MoveGroupInterface | 请求 move_group 进行规划 |

```mermaid
flowchart TD
    A["同一个 CollisionObject"] --> B["本地 PlanningScene"]
    A --> C["PlanningSceneInterface"]
    C --> D["move_group 的场景"]
    D --> E["重新规划"]
    E --> F["新轨迹采样点"]
    F --> B
    G["旧轨迹中间点"] --> B
    B --> H["碰撞双方名称"]
```

用机器人模型新建的本地场景不会自动复制远端的桌子、点云和附着物。这就是示例为什么对同一个盒子操作两次。实验要求使用刚启动的空白 Panda 模拟环境。实际项目要检查在线场景，可以使用 PlanningSceneMonitor 或获取场景快照。

## 先让旧轨迹确实撞上盒子

[完整 C++ 源码](https://github.com/tungchiahui/tungchiahui_content/blob/main/examples/moveit2-humble/panda_plan/src/scene_demo.cpp)沿用第三章的 panda_plan。先从 ready 复制出两个姿态，第一关节分别设成 −0.8 和 +0.8 rad。它们是程序指定的虚拟起终点，和当前硬件位置无关。程序只调用 plan()，不调用 execute()。

如果随手写一个固定坐标，第一次规划可能刚好避开它。我们从旧轨迹取下标为点数除以二的采样点，按 joint_names 把 positions 写回 RobotState，更新正运动学，再计算盒子中心。

```cpp
const Eigen::Vector3d center = mid.getGlobalLinkTransform("panda_hand") *
                               Eigen::Vector3d(0, 0, 0.035);
```

这里取手掌局部 Z 轴前方 35 mm 的点，变换到模型坐标系。它是轨迹数组中间那一帧，未必对应总时间的一半。接着创建边长 8 cm 的盒子，姿态与模型坐标系对齐。

```cpp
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
```

第一段公式和上面代码里的 center 是同一行。盒子放进世界以后，位置固定，不会跟着下一次规划中的手掌走。

## 怎样查出是谁撞了谁？

下面的函数同时支持自碰撞检查和包含环境的碰撞检查。每次查询都新建结果对象，避免沿用上一次的接触记录。

```cpp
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
```

只关心有没有撞，看 res.collision。要知道谁撞了谁，打开 contacts 并给足记录数量。res.contacts 的键是一对名字，值保存该物体对的接触信息。碰撞点数量和碰撞物体对数量不能混为一谈。

```cpp
local.processCollisionObjectMsg(box);
hit(local, mid, true);
hit(local, mid, false);
```

即使手掌已经伸进盒子，第一次只检查自己和自己，也可能返回 false。第二次检查包含环境，预期能看到盒子 ID 和一个机器人连杆名。实际顺序、具体连杆以输出为准。

## 告诉规划器场景变了

```cpp
if (!world.applyCollisionObject(box)) {
    throw std::runtime_error("Remote ADD failed");
}
Arm::Plan after;
auto status = arm.plan(after);
```

同步提交盒子后要重新请求规划。旧 Plan 里已经存好的轨迹点不会自己变化。源码先确认旧中间点由无碰撞变成有碰撞，两个端点仍然有效，才向远端提交。新规划成功后，再把每个返回点放回本地场景检查。

## 编译并观察

将[更新后的功能包](https://github.com/tungchiahui/tungchiahui_content/tree/main/examples/moveit2-humble/panda_plan)放在 ~/ws_moveit/src/panda_plan。手动更新时增加 src/scene_demo.cpp，在 package.xml 加入 moveit_core 和 shape_msgs 两个 depend，并在 ament_package() 前追加下面的内容。

```cmake
find_package(moveit_core REQUIRED)
find_package(shape_msgs REQUIRED)
add_executable(scene_demo src/scene_demo.cpp)
target_compile_features(scene_demo PRIVATE cxx_std_17)
ament_target_dependencies(scene_demo rclcpp moveit_core moveit_ros_planning_interface
  geometry_msgs moveit_msgs shape_msgs tf2)
target_link_libraries(scene_demo Eigen3::Eigen)
install(TARGETS scene_demo DESTINATION lib/${PROJECT_NAME})
```

终端 1 使用 Ubuntu 22.04 与 ROS 2 Humble，启动独立模拟环境。

```bash
source /opt/ros/humble/setup.bash
source ~/ws_moveit/install/setup.bash
ros2 launch moveit2_tutorials demo.launch.py
```

终端 2 编译运行。

```bash
cd ~/ws_moveit
source /opt/ros/humble/setup.bash
source install/setup.bash
colcon build --packages-select panda_plan
source install/setup.bash
ros2 run panda_plan scene_demo
```

| 时机 | 预期观察 |
| --- | --- |
| 第一次暂停 | 看 Baseline points 和 sample，观察原轨迹 |
| 按一次回车 | 查看 Old sample with box 下方的接触对，RViz 中出现盒子 |
| 重新规划成功 | 查看 Replanned points 和 colliding samples，后者预期为 0 |
| 再按回车 | 删除本次创建的盒子并退出 |

如果提示 Box blocks an endpoint，盒子连起点或终点都挡住了。如果提示 Box missed the hand，先核对手掌的 collision 几何和局部偏移。若重新规划失败，检查模型、约束和规划时间，单次失败无法证明没有路。若中途强制结束进程留下了盒子，重启独立模拟环境再试。

采样点没有碰撞不代表连续运动已经得到证明，更不能当作实机安全验证。

## ACM 和第五章的 reason 有什么关系？

Allowed Collision Matrix 记录碰撞检查中允许接触的物体对。第五章 SRDF 的 disable_collisions 会影响初始矩阵。下面只对矩阵副本做一次局部实验，假设刚才输出的连杆名是 panda_hand。

```cpp
auto acm = local.getAllowedCollisionMatrix();
acm.setEntry("panda_hand", box.id, true);
collision_detection::CollisionRequest req;
collision_detection::CollisionResult res;
local.checkCollision(req, res, mid, acm);
```

true 表示允许这对接触。如果另一个手指也撞到盒子，整体结果仍可能是碰撞。这个副本没有发给 move_group，远端规划不受影响。普通挡块应该保留碰撞检查。

## 抓住杯子以后，杯子属于谁？

假设场景里已经有名为 cup 的杯子。抓住它以后，若仍把杯子固定在桌面，规划器就可能漏掉杯子在搬运过程中与货架的碰撞。下面是独立的接口示例，和挡块实验分开使用。

```cpp
const std::vector<std::string> fingers{
    "panda_leftfinger", "panda_rightfinger"
};
arm.attachObject("cup", "panda_hand", fingers);
```

panda_hand 是附着参考连杆，fingers 列出允许接触杯子的手指。按实际接触关系配置。先确认物理抓取已经成功，再通知场景并等到 getAttachedObjects 能查到 cup，然后规划搬运。放下后调用 `arm.detachObject("cup")`，确认世界物体已恢复、位姿正确。附着操作本身不会闭合夹爪。

双臂交接时，右手接触杯子和右手碰到左手是两件事。需要为杯子设置合适的接触例外，同时保留两只手之间的碰撞检查。

接着看[第八章　OMPL、RRT、RRTConnect 与 RRT*](/wiki/2023-12-30-ros2-tutorial/1600-0200-0800-ompl)，看看它怎样尝试新的关节配置，并用这些碰撞检查淘汰走不通的连接。

参考 [Humble Planning Scene 教程](https://moveit.picknik.ai/humble/doc/examples/planning_scene/planning_scene_tutorial.html)和 [MoveGroupInterface 教程](https://moveit.picknik.ai/humble/doc/examples/move_group_interface/move_group_interface_tutorial.html)。
