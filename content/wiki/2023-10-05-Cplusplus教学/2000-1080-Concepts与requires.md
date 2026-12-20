---
title: "Concepts 与 requires"
visibility: public
---

## 本节解决什么问题

泛型库若不限制字段类型，错误往往出现在很深的模板实例化层。Serial_Pack 希望只接受白名单支持的线格式字段。

## 这个特性是什么

Concept 是命名的编译期约束。requires 子句将约束附加到模板；requires 表达式可以检测类型、表达式和其他条件。约束不满足的候选通常不会参与后续重载选择。

## C++ 标准版本

C++20。

## 需要的头文件

<concepts> 提供标准 concepts；<type_traits> 可组合自定义条件。

## 基本语法

```cpp
template<typename T>
concept WireField = std::is_integral_v<T>;

template<WireField T>
void pack(T value);
```

## 常用用法

| 写法 | 说明 |
|:---|:---|
| `std::integral<T>` | 整型 concept |
| `std::same_as<A,B>` | 类型相同 |
| `template<Concept T>` | 约束模板参数 |
| `requires Condition<T>` | requires 子句 |
| `requires(T x) { x.size(); }` | requires 表达式检测可用性 |
| `template<WireField... T>` | 约束参数包的每个元素 |

## 示例代码

### 示例 1：给协议字段声明白名单（C++20）

```cpp
#include <concepts>
#include <cstdint>
#include <iostream>

template<typename T>
concept WireField =
    std::same_as<T, std::uint8_t> ||
    std::same_as<T, std::uint16_t>;

template<WireField T>
void report(T value)
{
    std::cout << static_cast<unsigned>(value) << "\n";
}

int main()
{
    static_assert(WireField<std::uint16_t>);
    static_assert(!WireField<double>);
    report(std::uint16_t{42});
    return 0;
}
```

**运行结果**：

```text
42
```

这是缩小的教学版类型白名单；真实协议另支持其他标量及数组。约束是编译期检查。

### 示例 2：requires 表达式检测访问接口（C++20）

```cpp
#include <concepts>
#include <cstddef>
#include <iostream>
#include <vector>

template<typename T>
concept Sized = requires(const T& value)
{
    { value.size() } -> std::convertible_to<std::size_t>;
};

template<Sized T>
std::size_t count(const T& value)
{
    return value.size();
}

int main()
{
    static_assert(Sized<std::vector<int>>);
    static_assert(!Sized<int>);
    const std::vector<int> values = {1, 2, 3};
    std::cout << count(values) << "\n";
    return 0;
}
```

**运行结果**：

```text
3
```

花括号是复合要求，检查表达式是否合法及结果约束。requires 表达式不会执行 size。

### 示例 3：约束参数包（C++20）

```cpp
#include <concepts>
#include <iostream>
#include <type_traits>

template<std::integral... T>
auto sum(T... values)
{
    return (0 + ... + values);
}

template<typename... T>
    requires ((!std::is_const_v<T>) && ...)
void reset(T&... fields)
{
    ((fields = T{}), ...);
}

int main()
{
    int a = 7;
    int b = 8;
    std::cout << sum(a, b) << "\n";
    reset(a, b);
    std::cout << a << ", " << b << "\n";
    return 0;
}
```

**运行结果**：

```text
15
0, 0
```

requires 的折叠条件约束每项都不是 const。真实解包还应排除 volatile 并限定支持的字段类型，如 Serial_Pack 所做。

## 运行结果

见上方每个完整示例的运行结果。复制到单个 .cpp 文件后，启用对应的 C++ 标准即可验证。

## 示例中的关键语法解释

| 示例 | 重点 |
|:---|:---|
| 示例 1 | 给协议字段声明白名单 |
| 示例 2 | requires 表达式检测访问接口 |
| 示例 3 | 约束参数包 |

## 常见错误

**错误 1：用 concept 检查运行时数值范围**

concept 约束类型及编译期性质，运行时数据需要 if。

**错误 2：只有语法正确就以为语义可靠**

requires 不证明业务语义、线程安全或性能。

**错误 3：用 concept 自动替代全部 static_assert**

接口候选约束和函数体内部不变量各有用途。

## 使用建议

1. 新 C++20 泛型接口优先可读 concepts。
2. 白名单类型和运行时帧长度检查分开。

## 小结

- concept 命名约束，requires 表达要求。
- 可和 type_traits、参数包、fold 组合。
