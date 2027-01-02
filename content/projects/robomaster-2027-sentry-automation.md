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

作为燕山大学燕鹰战队的哨兵机器人负责人，我用 C++ 和 ROS 2 设计并开发上位机软件，负责底层通信、双雷达定位建图、自主导航和任务决策。上下位机以 1 kHz 双向通信，时间同步误差在 1 ms 以内。50 次实车导航测试中，到点成功率为 96%，平均到点误差小于 0.1 m。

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

我用 Boost.Asio 开发了 Linux 上位机与 STM32 之间的 USB CDC 异步通信模块。程序通过多线程收发运动指令和状态反馈，对数据帧进行 CRC16 校验，断线后自动重连。在 1 kHz 双向通信测试中，系统连续稳定运行超过 2 小时。

我在一次往返通信中分别记录上下位机的发送和接收时刻，用这四个时间戳估计通信延迟并补偿时钟偏差。同步误差控制在 1 ms 以内，便于将多路传感器数据与底盘反馈对齐。

## 当前进展

我将双雷达融合后的点云接入 Point-LIO，用 small_gicp 完成重定位，并通过 Nav2 规划路径和避障。50 次实车导航测试中，机器人有 48 次成功到达目标点，到点成功率为 96%，平均到点误差小于 0.1 m。

仓库中的[双雷达验收记录](https://github.com/tungchiahui/ysu2026_rm_sentry/blob/12b4394cdb813083b9aee84bc018016fa1204e31/src/dual_lidar_fusion/README.md#验收记录)涵盖早期静态实机测试，包括双路同步、单路回退和 RViz 点云检查。
