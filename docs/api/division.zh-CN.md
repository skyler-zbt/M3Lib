# 除法与输出参数

[API 索引](../API.zh-CN.md) · [English](division.md)

普通除法独立计算每个分量的商。需要识别整数除法错误、了解原因和位置时，请使用受检的 `try_` 函数。

## 目录

1. [函数](#函数)
   1. [受检整数除法](#受检整数除法)
   2. [写回运算](#写回运算)
2. [除法运算](#除法运算)
3. [概要](#概要)
4. [错误类型](#错误类型)
5. [复杂度](#复杂度)
6. [示例](#示例)
7. [参阅](#参阅)

## 函数

### 受检整数除法

由模块 `m3.vector` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`try_divide`](#try_divide) | 整数向量逐分量相除或除以整数标量 |

由模块 `m3.matrix` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`try_divide`](#try_divide) | 整数矩阵除以整数标量 |
| [`try_component_divide`](#try_component_divide) | 整数矩阵逐元素相除 |

元素类型 `T` 须满足 [`c_DivisionInteger`](types.zh-CN.md#c_arithmetic-c_floatingpoint-c_divisioninteger)。

### 写回运算

由模块 `m3.vector` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`try_divide_into`](#try_divide_into) | 整数向量的各分量均求商成功时写回结果 |
| [`add_into`](#add_into-subtract_into-multiply_into-divide_into) [`subtract_into`](#add_into-subtract_into-multiply_into-divide_into) | 写回向量的和或差 |
| [`multiply_into`](#add_into-subtract_into-multiply_into-divide_into) [`divide_into`](#add_into-subtract_into-multiply_into-divide_into) | 写回逐分量乘积或商 |

## 除法运算

以下声明以 `V` 表示 `Vec<L, T, Q>`，以 `M` 表示 `Mat<C, R, T, Q>`。同一次调用的容器参数类型须相同。标量除数的类型为元素类型 `T`。

| 操作 | 普通版（浮点或整数） | 受检版（仅整数） |
| --- | --- | --- |
| 向量除以向量 | [`a / b`](vector.zh-CN.md#运算符)、`a /= b` | [`try_divide(a, b)`](#try_divide) |
| 向量或矩阵除以标量 | `a / t`、`a /= t` | [`try_divide(a, t)`](#try_divide) |
| 矩阵逐元素相除 | [`component_divide(a, b)`](matrix.zh-CN.md#component_multiply-component_divide) | [`try_component_divide(a, b)`](#try_component_divide) |
| 写回向量商 | [`divide_into(out, a, b)`](#add_into-subtract_into-multiply_into-divide_into) | [`try_divide_into(out, a, b)`](#try_divide_into) |

**整数**　两种形式均不接受 `bool`，合法的商均向零截断。即使操作数提升到 `int`，商的范围仍以元素类型 `T` 为准。

| 输入 | 普通版对应分量的结果 | [受检版错误](../API.zh-CN.md#divideerror) |
| --- | --- | --- |
| 除数为零 | `0` | `DivideReason::zero_divisor` |
| 有符号最小值除以 `-1` | `std::numeric_limits<T>::max()` | `DivideReason::quotient_out_of_range` |

普通除法保留其他分量的商。受检除法报告首个错误，不返回部分结果。

**浮点数**　任一操作数为 NaN、零除以零或无穷除以无穷时得到 NaN。非零数除以正零或负零时得到无穷，两者符号不同时为负无穷。其余情况遵循 [IEEE 浮点运算规则](../API.zh-CN.md#数值域)。

## 概要

### try_divide

```cpp
constexpr std::expected<V, DivideError> try_divide(const V& a, const V& b) noexcept; // (1)
constexpr std::expected<V, DivideError> try_divide(const V& a, T divisor) noexcept; // (2)
constexpr std::expected<M, DivideError> try_divide(const M& a, T divisor) noexcept; // (3)
```

| 参数 | 说明 |
| --- | --- |
| `a` | 被除向量或矩阵，元素类型须满足 `c_DivisionInteger`。 |
| `b` | 重载 (1) 中各分量的除数。 |
| `divisor` | 重载 (2)、(3) 中各分量共用的标量除数。 |

**返回值**　成功时，`std::expected` 包含由各分量的商组成的向量或矩阵。输入保持不变。

**错误处理**　失败时返回首个出错分量的 [`DivideError`](../API.zh-CN.md#divideerror)。

### try_component_divide

```cpp
constexpr std::expected<M, DivideError>
try_component_divide(const M& a, const M& b) noexcept;
```

| 参数 | 说明 |
| --- | --- |
| `a`, `b` | 同类型的整数矩阵，元素类型不能是 `bool`。 |

**返回值**　成功时，`std::expected` 包含各元素为 `a(c, r) / b(c, r)` 的整数矩阵。

**错误处理**　失败时返回首个出错分量的 [`DivideError`](../API.zh-CN.md#divideerror)。

### try_divide_into

```cpp
constexpr std::expected<void, DivideError>
try_divide_into(V& out, const V& a, const V& b) noexcept;
```

| 参数 | 说明 |
| --- | --- |
| `out` | 写入商的向量，允许与任一或两个输入为同一对象。 |
| `a`, `b` | 同类型的整数向量，元素类型不能是 `bool`。 |

**效果**　仅在所有分量求商成功后将结果写入 `out`。

**返回值**　成功时返回的 `std::expected<void, DivideError>` 满足 `has_value() == true`。

**错误处理**　失败时返回首个出错分量的 [`DivideError`](../API.zh-CN.md#divideerror)，`out` 保持原值。

[示例](#示例)

### add_into, subtract_into, multiply_into, divide_into

```cpp
constexpr V& add_into(V& out, const V& a, const V& b) noexcept;       // (1)
constexpr V& subtract_into(V& out, const V& a, const V& b) noexcept;  // (2)
constexpr V& multiply_into(V& out, const V& a, const V& b) noexcept;  // (3)
constexpr V& divide_into(V& out, const V& a, const V& b) noexcept;    // (4)
```

| 参数 | 说明 |
| --- | --- |
| `out` | 接收结果的向量，允许与任一或两个输入为同一对象。 |
| `a`, `b` | 同类型的输入向量。 |

**效果**　将各分量的和、差、积或商写入 `out`。重载 (1)–(3) 遵循[向量运算符](vector.zh-CN.md#运算符)的规则。(4) 使用[普通除法](#除法运算)，不接受 `bool`。

**返回值**　对 `out` 的引用。

## 错误类型

由模块 `m3.division` 导出 · 命名空间 `m3`

### DivideError, DivideReason

```cpp
enum class DivideReason
{
  zero_divisor,
  quotient_out_of_range
};

struct DivideError
{
  DivideReason reason;
  std::size_t component;
};
```

#### 数据成员

| 成员 | 说明 |
| --- | --- |
| `reason` | 商无效的原因。 |
| `component` | 首个出错分量的下标，从零开始。矩阵按列优先顺序计算下标，即 `列号 * R + 行号`。 |

[错误含义、常见原因及处理建议](../API.zh-CN.md#divideerror)

## 复杂度

本页运算的最坏时间复杂度均与元素数量成正比。

## 示例

```cpp
import std;
import m3;

int main()
{
  m3::ivec3 values{8, 6, 9};
  const m3::ivec3 divisors{2, 0, 3};
  std::println("{}", values / divisors);
  if (auto result = m3::try_divide_into(values, values, divisors))
  {
    std::println("{}", values);
  }
  else
  {
    std::println("Error at component {}, input = {}", result.error().component, values);
  }
}
```

**可能的输出**

```text
[4, 0, 3]
Error at component 1, input = [8, 6, 9]
```

## 参阅

[向量](vector.zh-CN.md) · [方阵与求逆](matrix.zh-CN.md)
