---
title: 2027全国大学生机器人大赛RoboMaster哨兵机器人全自动化
visibility: private
date: null
project:
  featured: false
  order: 30
  status: ongoing
  period: 2026-09/present
  cover: https://cdn.tungchiahui.cn/tungwebsite/assets/images/undate/2026/12/11/1796979413941-8c51cae8.webp
  code: https://github.com/tungchiahui/ysu2026_rm_sentry
  demo: null
  video: null
  tags: [ROS 2, Nav2, Livox Mid-360, STM32]
---

在 2027 赛季 RoboMaster 哨兵机器人自动化项目中，我在燕山大学燕鹰战队算法组参与自主导航开发，主要做机器人模型与传感器接入、场地建图、基于地图的重定位，以及实车导航联调。仓库已保留实车启动配置和双雷达静态验收记录。

## 个人职责

我的工作集中在导航与硬件的交界处。车体模型里的传感器外参需要和实车安装一致，雷达输出、TF 和底盘反馈才能在同一坐标体系下使用。我也参与上位机与 STM32 底盘的通信对接，把导航计算与实车运动反馈接起来。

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

## 当前进展

仓库已归档仿真与实车启动配置、点云地图处理工具，以及双雷达的软件测试和静态实机记录。已有记录覆盖双路同步、单路回退和 RViz 中的点云检查。下一阶段验证机器人移动时的双雷达建图与导航闭环。 [双雷达验收记录](https://github.com/tungchiahui/ysu2026_rm_sentry/blob/12b4394cdb813083b9aee84bc018016fa1204e31/src/dual_lidar_fusion/README.md#验收记录)
