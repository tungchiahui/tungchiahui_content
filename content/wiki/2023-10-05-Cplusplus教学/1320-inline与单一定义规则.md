---
title: "inline 与单一定义规则"
visibility: public
---

## 为什么写在头文件里的函数会重复定义

假设发送和接收都要计算帧长，两个源文件都包含 `frame.hpp`。如果把普通的非模板函数定义写进头文件，两个翻译单元各自会得到一个外部定义。即使加了 `#pragma once`，链接时仍可能出现 `multiple definition`。

最直接的方案是把声明放进头文件，定义留在一个 `.cpp` 中。若希望调用者包含头文件就能取得完整定义，可以使用 `inline`。

## 调用、展开和定义规则

概念上，每次调用都要用实参初始化形参、执行函数体、返回结果。常见机器代码可能通过调用指令跳转到函数，再返回调用点。编译器也可以把函数体展开到调用位置，省去部分调用开销并继续优化。早期的 `inline` 有提示这种优化的用途。

编译器可以拒绝展开 `inline` 函数，也可以展开普通函数。函数是否允许在多个翻译单元定义，是另一个可以用多文件实验验证的问题。

### 示例 1：从普通函数改成 inline 函数（C++11）

```cpp
#include <iostream>

inline unsigned frame_size(unsigned payload)
{
    return payload + 7u;
}

int main()
{
    std::cout << frame_size(4) << "\n";
    return 0;
}
```

**运行结果**

```text
11
```

拿掉 `inline`，单文件运行结果仍是 11。若想观察机器代码，用 GCC 分别执行 `g++ -std=c++11 -O0 -S demo.cpp -o debug.s` 和 `g++ -std=c++11 -O2 -S demo.cpp -o release.s`，比较 `main` 中是否还调用 `frame_size`。常量参数也可能让编译器直接算出 11，不能仅凭这一点估计实际速度。

## 单一定义规则（ODR）

以下讨论普通头文件，不涉及 C++20 命名模块。ODR 是 One Definition Rule 的缩写。

1. 同一翻译单元中，同一个可定义实体不能重复定义。头文件保护能避免同一份内容在该单元中被反复展开。
2. 对程序中需要实际定义的普通外部非内联函数或变量，通常要在整个程序里提供唯一的定义。
3. 满足 ODR 的外部链接 `inline` 函数和变量可以在不同翻译单元中分别定义，表示同一个实体、具有同一个地址。定义应在用到它的翻译单元中可达，通常放在同一个头文件里。
4. 多份定义需要满足相同的记号序列、相应名字查找结果一致等要求。不同文件用宏改变函数体，即使成功链接，也可能违反 ODR。不要靠链接器替你检查所有情况。

### 示例 2：两个源文件共用函数和局部静态变量（C++11）

在独立目录 `inline_demo/` 下创建以下文件。所有文件均在同一层，两个 `.cpp` 分别编译，再链接为同一个程序。

- `inline_demo/CMakeLists.txt`
- `inline_demo/counter.hpp`
- `inline_demo/main.cpp`
- `inline_demo/peer.cpp`

**CMakeLists.txt**

```cmake
cmake_minimum_required(VERSION 3.16)
project(inline_demo LANGUAGES CXX)
add_executable(inline_demo main.cpp peer.cpp)
set_target_properties(inline_demo PROPERTIES
    CXX_STANDARD 11
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)
```

**counter.hpp**

```cpp
#pragma once

inline int next_frame()
{
    static int count = 0;
    return ++count;
}

int receive();
```

**main.cpp**

```cpp
#include <iostream>

#include "counter.hpp"

int main()
{
    std::cout << next_frame() << "\n";
    std::cout << receive() << "\n";
    std::cout << next_frame() << "\n";
    return 0;
}
```

**peer.cpp**

```cpp
#include "counter.hpp"

int receive()
{
    return next_frame();
}
```

在该目录打开终端，Linux 与 Windows 都可以用 CMake 构建。

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --config Debug
```

Linux 单配置构建运行 `./build/inline_demo`。Windows PowerShell 单配置构建运行 `.\build\inline_demo.exe`，Visual Studio 多配置构建运行 `.\build\Debug\inline_demo.exe`。

**运行结果**

```text
1
2
3
```

`next_frame` 是外部链接内联函数，两处调用使用同一个局部静态对象。这里所有调用都在同一个线程内进行。

每次只改头文件中函数定义的开头，再重新构建。

| 写法 | 结果 | 原因 |
|:---|:---|:---|
| `inline int next_frame()` | 1、2、3 | 同一个函数和计数器 |
| `static inline int next_frame()` | 1、1、2 | 内部链接，各翻译单元独立计数 |
| `static int next_frame()` | 1、1、2 | 此处单用 `static` 已获得内部链接 |
| `int next_frame()` | 常见链接器报告重复定义 | 两个普通外部函数定义违反 ODR |

不要为了消除链接错误就随手加 `static`。先确定两个模块是否应该共用同一个计数器。

## C++17 的内联变量

函数以外，配置值和计数器也可以在头文件中定义。判断它们是否共享，要比较对象身份。两个数值相同的变量不一定是同一个对象。

### 示例 3：通过地址比较区分副本和共享对象（C++17）

在独立目录 `identity_demo/` 下创建以下文件。所有文件均在同一层，两个 `.cpp` 分别编译，再链接为同一个程序。

- `identity_demo/CMakeLists.txt`
- `identity_demo/config.hpp`
- `identity_demo/main.cpp`
- `identity_demo/peer.cpp`

**CMakeLists.txt**

```cmake
cmake_minimum_required(VERSION 3.16)
project(identity_demo LANGUAGES CXX)
add_executable(identity_demo main.cpp peer.cpp)
set_target_properties(identity_demo PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)
```

**config.hpp**

```cpp
#pragma once

