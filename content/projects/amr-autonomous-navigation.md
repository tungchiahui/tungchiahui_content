---
title: 四轮麦克纳姆 AMR 自主导航系统
visibility: public
date: null
project:
  featured: true
  order: 10
  status: ongoing
  period: 2023-12/present
  cover: https://cdn.tungchiahui.cn/tungwebsite/assets/images/2023/12/30/image1821.webp
  code: https://github.com/tungchiahui/CyberRobot_ROS2_Jazzy_WS
  demo: null
  video: null
  tags: [ROS2, SLAM, AMCL, NAV2, IMU, Gazebo, RViz2]
---

这是一个面向室内环境的四轮麦克纳姆 AMR 自主导航项目。我负责底盘控制和导航开发，在 ROS 2 Jazzy 上接通串口底盘、轮式里程计与激光扫描，支持二维建图、已有地图上的定位和目标点导航。

## 个人职责

从 2023 年 12 月起，我作为项目负责人维护底盘通信、里程计、传感器接入与导航配置。联调时要核对四轮的回传顺序和方向，也要检查车体、里程计与地图之间的坐标变换。测得的运动方向一致，导航发出的速度指令才能正确落到底盘上。

## 技术实现

### 串口通信与轮式里程计

底盘节点接收 ROS 的速度指令并通过串口发给下位机，同时读取四轮转速。节点根据麦克纳姆运动学计算车体的纵向、横向和旋转速度，再发布轮式里程计与 `odom` 到 `base_link` 的 TF。激光雷达输出二维扫描，IMU 通过独立节点提供姿态数据。 [底盘通信与里程计源码](https://github.com/tungchiahui/CyberRobot_ROS2_Jazzy_WS/tree/557c837f8b4dd94afd1698ce632513bf7fa45972/src/sensor04_odom_kc)

串口按字节异步接收，解析器根据帧头、长度、CRC16 和帧尾判断一包数据是否完整。底盘反馈包含四路转速和四路编码器位置。接收回调更新电机数据，里程计定时器从共享状态取出轮速，两者通过互斥锁保护。当前积分步长与定时器都设为 4 ms，实车排查时需要同时查看发布周期与串口反馈的新鲜度。 [串口封包与校验实现](https://github.com/tungchiahui/CyberRobot_ROS2_Jazzy_WS/blob/557c837f8b4dd94afd1698ce632513bf7fa45972/src/sensor04_odom_kc/src/serial_pack.cpp)

运动学先用轮半径把 RPM 转成轮缘线速度，再按轮序与安装方向求出车体坐标系下的三个速度分量。积分先用轮速推算航向变化，再把车体平面速度旋转到里程计坐标系累积位置。同一次回调用相同的时间戳和姿态发布里程计与 TF。当前这条积分链路以轮速为输入，IMU 姿态单独发布。 [麦克纳姆里程计实现](https://github.com/tungchiahui/CyberRobot_ROS2_Jazzy_WS/blob/557c837f8b4dd94afd1698ce632513bf7fa45972/src/sensor04_odom_kc/src/odom_mecX4.cpp)

### 建图、定位与导航参数

建图提供 SLAM Toolbox 和 Cartographer 两套配置。已有地图通过 Map Server 加载，AMCL 使用全向运动模型做定位。Nav2 采用 NavFn 做全局规划、DWB 做局部控制，并用激光扫描更新代价地图。当前 DWB 参数将横向速度限制为零，默认导航采用前进与转向，横移由底盘运动学与里程计链路支持。 [Nav2 参数配置](https://github.com/tungchiahui/CyberRobot_ROS2_Jazzy_WS/blob/557c837f8b4dd94afd1698ce632513bf7fa45972/src/nav05_navigation2/params/nav2.yaml)

建图和已有地图导航共用同一套底盘与雷达接口。SLAM Toolbox 读取激光扫描并使用轮式里程计提供的坐标关系，生成二维地图。导航时，由 AMCL 根据扫描与已有地图估计全局位置并广播 `map` 到 `odom` 的校正。这样短程运动由底盘里程计提供，地图定位持续校正累计漂移。 [AMCL 参数配置](https://github.com/tungchiahui/CyberRobot_ROS2_Jazzy_WS/blob/557c837f8b4dd94afd1698ce632513bf7fa45972/src/nav04_amcl_localization/params/amcl.yaml)

全局代价地图以地图坐标系为基准，局部代价地图以里程计坐标系为基准，随车体滚动。局部规划用激光观测更新障碍物，结合膨胀层处理车体周围的通行空间。联调时可以分别查看全局路径和局部轨迹，区分地图中的路径可达性问题和当前障碍物导致的局部控制问题。

### Gazebo 与实车联调

Gazebo Sim 通过 `ros_gz_bridge` 把速度指令、扫描、里程计和仿真时钟接到 ROS 侧。仿真和实车都能从 RViz2 查看扫描与坐标关系，便于复用导航调试流程。当前仿真的差速插件适合验证消息接口与二维导航，实车的独立联调重点是四轮符号、横移里程计和串口反馈稳定性。 [仿真桥接配置](https://github.com/tungchiahui/CyberRobot_ROS2_Jazzy_WS/blob/557c837f8b4dd94afd1698ce632513bf7fa45972/src/sim02_gzsim/launch/gazebo_sim_world.launch.py)

## 项目成果

仓库交付了 ROS 2 Jazzy 工作区、二维地图样例、机器人模型，以及实车和仿真的启动配置。导航链路可以分段调试。先建立稳定的底盘速度反馈与 TF，再检查扫描和地图是否对齐，最后验证规划与速度指令。实车建图界面也保留在项目封面里，能和源码中的建图、定位配置相互对照。
