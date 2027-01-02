---
title: 燕鹰战队｜C/C++ 基础考核 基础用法版
visibility: public
---

| 考试时间 | 考试地点 | 满分 | 建议用时 | 截止时间 |
|:---:|:---:|:---:|:---:|:---|
| 2027 年 1 月 6 日 19:00 | 三教 | 100 分 | 90 分钟 | 以现场通知为准 |

允许查阅公开资料、技术文档与教程。须独立作答，禁止抄袭或使用 AI 工具生成代码及答案。具体安排见[考核通知](https://ysu.tungchiahui.cn/news/2026-12-30-c-cpp-assessment)。

| 单项选择 | 判断 | 编程 | CMake 工程模板 | Git 提交规范 |
|:---:|:---:|:---:|:---:|:---:|
| 20 分 | 10 分 | 50 分 | 10 分 | 10 分 |

## 单项选择题（每题 2 分，共 20 分）

每题只有一个正确答案。代码按 C++17 解读，各题相互独立，假定所需头文件均已包含。

**1.** 设有 `int arr[5] = {1, 2, 3};`，则 `arr[3]` 的值是（ ）。

- A. `3`
- B. `0`
- C. 不能确定
- D. 编译错误

**2.** 以下关于指针的叙述中，错误的是（ ）。

- A. `int* p = nullptr;` 是合法的初始化
- B. 指针变量可以指向不同类型的数据，但需要显式转换
- C. `p + 1` 移动的字节数取决于 `p` 所指向的类型的大小
- D. 空指针 `nullptr` 可以直接解引用

**3.** 已知 `int arr[3];`，下列哪一个表达式表示 `arr[1]` 的地址？

- A. `arr + 1`
- B. `*arr + 1`
- C. `*(arr + 1)`
- D. `*arr[1]`

**4.** `math.hpp` 被 `main.cpp` 和 `test.cpp` 包含，两个源文件都参与同一个程序的构建：

```cpp
#pragma once

inline int add(int a, int b) {
    return a + b;
}
```

描述正确的是（ ）。

- A. 链接时一定会因两个函数定义而报错
- B. 这是合法写法；`inline` 允许符合规则的定义出现在多个翻译单元中
- C. `#pragma once` 会让整个程序只展开一次 `math.hpp`
- D. 两个源文件中的 `add` 必定是互不相关的两个函数

**5.** 已知 `int x = 8;`，怎样定义一个指向 x 的指针？

- A. `int p = &x;`
- B. `int* p = &x;`
- C. `int* p = x;`
- D. `int p = *x;`

**6.** 已知 `struct Motor { int rpm; }; Motor motor{}; Motor* m = &motor;`，怎样将 `motor` 的转速设为 100？

- A. `m.rpm = 100;`
- B. `m->rpm = 100;`
- C. `m::rpm = 100;`
- D. `m[rpm] = 100;`

**7.** 下面的 `api.h` 同时被 `main.c` 和 `api.cpp` 包含。编译这个工程时会遇到什么问题？

```cpp
extern "C" int read_speed(void);
```

- A. C++ 编译器不支持 `extern "C"`
- B. C 编译器无法解析 `extern "C"`，编译 `main.c` 时会报错
- C. `extern "C"` 会把 `read_speed` 变成全局变量
- D. `.h` 是 C 语言头文件，所以无法被 `.cpp` 包含

**8.** 以下程序能否通过编译？若不能，原因是什么？

```cpp
int calc(int a, int b = 10) {
    return a + b;
}

int calc(int a) {
    return a;
}

int main() {
    std::cout << calc(3);
}
```

- A. 能通过编译，输出 `3`
- B. 能通过编译，输出 `13`
- C. 编译时报调用二义性
- D. 编译通过，链接时报错

**9.** 执行以下程序会输出（ ）。

```cpp
int next_id() {
    static int id = 0;
    return ++id;
}

int main() {
    int first = next_id();
    next_id();
    int third = next_id();
    std::cout << first << ' ' << third;
}
```

- A. `1 3`
- B. `1 2`
- C. `0 2`
- D. `1 1`

**10.** 已定义 `namespace motor { void stop() {} }`，怎样在全局的 main 函数中调用它？

- A. `motor.stop();`
- B. `motor::stop();`
- C. `motor->stop();`
- D. `stop::motor();`

## 判断题（每题 1 分，共 10 分）

正确写 T，错误写 F。

11. `do...while` 循环会先执行循环体，再检查循环条件，因此循环体至少执行一次。
12. 若 `unsigned status = 0x05u; unsigned mask = 1u << 2;`，则 `(status & mask) == 1u` 的结果为真。
13. 若 `int x = 0; int y = 1; int* const p = &x;`，则不能让 p 改指向 y，但可以通过 `*p` 修改 x。
14. 在函数中声明 `static int count = 0;` 后，count 在程序运行期间只初始化一次，后续函数调用会保留它上次的值。
15. 函数返回局部变量的地址后，调用者可以通过这个指针安全地访问该局部变量。
16. 在同一作用域中，若函数声明已经为某个形参指定默认值，函数定义可以再次为同一形参指定默认值。
17. 两个函数只要返回类型不同，即使函数名和参数列表相同，也可以构成函数重载。
18. 函数声明前加上 `inline`，就能保证编译器一定会在每个调用处展开函数体。
19. 在常见编译器中，`#pragma once` 可以避免同一个头文件在同一翻译单元中被重复展开。
20. `.h` 后缀表示文件只能写 C 语言代码，因此 C++ 源文件不能包含 `.h` 文件。

## 编程题（共 50 分）

每题独立运行。除题目另有说明外，输入和输出各占一行，多个整数用空格分隔，不输出提示语；整数输入范围为 −1000 到 1000。请使用题目指定的写法。

### 联合体｜6 分｜`one/`

请使用联合体，输入一个字母并输出它的 ASCII 码。

![使用联合体输入字母并输出对应 ASCII 码的题目示意图](https://cdn.sdutvinci.cn/site-assets/images/wiki/2025/02/07/76ef0fd904953444.webp)

### 函数重载｜8 分｜`two/`

使用 C++ 函数重载，定义 3 个名为 `print` 的函数：一个用于打印整数，一个用于打印双精度浮点数，另一个用于打印字符串。

![通过函数重载分别打印整数、双精度浮点数和字符串的题目示意图](https://cdn.sdutvinci.cn/site-assets/images/wiki/2025/02/07/f0d7291cd04cb954.webp)

### 数据拆分与发送｜10 分｜`three/`

在机器人控制系统中，上位机通常需要通过串口向下位机发送电机的目标转速。由于串口通信协议规定每次只能发送一个字节（`uint8_t`），而目标转速使用有符号 16 位整数（`int16_t`）存储，因此需要将目标转速拆分成两个字节发送。

该协议规定，第一个字节为数据的高 8 位（DH），第二个字节为数据的低 8 位（DL）。

请定义以下函数：

```cpp
void data_split(int16_t data, uint8_t &DH, uint8_t &DL);
```

该函数将传入的 16 位整数拆分成两个 8 位无符号整数，并通过引用分别修改 `DH` 和 `DL` 的值。

令 `data = 0x3A6F`。请在 `main()` 函数中调用该函数，并以十六进制形式输出 `DH` 和 `DL`。

> [!TIP]
> - `uint8_t` 为 8 位无符号整数，`int16_t` 为 16 位有符号整数，可通过包含 `<cstdint>` 使用。
> - 可以使用右移运算符 `>>` 和按位与运算符 `&` 完成数据拆分。
> - 可以使用 `std::hex` 配合 `std::cout`，或使用 `std::printf`，以十六进制形式输出整数。此写法可选。

### 结构体｜12 分｜`four/`

定义结构体 `Point`，包含两个 `double` 成员 `x` 和 `y`，分别表示点的坐标。

使用 C++ 定义返回类型为 `void` 的函数 `p_swap()`，用于交换两个 `Point` 变量。然后在 `main()` 中创建两个 `Point` 实例，调用 `p_swap()` 交换两点，并输出交换前后的坐标。

![使用结构体表示两个点并交换坐标的题目示意图](https://cdn.sdutvinci.cn/site-assets/images/wiki/2025/02/07/03eb3a4d12177cd8.webp)

### 命名空间与编写库｜14 分｜`five/`

主函数写在 `main.cpp` 中。新建一个名为 `my_lib` 的 C++ 库，并在库中定义命名空间 `four_oper`。

`four_oper` 中需要包含：

- 返回类型为 `int`、接收两个 `int` 参数并返回它们乘积的函数 `my_multi`；
- 两个整型变量 `a` 和 `b`，初值不限。

在 `main.cpp` 中为 `four_oper::a` 和 `four_oper::b` 赋值，调用 `my_multi` 计算两者的乘积，并输出结果。

![主程序调用库中命名空间函数并输出计算结果的题目示意图](https://cdn.sdutvinci.cn/site-assets/images/wiki/2025/02/07/ad4cfdfc6803e3e5.webp)

## 工程与提交（20 分）

1. 将第 1～20 题答案按题号写入仓库根目录下的 `answers/choice.txt` 或 `answers/choice.md`，二选一。

2. 在仓库根目录建立 `one/`、`two/`、`three/`、`four/` 和 `five/`。每题使用教程中的 CMake + Ninja 模板，保留各自的 `CMakeLists.txt`、`CMakePresets.json` 和源码，并逐题检查能否独立配置、编译和运行。

3. 将工程推送到本人 GitHub 或 GitCode 公开仓库。通过[公告中的飞书表格](https://ysu.tungchiahui.cn/news/2026-12-30-c-cpp-assessment)提交仓库主页链接，填入「仓库链接」列。截止前最后一次填写的链接有效。