static int local = 0;
extern int shared;
inline int total = 0;
const int limit = 300;
constexpr int size = 4;
inline constexpr int overhead = 7;

void update();
const int* address(int index);
```

**main.cpp**

```cpp
#include <iostream>

#include "config.hpp"

int main()
{
    update();
    std::cout << local << ", " << shared << ", " << total << "\n";
    const int* here[] = {&local, &shared, &total, &limit, &size, &overhead};
    std::cout << std::boolalpha;
    for (int i = 0; i < 6; ++i)
    {
        std::cout << (here[i] == address(i)) << "\n";
    }
    return 0;
}
```

**peer.cpp**

```cpp
#include "config.hpp"

int shared = 0;

void update()
{
    ++local;
    ++shared;
    ++total;
}

const int* address(int index)
{
    const int* there[] = {&local, &shared, &total, &limit, &size, &overhead};
    return (index >= 0 && index < 6) ? there[index] : nullptr;
}
```

在该目录打开终端，Linux 与 Windows 都可以用 CMake 构建。

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --config Debug
```

Linux 单配置构建运行 `./build/identity_demo`。Windows PowerShell 单配置构建运行 `.\build\identity_demo.exe`，Visual Studio 多配置构建运行 `.\build\Debug\identity_demo.exe`。

**运行结果**

```text
0, 1, 1
false
true
true
false
false
true
```

`peer.cpp` 修改了它自己的 `local`，所以主程序打印的仍是 0。后面六行依次比较两个翻译单元里的地址。可在循环中加上 `std::cout << here[i] << " " << address(i) << "\n";` 查看具体地址。

| 头文件写法 | 地址是否相同 | 适用场景 |
|:---|:---|:---|
| `static int local = 0;` | 否 | 明确需要独立副本 |
| `extern int shared;` | 是 | 在一个源文件里定义共享对象 |
| `inline int total = 0;` | 是 | C++17 头文件定义共享变量 |
| `const int limit = 300;` | 否 | 本例没有先前的外部声明 |
| `constexpr int size = 4;` | 否 | 命名空间中的普通常量默认内部链接 |
| `inline constexpr int overhead = 7;` | 是 | 一个共享的编译期常量 |

把 `inline int total = 0;` 的 `inline` 去掉，通常会看到变量重复定义的链接错误。共享可写变量仍要考虑并发读写。

## 哪些函数可以省略 inline

以下例程提前展示类的写法。`public` 表示可从外部访问，`类型名::成员名` 表示通过类名访问成员，完整规则见“类和对象”。

### 示例 4：类内定义与类外定义（C++11）

```cpp
#include <iostream>

struct Frame
{
    unsigned payload() const { return 4; }
    unsigned total() const;
};

inline unsigned Frame::total() const
{
    return payload() + 7;
}

int main()
{
    Frame frame;
    std::cout << frame.payload() << ", " << frame.total() << "\n";
    return 0;
}
```

**运行结果**

```text
4, 11
```

在普通头文件的类体内直接定义的成员函数隐式内联。`total` 在类中只有声明，若把类外定义也放在头文件里，可像上面这样显式写 `inline`。若只有一个 `.cpp` 提供普通定义，则无需为此加 `inline`。

### 示例 5：constexpr 函数和静态数据成员（C++17）

```cpp
#include <iostream>

struct Frame
{
    static constexpr unsigned overhead = 7;
    inline static unsigned sent = 0;

    static constexpr unsigned bytes(unsigned n)
    {
        return n + overhead;
    }
};

int main()
{
    static_assert(Frame::bytes(4) == 11);
    ++Frame::sent;
    std::cout << Frame::bytes(4) << ", " << Frame::sent << "\n";
    return 0;
}
```

**运行结果**

```text
11, 1
```

`constexpr` 函数从 C++11 起隐式内联。C++17 起，声明为 `constexpr` 的静态数据成员也隐式内联。普通命名空间作用域的 `constexpr` 变量没有这条隐式内联规则，回看示例 3 的 `size`。

| 类内的独立写法 | C++17 起的含义 |
|:---|:---|
| `static constexpr int size = 100;` | 共享编译期常量，隐式内联 |
| `inline static constexpr int size = 100;` | 显式写出已具备的内联属性 |
| `static inline constexpr int size = 100;` | 调整说明符顺序，含义不变 |
| `inline static int count = 0;` | 可写的静态数据成员，在类内定义 |

前三行是三种替代写法，同一个类中只写其中一行。类里的 `static` 表示成员不依附于单个实例，和示例 2 在文件外层使用 `static inline` 的含义不同。

## 头文件设计检查清单

- 普通对外函数只需要一个实现时，头文件放声明，源文件放定义。
- 小型头文件工具函数若需要在多个翻译单元中定义，所有使用者应包含同一份内联定义。
- 不要在外部链接的内联函数中随意引用头文件里各自独立的可写静态对象，这可能破坏 ODR。共享计数可用示例 2 的局部静态对象。
- 函数模板通常将定义放在头文件，模板本身有相应的多定义规则。显式全特化的普通函数还需单独判断。
