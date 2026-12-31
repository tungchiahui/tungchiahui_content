---
title: RoboMaster 2027 哨兵机器人自主导航与决策系统
visibility: public
date: null
project:
  featured: true
  order: 10
  status: ongoing
  period: 2026-09/present
  cover: https://cdn.tungchiahui.cn/tungwebsite/assets/images/undate/2026/12/11/1796979413941-8c51cae8.webp
  code: https://github.com/tungchiahui/ysu2026_rm_sentry
  demo: null
  video: null
  tags: [C++20, ROS 2, Point-LIO, small_gicp, Nav2, BehaviorTree.CPP, Boost.Asio, USB CDC, STM32]
---

作为燕山大学燕鹰战队的哨兵机器人负责人，我用 C++ 和 ROS 2 Humble 开发上位机软件，负责传感器接入、运动控制与实车联调。我融合两路激光雷达点云，集成 Point-LIO、small_gicp 和 Nav2 实现定位建图与自主避障，并用行为树协调巡逻、目标点导航和云台扫描。

## 个人职责

我负责上位机软件的系统集成。为了让仿真和实车使用相同的导航接口，我核对了雷达外参、车体坐标变换和底盘反馈，完成上位机与 STM32 的通信对接，并开发了自动生成三维点云地图与二维栅格地图的工具。

## 技术实现

### 机器人模型与坐标关系

机器人描述使用 XMacro 组合车体和传感器模型，生成 SDF，并转换为用于发布关节状态与 TF 的 URDF。工程保留仿真和实车描述入口，便于各自表达模型和传感器的安装关系。实车模型修改后，可以先在 RViz 查看车体、坐标轴和扫描的相对位置，再进入建图调试。这样能较早定位模型与硬件安装不一致的问题。 [机器人描述源码](https://github.com/tungchiahui/ysu2026_rm_sentry/tree/12b4394cdb813083b9aee84bc018016fa1204e31/src/robot_description)

### 里程计与全局重定位

工程以北极熊导航为基础，在 ROS 2 Humble 上维护独立的仿真和实车导航入口。实车由 Point-LIO 提供激光惯性里程计，建图时记录点云，使用已有地图导航时由 small_gicp 完成重定位。Nav2 在地图、定位和障碍物信息的基础上做路径规划与导航控制。 [导航启动与配置源码](https://github.com/tungchiahui/ysu2026_rm_sentry/tree/12b4394cdb813083b9aee84bc018016fa1204e31/src/pb2025_sentry_nav/pb2025_nav_bringup)

里程计和重定位承担不同的职责。前者连续估计车体运动，后者将已配准的当前点云与先验点云地图匹配，发布地图坐标系对里程计坐标系的修正。联调时会分别关注这两路输出。车体短时间的运动估计和在整张地图上的位置对齐，可以据此独立检查。 [点云重定位模块](https://github.com/tungchiahui/ysu2026_rm_sentry/tree/12b4394cdb813083b9aee84bc018016fa1204e31/src/pb2025_sentry_nav/small_gicp_relocalization)

### 地图产物与数据回放

建图工作流保留两种产物。三维 PCD 点云用于点云观察和后续重定位，二维 PGM 与 YAML 描述占据栅格及其空间参考，供导航使用。仓库中的离线工具可以从录制数据导出逐帧点云和传感器位姿，并将整理后的点云转换为二维栅格。地图处理结果可以追溯到原始记录。 [离线地图处理工具](https://github.com/tungchiahui/ysu2026_rm_sentry/tree/12b4394cdb813083b9aee84bc018016fa1204e31/src/mapping_tools)

工程也提供 rosbag 录制和回放入口。一份带传感器数据及坐标变换的记录可以用来复看异常，再比对不同配置下的结果。仿真适合先检查导航节点和消息接口，回放适合复现已有问题，实际安装与车辆运动相关的现象则在实车上核对。

### 双雷达输入与诊断

传感器侧保留了单雷达输入，也加入了 Livox Mid-360 与 Agras 版 Mid-360 的双雷达融合。融合放在里程计输入之前，诊断可以查看两路点云的对齐、时钟状态和当前输出来源。这样在地图表现异常时，可以先判断问题是否来自点云输入。

两路数据来自不同设备，空间变换和时间一致性需要分别检查。仓库把用于观察对齐情况的点云预览与提供给里程计的正式输入分开，测试覆盖同步状态变化、数据缺失和单路回退。诊断记录能说明当时实际采用了哪一路输出，便于把地图异常和相应的传感器状态对应起来。

针对单雷达的感知盲区，我按时间窗口匹配两路扫描，用外参将点云变换到同一坐标系，再对齐每个点的时间戳，向 Point-LIO 提供融合后的点云。

### 行为树与任务调度

我用 BehaviorTree.CPP 组织巡逻和目标点导航，通过 ROS 2 Action 下发任务并跟踪执行状态。行为树并行调度移动、云台扫描和底盘自旋，根据各任务的状态反馈判断是否继续执行，出现异常时可以中断任务。

### 上下位机通信与时钟同步

为满足底盘和云台的高频控制需求，我用 Boost.Asio 实现了 Linux 上位机与 STM32 之间的 USB CDC 虚拟串口异步通信。程序通过多线程处理收发事件，对数据帧进行 CRC16 校验，下发运动指令并接收状态反馈。

上下位机的时钟存在偏差，数据传输也需要时间。我在一次往返通信中分别记录两端的发送和接收时刻，用这四个时间戳估计通信延迟并补偿时钟偏差，让传感器数据与底盘反馈能按同一时间基准对齐。

## 当前进展

仓库已归档仿真与实车启动配置、点云地图处理工具，以及双雷达的软件测试和静态实机记录。已有记录覆盖双路同步、单路回退和 RViz 中的点云检查。下一阶段验证机器人移动时的双雷达建图与导航闭环。 [双雷达验收记录](https://github.com/tungchiahui/ysu2026_rm_sentry/blob/12b4394cdb813083b9aee84bc018016fa1204e31/src/dual_lidar_fusion/README.md#验收记录)
