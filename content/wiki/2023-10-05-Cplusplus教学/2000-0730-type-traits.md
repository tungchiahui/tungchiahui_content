---
title: "type_traits 类型萃取"
visibility: public
---

## 本节解决什么问题

泛型库常要在编译时判断一个类型能否被通信协议支持、是否带引用或 const，以及应该如何储存回调对象。直接手写每一种重载容易重复。

## 这个特性是什么

type traits 是编译期类型信息工具。<type_traits> 中的模板可以返回 bool 常量或产生新的类型。它们不读取运行时对象，也不会因此改变原对象。

## C++ 标准版本

C++11 引入核心 type_traits；C++14 增加许多 _t 别名；C++17 增加 _v 变量模板、bool_constant；C++20 增加 remove_cvref_t、type_identity。

## 需要的头文件

<type_traits>。

## 基本语法

```cpp
using T = std::remove_reference_t<const int&>; // const int
static_assert(std::is_same_v<T, const int>);
```

## 常用用法

| 写法 | 说明 |
|:---|:---|
| `is_same<A,B>` / `is_same_v` | 比较类型 |
| `is_integral_v<T>`, `is_pointer_v<T>` | 判断类型类别 |
| `is_trivially_copyable_v<T>` | 检查平凡可复制性（不是可直接跨平台序列化保证） |
| `remove_reference_t<T>` | 移除引用 |
| `remove_cvref_t<T>` | 先移除引用，再移除顶层 cv |
| `decay_t<T>` | 类似按值参数推导，额外把数组/函数调整为指针 |
| `type_identity<T>` | 以类型包装 T，可用于非推导上下文 |
| `is_member_function_pointer_v<T>` | 识别成员函数指针 |
| `is_trivially_destructible_v<T>` | 检查平凡析构能力 |
| `bool_constant<B>` | 把布尔常量包装为类型 |

## 示例代码

### 示例 1：类型判断与组合（C++17）

```cpp
#include <iostream>
#include <type_traits>

template<typename T>
struct WireField
{
    static constexpr bool supported =
        std::is_integral_v<T> || std::is_same_v<T, float>;
};

int main()
{
    static_assert(WireField<int>::supported);
    static_assert(!WireField<double>::supported);
    static_assert(std::is_trivially_copyable_v<int>);
    std::cout << std::boolalpha << WireField<int>::supported
              << ", " << WireField<double>::supported << "\n";
    return 0;
}
```

**运行结果**：

```text
true, false
```

这是简化的教学白名单，不是 Serial_Pack 真正的字段定义；固定宽度类型应由协议明确选择。

### 示例 2：remove_cvref 与 decay 的区别（C++20）

```cpp
#include <iostream>
#include <type_traits>

int main()
{
    using A = const int (&)[3];
    static_assert(std::is_same_v<std::remove_reference_t<A>, const int[3]>);
    static_assert(std::is_same_v<std::remove_cvref_t<A>, int[3]>);
    static_assert(std::is_same_v<std::decay_t<A>, const int*>);
    std::cout << "array and pointer distinguished\n";
    return 0;
}
```

**运行结果**：

```text
array and pointer distinguished
```

remove_cvref 保留数组形状，decay 则将数组转换成指针类型；不要混为一谈。

### 示例 3：按类型提取协议字段的数量（C++17）

```cpp
#include <array>
#include <iostream>
#include <type_traits>

template<typename T>
struct Field
{
    using Value = T;
    static constexpr std::size_t count = 1;
};

template<typename T, std::size_t N>
struct Field<std::array<T, N>>
{
    using Value = T;
    static constexpr std::size_t count = N;
};

int main()
{
    using Info = Field<std::array<int, 4>>;
    static_assert(std::is_same_v<Info::Value, int>);
    std::cout << Field<int>::count << ", " << Info::count << "\n";
    return 0;
}
```

**运行结果**：

```text
1, 4
```

类模板偏特化对数组类型使用不同规则。真实 wire_protocol 使用类似 Field 和 Traits 处理标量及 std::array。

### 示例 4：type_identity 将类型信息传给模板（C++20）

```cpp
#include <cstddef>
#include <iostream>
#include <tuple>
#include <type_traits>

template<typename... A>
constexpr std::size_t count(std::type_identity<std::tuple<A...>>)
{
    return sizeof...(A);
}

struct Motor
{
    void set(int) {}
};

int main()
{
    using Arguments = std::tuple<int, double>;
    static_assert(std::is_member_function_pointer_v<decltype(&Motor::set)>);
    static_assert(std::is_trivially_destructible_v<Motor>);
    std::cout << count(std::type_identity<Arguments>{}) << "\n";
    return 0;
}
```

**运行结果**：

```text
2
```

type_identity<T> 只是包装类型信息，不需要构造一个 T 类型的对象。这里借助包装类型匹配出 tuple 参数包，和 Serial_Pack 的 handle_with_arguments 接口类似。type_identity_t<T> 在适当语境还可阻止对应参数参与模板推导；并非类型擦除。

## 运行结果

见上方每个完整示例的运行结果。复制到单个 .cpp 文件后，启用对应的 C++ 标准即可验证。

## 示例中的关键语法解释

| 示例 | 重点 |
|:---|:---|
| 示例 1 | 类型判断与组合 |
| 示例 2 | remove_cvref 与 decay 的区别 |
| 示例 3 | 按类型提取协议字段的数量 |
| 示例 4 | type_identity 将类型信息传给模板 |

## 常见错误

**错误 1：把 traits 当运行时类型检测**

它判断模板参数对应的静态类型。

**错误 2：直接对引用类型执行 is_integral**

int& 不是 integral，按需求先 remove_cvref。

**错误 3：平凡可复制就直接 memcpy 到协议**

对象表示仍可能包含填充、大小端差异。

## 使用建议

1. 编译期约束使用 static_assert 或 concepts。
2. 先明确是保留数组类型还是进行 decay。
3. 专用类型检查集中到 traits，避免逻辑散落。

## 小结

- traits 提供编译期布尔值和类型变换。
- _v、_t 为常用简洁接口。
