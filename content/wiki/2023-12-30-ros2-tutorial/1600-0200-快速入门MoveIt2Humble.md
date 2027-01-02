---
title: "快速入门 MoveIt 2（Humble）"
visibility: public
---

> 假设你已经用 ros2_control 控制好了七个关节。现在桌子上放了一个杯子，要求夹爪移动到杯口正上方 10 cm。你准备往控制器里发什么？

这套教程用 Ubuntu 22.04、ROS 2 Humble 和七自由度的 Franka Panda。先固定底座，夹爪保持张开，只考虑手臂怎么过去。第一章用模拟硬件，手边没有机械臂也能跟着做。

| 章节 | 带着什么问题读 |
| --- | --- |
| [第一章　规划与执行](/wiki/2023-12-30-ros2-tutorial/1600-0200-0100-gui-hua-yu-zhi-xing) | 点了 Plan，RViz 里的机械臂已经动了，为什么还要点 Execute？ |
| [第二章　环境搭建与 Panda 实例](/wiki/2023-12-30-ros2-tutorial/1600-0200-0200-panda) | 拖动末端时七个关节都变了，控制器收到任务了吗？ |
| [第三章　MoveGroupInterface 与第一个 C++ 程序](/wiki/2023-12-30-ros2-tutorial/1600-0200-0300-movegroupinterface) | plan() 返回的是错误码，轨迹存在哪里？ |
| [第四章　关节目标、位姿目标与笛卡尔直线运动](/wiki/2023-12-30-ros2-tutorial/1600-0200-0400-cartesian) | 末端向前移动 10 cm，怎样验证中途走的是直线？ |
| [第五章　URDF、SRDF 与 MoveIt 2 配置文件](/wiki/2023-12-30-ros2-tutorial/1600-0200-0500-urdf-srdf) | 明明有 panda_joint8，为什么只需要七个关节角？ |
| [第六章　正逆运动学与运动学插件](/wiki/2023-12-30-ros2-tutorial/1600-0200-0600-kinematics) | 夹爪不动，肘部为什么能换个位置？ |
| [第七章　Planning Scene 与碰撞检测](/wiki/2023-12-30-ros2-tutorial/1600-0200-0700-planningscene) | 轨迹原本能走，加一个盒子后，哪两个物体会碰撞？ |
| [第八章　OMPL、RRT、RRTConnect 与 RRT*](/wiki/2023-12-30-ros2-tutorial/1600-0200-0800-ompl) | 两个姿态都没撞，为什么不能直接连起来？ |
| [第九章　时间参数化与轨迹执行](/wiki/2023-12-30-ros2-tutorial/1600-0200-0900-totg) | 速度和加速度上限一起减半，运动时间会翻倍吗？ |
| [第十章　MoveIt 2 与 ros2_control 的轨迹执行](/wiki/2023-12-30-ros2-tutorial/1600-0200-1000-execution) | 点下 Execute，哪个节点把第一个关节的命令交给硬件？ |

## 后续学习路线（计划）

| 阶段 | 章节与内容 |
| --- | --- |
| 单臂工程 | 11. Setup Assistant 与自定义机械臂 → 12. Gazebo 仿真 → 13. MoveIt Servo → 14. MoveIt Task Constructor 抓取 |
| 双臂建模与控制 | 15. 双臂 Xacro 与 TF 树 → 16. SRDF 与左右臂、双臂规划组 → 17. 双臂控制器配置 → 18. 独立规划与执行 |
| 双臂协作 | 19. 联合规划与碰撞检测 → 20. 轨迹同步 → 21. 相对位姿约束与协同搬运 → 22. 物体交接 |
| 移动操作 | 23. 底盘与双臂统一建模 → 24. Nav2 与 MoveIt 2 集成 → 25. 视觉定位与抓取 → 26. BehaviorTree.CPP 任务编排 → 27. 全身运动规划 → 28. 移动双臂综合仿真 |

双臂阶段先让两台 Panda 分别去拿自己的杯子，再让它们一起抬一块板。前一个任务要避免两臂互撞，后一个任务还要求运动过程中两个夹爪的相对位姿保持不变。
