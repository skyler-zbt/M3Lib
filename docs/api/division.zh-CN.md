# 除法与输出参数

[API 索引](../API.zh-CN.md) · [English](division.md)

浮点除法直接返回商。整数除法用 `std::expected` 报告首个出错的分量。

## 目录

1. [类型](#类型)
2. [函数](#函数)
   1. [整数除法](#整数除法)
   2. [写回运算](#写回运算)
3. [除法运算](#除法运算)
4. [概要](#概要)
5. [复杂度](#复杂度)
6. [示例](#示例)
7. [参阅](#参阅)

## 类型

由模块 `m3.division` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`DivideError`](#divideerror-dividereason) | 首个无效商的原因和分量下标（类） |
| [`DivideReason`](#divideerror-dividereason) | 整数除法失败的原因（枚举） |

## 函数

### 整数除法

由模块 `m3.vector` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`try_divide`](#try_divide) | 整数向量逐分量相除或除以整数标量 |

由模块 `m3.matrix` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`try_divide`](#try_divide) | 整数矩阵除以整数标量 |
| [`try_component_divide`](#try_component_divide) | 整数矩阵逐元素相除 |

元素类型 `T` 须满足 [`c_DivisionInteger`](types.zh-CN.md#c_arithmetic-c_floatingpoint-c_divisioninteger)。所有商均向零截断。

### 写回运算

由模块 `m3.vector` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`try_divide_into`](#try_divide_into) | 整数向量的各分量均求商成功时写回结果 |
| [`add_into`](#add_into-subtract_into-multiply_into-divide_into) [`subtract_into`](#add_into-subtract_into-multiply_into-divide_into) | 写回向量的和或差 |
| [`multiply_into`](#add_into-subtract_into-multiply_into-divide_into) [`divide_into`](#add_into-subtract_into-multiply_into-divide_into) | 写回逐分量乘积或浮点商 |

## 除法运算

以下声明以 `V` 表示 `Vec<L, T, Q>`，以 `M` 表示 `Mat<C, R, T, Q>`。同一次调用的容器参数类型须相同。标量除数的类型为元素类型 `T`。

| 操作 | 浮点数 | 非 `bool` 整数 |
| --- | --- | --- |
| 向量除以向量 | [`a / b`](vector.zh-CN.md#运算符) | [`try_divide(a, b)`](#try_divide) |
| 向量或矩阵除以标量 | `a / t` | [`try_divide(a, t)`](#try_divide) |
| 矩阵逐元素相除 | [`component_divide(a, b)`](matrix.zh-CN.md#component_multiply-component_divide) | [`try_component_divide(a, b)`](#try_component_divide) |
| 写回向量商 | [`divide_into(out, a, b)`](#add_into-subtract_into-multiply_into-divide_into) | [`try_divide_into(out, a, b)`](#try_divide_into) |

浮点除法逐分量执行标量除法。在屏蔽浮点异常且未启用快速数学优化的 IEEE 环境中，运行期 `1 / -0.0` 得到负无穷，`0.0 / 0.0` 得到 NaN。这些表达式未必能常量求值。

## 概要

### DivideError, DivideReason

```cpp
enum class DivideReason { zero_divisor, quotient_out_of_range };
struct DivideError {
  DivideReason reason;
  std::size_t component;
};
```

#### 数据成员

| 成员 | 说明 |
| --- | --- |
| `reason` | [错误原因及处理建议](../API.zh-CN.md#divideerror) |
| `component` | 受检除法报告遍历顺序中的首个错误。向量使用从零开始的分量下标。矩阵使用 `列号 * R + 行号`。将下标除以 `R` 得列号，取余得行号。 |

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

**返回值**　由各分量的商组成的向量或矩阵。输入保持不变。

**错误处理**　失败时返回首个出错分量的 [`DivideError`](../API.zh-CN.md#divideerror)。

### try_component_divide

```cpp
constexpr std::expected<M, DivideError>
try_component_divide(const M& a, const M& b) noexcept;
```

| 参数 | 说明 |
| --- | --- |
| `a`, `b` | 同类型的整数矩阵，元素类型不能是 `bool`。 |

**返回值**　各元素为 `a(c, r) / b(c, r)` 的整数矩阵。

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

**返回值**　所有分量求商成功后，将结果写入 `out`，返回处于成功状态的 `std::expected<void, DivideError>`。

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
| `out` | 接收结果的向量。允许与任一输入为同一对象。 |
| `a`, `b` | 同类型的输入向量。 |

**效果**　将各分量的和、差、积或浮点商写入 `out`。(1)–(3) 接受算术元素，[整数范围要求](vector.zh-CN.md#运算符)与对应运算符相同。(4) 仅限浮点。

**返回值**　对 `out` 的引用。

## 复杂度

本页运算的最坏时间复杂度均与元素数量成正比。

## 示例

```cpp
import std;
import m3;

int main() {
  m3::ivec3 values{8, 6, 9};
  const m3::ivec3 divisors{2, 2, 3};
  if (auto result = m3::try_divide_into(values, values, divisors)) {
    std::println("{}", values);
  } else {
    std::println("Division failed at component {}", result.error().component);
  }
}
```

**可能的输出**

```text
[4, 3, 3]
```

## 参阅

[向量](vector.zh-CN.md) · [方阵与求逆](matrix.zh-CN.md)
