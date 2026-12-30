---
title: "URDF、Xacro 与 HardwareInfo"
visibility: public
---

第四章写完了四轮模拟硬件插件。现在回头看 `src/system.cpp` 里的一行代码。

```cpp
const auto & name = info_.joints[i].name;
```

当 `i = 0` 时，`name` 是 `"fl_joint"`。可我们没在这个 C++ 文件里写过 `"fl_joint"`，也没打开过任何 XML 文件。**这个名字是谁填进去的？**

今天就沿着左前轮走一遍，最后用一个小程序把 Humble 解析出来的内容直接打印出来。

## 5.1 为什么一个轮子要写两次 joint？

先把第四章的 [base.urdf.xacro](https://github.com/tungchiahui/tungchiahui_content/blob/main/examples/ros2-control-humble/wheel_demo/urdf/base.urdf.xacro) 展开，只看左前轮。下面省略了另外三个轮子，单独拿这一段启动会被第四章的四轮数量检查拦住。

```xml
<robot name="demo_base">
  <link name="base_link"/>
  <link name="fl_link"/>

  <joint name="fl_joint" type="continuous">
    <parent link="base_link"/>
    <child link="fl_link"/>
    <origin xyz="0.085 0.093 0"/>
    <axis xyz="0 1 0"/>
  </joint>

  <ros2_control name="FourWheels" type="system">
    <hardware>
      <plugin>wheel_demo/WheelSystem</plugin>
    </hardware>
    <joint name="fl_joint">
      <command_interface name="velocity"/>
      <state_interface name="position"/>
      <state_interface name="velocity"/>
    </joint>
  </ros2_control>
</robot>
```

假设你把车翻过来，指着左前轮问我两个问题。

**第一，轮子装在哪儿，绕哪根轴转？**

看外面的 `joint`。`base_link` 是底盘，`fl_link` 是左前轮这块刚体。`fl_joint` 描述它们之间允许怎样相对运动。

本例约定底盘原点在中心，x 向前、y 向左、z 向上。`xyz="0.085 0.093 0"` 表示从底盘原点向前 85 mm、向左 93 mm。`axis="0 1 0"` 表示绕关节坐标系的正 y 轴旋转。这里没有额外旋转，所以关节轴与底盘 y 轴平行。`continuous` 表示可以连续旋转，适合车轮。

**第二，我能给它发什么，又能读回来什么？**

看 `ros2_control` 里面的 `joint`。控制器可以写目标角速度，单位 rad/s。它还可以读累计角度和实测角速度，单位分别为 rad 和 rad/s。

同一个名字把两份描述对应起来。一个描述机械结构，一个描述控制能力。

```mermaid
flowchart TD
    A["左前轮 fl_joint"] --> B["机械结构中的 joint"]
    A --> C["ros2_control 中的 joint"]
    B --> D["连接 base_link 与 fl_link"]
    B --> E["安装位置与旋转轴"]
    C --> F["写入目标角速度"]
    C --> G["读取角度和实际角速度"]
```

有个很实用的判断方法。假如电机没换，只把左前轮往前挪了 15 mm，应该改哪儿？改外面的 `origin`。如果机械结构没动，驱动器新增了力矩反馈，就要在控制描述里增加状态接口，并让硬件插件真正导出和更新它。只改 XML 不会凭空产生反馈。

## 5.2 Xacro 到底帮你省了什么？

如果四个轮子的结构都一样，手写四份 XML，每次修改都容易漏掉其中一个。Xacro 可以把重复部分写成宏。先看第四章的机械结构宏。

```xml
<xacro:macro name="wheel" params="id x y">
  <link name="${id}_link"/>
  <joint name="${id}_joint" type="continuous">
    <parent link="base_link"/>
    <child link="${id}_link"/>
    <origin xyz="${x} ${y} 0"/>
    <axis xyz="0 1 0"/>
  </joint>
</xacro:macro>
```

调用一次就生成一套 link 和 joint。

```xml
<xacro:wheel id="fl" x="0.085" y="0.093"/>
```

把 `id` 换成 `fl`，`${id}_link` 就变成 `fl_link`，`${id}_joint` 就变成 `fl_joint`。另外三个轮子只需要换参数。

| 轮子 | id | x / m | y / m |
| --- | --- | ---: | ---: |
| 左前 | fl | +0.085 | +0.093 |
| 右前 | fr | +0.085 | −0.093 |
| 左后 | rl | −0.085 | +0.093 |
| 右后 | rr | −0.085 | −0.093 |

控制描述用的是另一个宏。

```xml
<xacro:macro name="interfaces" params="id">
  <joint name="${id}_joint">
    <command_interface name="velocity"/>
    <state_interface name="position"/>
    <state_interface name="velocity"/>
  </joint>
</xacro:macro>
```

在 `<ros2_control>` 内调用 `<xacro:interfaces id="fl"/>`，就生成第一节里的第二个 `fl_joint`。

为什么这个宏只传 `id`？因为它只需要知道给哪个关节声明接口。轮子安装在左边还是右边，对这三个接口的类型没有影响。

## 5.3 谁把 Xacro 交给了 C++？

打开第四章的 `launch/demo.launch.py`，找到这句。

```python
xml = xacro.process_file(str(root / 'urdf/base.urdf.xacro')).toxml()
```

`process_file()` 展开宏，`toxml()` 得到 XML 字符串。到了这一步，四个轮子已经全部写进字符串里了。控制循环每隔 4 ms 执行一次，Xacro 只在这次启动生成描述时展开。

接着看两个容易混淆的同名对象。

| 名字 | 在第四章里的作用 |
| --- | --- |
| `robot_state_publisher` 的 `robot_description` 参数 | Launch 把展开的 XML 字符串交给这个节点 |
| `/robot_description` 话题 | 这个节点发布机器人描述，控制管理器订阅它 |

第四章的 `ros2_control_node` 有一行重映射。

```python
remappings=[('~/robot_description', '/robot_description')]
```

这里的 `~` 表示节点私有名称。默认节点名为 `controller_manager` 且位于根命名空间时，左边会解析成 `/controller_manager/robot_description`。重映射让它去订阅右边的 `/robot_description`。

同一份描述接下来有两条用途。机械结构配合关节位置计算 TF，控制描述交给资源管理器加载硬件。

```mermaid
flowchart TD
    X["base.urdf.xacro"] --> L["Launch 展开宏"]
    L -->|robot_description 参数| P["robot_state_publisher"]
    J["/joint_states 中的关节位置"] --> P
    P --> T["发布关节变换 TF"]
    P -->|/robot_description| C["Controller Manager"]
    C --> R["Resource Manager"]
    R --> H["解析 HardwareInfo"]
    H --> S["加载 WheelSystem 并调用 on_init"]
```

这也解释了为什么你能看到车轮相对底盘旋转，却看不到底盘在地图上前进。`base_link → fl_link` 的关节变换和 `odom → base_link` 的底盘位姿是两件事。第四章还没有做底盘里程计。

## 5.4 从 XML 到 HardwareInfo

Humble 的 [component_parser.cpp](https://github.com/ros-controls/ros2_control/blob/humble/hardware_interface/src/component_parser.cpp) 里有这样一个函数。

```cpp
std::vector<HardwareInfo> parse_control_resources_from_urdf(
    const std::string & urdf);
```

为什么返回一个 vector？一台移动操作机器人可以有一块底盘控制板、一个机械臂控制柜和一个独立传感器。每个 `<ros2_control>` 块都会生成一份 `HardwareInfo`。第四章只有一个块，里面有四个关节，所以是 **1 份 HardwareInfo，4 个关节，12 个接口声明**。

顺着源码读，先找 `parse_control_resources_from_urdf`，再找 `parse_resource_from_xml`，最后看 `parse_component_from_xml` 里怎样把关节接口依次放入数组。

| XML 内容 | Humble 解析结果 |
| --- | --- |
| `<ros2_control name="FourWheels">` 的名称 | `info.name == "FourWheels"` |
| `type="system"` | `info.type == "system"` |
| `<plugin>wheel_demo/WheelSystem</plugin>` | `info.hardware_class_type == "wheel_demo/WheelSystem"` |
| 第一个控制关节 | `info.joints[0].name == "fl_joint"` |
| 第一个命令接口 | `info.joints[0].command_interfaces[0].name == "velocity"` |
| 第一个状态接口 | `info.joints[0].state_interfaces[0].name == "position"` |
| 第二个状态接口 | `info.joints[0].state_interfaces[1].name == "velocity"` |

那 `0.085` 和 `0.093` 去哪儿了？它们仍在完整 URDF 中，Humble 的 `info.original_xml` 也保留了这份 XML。`info.joints[0]` 描述的是控制组件，没有直接给你一个 `origin.xyz`。如果控制算法需要轮距，要明确从几何模型中提取，或者在配置里提供。

[Resource Manager](https://github.com/ros-controls/ros2_control/blob/humble/hardware_interface/src/resource_manager.cpp) 用 `hardware_class_type` 找到插件，创建对象，再把这份信息传给 `on_init(info)`。第四章调用了基类的 `SystemInterface::on_init(info)`，基类把它保存到 `info_`。现在回到开头那行代码，`info_.joints[0].name` 的来历就清楚了。

## 5.5 亲手把解析结果打印出来

在装好第四章依赖的 Humble 环境中，进入 [wheel_demo 包根目录](https://github.com/tungchiahui/tungchiahui_content/tree/main/examples/ros2-control-humble/wheel_demo)。下面不需要启动控制器，也不会向电机发送命令。

```bash
source /opt/ros/humble/setup.bash
xacro urdf/base.urdf.xacro > /tmp/base.urdf
grep -n 'fl_joint' /tmp/base.urdf
```

你会看到两个 `fl_joint`。接下来用配套的 `test/inspect.cpp` 直接调用解析函数。

```cpp title="test/inspect.cpp"
#include <iostream>
#include <iterator>
#include <string>
#include "hardware_interface/component_parser.hpp"

int main() {
  std::string xml(std::istreambuf_iterator<char>{std::cin}, {});
  const auto systems = hardware_interface::parse_control_resources_from_urdf(xml);
  for (const auto & hw : systems) {
    std::cout << hw.name << " " << hw.type << " " << hw.hardware_class_type << '\n';
    for (const auto & j : hw.joints) {
      std::cout << j.name;
      for (const auto & c : j.command_interfaces) std::cout << " cmd=" << c.name;
      for (const auto & s : j.state_interfaces) std::cout << " state=" << s.name;
      std::cout << '\n';
    }
  }
}
```

使用 Humble 的已安装开发头文件和共享库时，可以这样编译。

```bash
prefix=$(ros2 pkg prefix hardware_interface)
g++ -std=c++17 test/inspect.cpp \
  -I"$prefix/include/hardware_interface" -I"$prefix/include" \
  -L"$prefix/lib" -lhardware_interface -o /tmp/inspect_wheels
/tmp/inspect_wheels < /tmp/base.urdf
```

本次用 Xacro 2.2.0 展开示例，独立编译 Humble 分支的解析源码和 TinyXML2 后，实际打印出以下内容。

```text
FourWheels system wheel_demo/WheelSystem
fl_joint cmd=velocity state=position state=velocity
fr_joint cmd=velocity state=position state=velocity
rl_joint cmd=velocity state=position state=velocity
rr_joint cmd=velocity state=position state=velocity
```

注意这里打印的是接口名称。`velocity` 这个字符串和 `10.0` 这个速度值处于不同阶段。直到插件导出接口，才会把名字和 `&model_.command[i]` 等地址绑定起来。

## 5.6 改三处，看看哪里会变

我分别用第四章文件的副本做了三次实验，每次从原始版本开始。下面的解析结果来自实际运行，插件是否接受则依据第四章 `on_init()` 的检查逻辑判断。

| 单独修改 | 解析器打印结果 | 第四章插件的判断 |
| --- | --- | --- |
| 左前轮 x 从 0.085 改成 0.100 | 五行输出完全相同，展开后的 origin 已变 | 接口检查通过 |
| 交换控制宏里 position 和 velocity 两行状态声明 | 四个轮子都变成 `state=velocity state=position` | 状态接口顺序检查失败 |
| 删除 `<xacro:interfaces id="fl"/>` | 机械结构仍有四个轮子，控制关节只剩三个，首项变成 fr_joint | 数量检查失败 |

第二个实验尤其值得看。为什么接口一个都没少，插件却会拒绝初始化？

```cpp
j.state_interfaces[0].name != "position" ||
j.state_interfaces[1].name != "velocity"
```

这是我们在第四章自己写下的限制。若希望两种顺序都能工作，可以检查名称集合，确认 position 和 velocity 各出现一次。导出时仍然按名字绑定对应变量。

最后分清三个容易混在一起的顺序。

- 机械结构中 `<joint>` 的书写顺序不决定控制命令的数组下标。
- `<ros2_control>` 中的关节顺序决定本例 `info_.joints[i]` 的排列。第四章插件按这个顺序绑定自己的数组。
- `controllers.yaml` 中 `wheels.joints` 的顺序决定转发控制器期望的命令数组顺序。控制器按接口名申请资源。

**所以，仅把机械结构里左右前轮的两段 XML 交换位置，发出的第一个 10 仍然会交给左前轮。** 想让第一个数控制右前轮，下一章就从 `controllers.yaml` 和控制器加载过程入手。
