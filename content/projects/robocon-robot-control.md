---
title: 全国大学生机器人大赛 ROBOCON 机器人电控系统
visibility: public
date: null
project:
  featured: true
  order: 30
  status: completed
  period: 2022-09/2024-06
  cover: https://cdn.tungchiahui.cn/tungwebsite/assets/images/undate/2026/12/12/1797084109350-dac59e21.webp
  code: https://github.com/SDUTVINCI/ROBOCON_VINCI/tree/main/0.Historical_ROBOCON/2023ROBOCON
  demo: null
  video: null
  tags: [C++, STM32, FreeRTOS, CAN, UART, DMA, PID, IMU]
---

作为山东理工大学 Vinci 机器人队队长兼电控组组长，我负责两届 ROBOCON 机器人的电控设计与整机联调。我在 STM32 和 FreeRTOS 上实现舵轮与麦克纳姆轮底盘控制，结合 IMU 姿态反馈和串级 PID 纠正航向偏差，将稳态航向误差控制在 ±1° 以内。两届比赛共获个人及团体奖项 10 项，最高为国家级二等奖。

## 个人职责

我协调机械与电控组的研发，完成两种全向底盘的运动学建模与解算。我用 FreeRTOS 分别调度传感器采集和执行机构控制任务，通过 CAN 总线控制多台电机，用 UART 和 DMA 异步接收遥控器数据，减少控制任务等待数据的时间。

## 2023 赛季技术实现

以下以已归档的 2023 赛季工程为例，分别介绍 ER 舵轮底盘和 RR 麦克纳姆轮底盘。文中的源码链接均指向该赛季。

### 实时任务与电机反馈

两台车都把底盘控制放在独立的 FreeRTOS 任务里。控制任务读取遥控输入与当前模式，更新底盘姿态和运动目标，再根据电机反馈做 PID 闭环，通过 CAN 下发控制量。两套底盘的差别主要在底盘指令如何转换成轮组目标。

板级代码配置 CAN 接收，反馈模块将报文中的转速和编码器角度更新到对应电机的状态，再由底盘任务读取这些状态。编码器跨零时维护累计角度，给位置环提供连续反馈。这样排查单轮异常时，可以依次核对电机反馈、目标值和控制输出，确定问题在哪一层。 [CAN 反馈处理源码](https://github.com/SDUTVINCI/ROBOCON_VINCI/blob/a05c2ae8a1f8f96dcbb7f6363ecbc1138238122a/0.Historical_ROBOCON/2023ROBOCON/ER/applications/Src/CAN_receive.c)

### ER 舵轮的转向与行走

ER 的舵轮方案分别计算行走轮的速度和舵轮的角度，并分别做闭环控制。航向由 IMU 提供，平面位置由 OPS9 提供，两路数据进入同一底盘状态。 [ER 底盘控制源码](https://github.com/SDUTVINCI/ROBOCON_VINCI/blob/a05c2ae8a1f8f96dcbb7f6363ecbc1138238122a/0.Historical_ROBOCON/2023ROBOCON/ER/applications/Src/chassis_api.c)

舵轮用位置外环生成期望转向速度，再由速度内环计算电机输出。平移时，程序结合上一周期的舵角判断转向方向，需要时采用等效舵角并反转行走轮，减少舵轮转过的角度。行走和转向命令分别走 CAN1 与 CAN2，联调时可分开检查转向到位与轮速跟踪。 [舵轮串级控制源码](https://github.com/SDUTVINCI/ROBOCON_VINCI/blob/a05c2ae8a1f8f96dcbb7f6363ecbc1138238122a/0.Historical_ROBOCON/2023ROBOCON/ER/applications/Src/pid_user.c)

### RR 麦克纳姆的轮速与航向

RR 的麦克纳姆底盘将前进、横移和旋转指令分配给四个轮子，再把基于 IMU 的航向修正叠加到各轮目标速度上。航向环处理车体朝向偏差，速度环负责跟踪各轮的最终目标。 [RR 底盘控制源码](https://github.com/SDUTVINCI/ROBOCON_VINCI/blob/a05c2ae8a1f8f96dcbb7f6363ecbc1138238122a/0.Historical_ROBOCON/2023ROBOCON/RR/applications/Src/chassis_api.c)

航向状态记录零点和跨周圈数，便于把 IMU 的角度读数转换成连续航向。主动转向时，程序更新航向参考，随后用新的参考维持车头方向。归档中的 RR 实现对小于 2.5° 的航向误差关闭补偿，避免微小漂移持续修正轮速。PID 实现也分别限制积分项和输出，控制饱和时的积分累积。 [PID 源码](https://github.com/SDUTVINCI/ROBOCON_VINCI/blob/a05c2ae8a1f8f96dcbb7f6363ecbc1138238122a/0.Historical_ROBOCON/2023ROBOCON/RR/applications/Src/pid.c)

## 整车联调与项目成果

2023 赛季结束后，两套底盘的固件工程随队伍仓库一起归档。归档保留了底盘任务、轮组解算、航向控制和板级 CAN 通信代码，可以对照查看两种底盘各自的控制链路。

两套实现可以沿相同的顺序联调。先核对电机编号、正反向和编码器读数，再检查整车前进、横移和转向，最后看转向结束后能否稳定维持航向。ER 额外关注舵轮过零和换向时的轮速变化，RR 则关注横移时四轮目标的符号与实际方向是否一致。这些检查把机械安装、传感器反馈和 PID 整定分开，方便在整车问题出现时定位原因。
