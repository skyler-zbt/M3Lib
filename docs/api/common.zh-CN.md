# 通用数学函数

[API 索引](../API.zh-CN.md) · [English](common.md)

通用数学函数提供标量和向量重载。向量重载逐分量运算。

## 目录

1. [函数](#函数)
   1. [插值与限幅](#插值与限幅)
   2. [绝对值与符号](#绝对值与符号)
   3. [取整与余数](#取整与余数)
   4. [最小值与最大值](#最小值与最大值)
   5. [阶跃与平滑过渡](#阶跃与平滑过渡)
2. [重载与定义域](#重载与定义域)
3. [概要](#概要)
4. [示例](#示例)
5. [参阅](#参阅)

## 函数

由模块 `m3.math` 导出 · 命名空间 `m3`

### 插值与限幅

| 名称 | 说明 |
| --- | --- |
| [`mix`](#mix) | 线性插值与外插 |
| [`lerp`](#lerp) | 与 `mix` 等价 |
| [`clamp`](#clamp) | 将值限制在闭区间内 |

### 绝对值与符号

| 名称 | 说明 |
| --- | --- |
| [`abs`](#abs) | 绝对值 |
| [`sign`](#sign) | 符号函数 |

### 取整与余数

| 名称 | 说明 |
| --- | --- |
| [`floor`](#floor) | 向负无穷取整 |
| [`ceil`](#ceil) | 向正无穷取整 |
| [`fract`](#fract) | 相对向下取整值的小数部分 |
| [`mod`](#mod) | 按向下取整的商计算浮点余数 |

### 最小值与最大值

| 名称 | 说明 |
| --- | --- |
| [`min`](#min) | 两值中的较小值 |
| [`max`](#max) | 两值中的较大值 |

### 阶跃与平滑过渡

| 名称 | 说明 |
| --- | --- |
| [`step`](#step) | 阶跃函数 |
| [`smoothstep`](#smoothstep) | 在两条边界之间作三次插值 |

## 重载与定义域

重载 (1) 处理标量。向量重载对 `L` 个分量分别应用标量运算（`1 ≤ L ≤ 4`）。同一次调用中的向量须有相同的元素类型 `T`、维数 `L` 和限定符 `Q`。`T` 类型的标量参数作用于所有分量。例如，搭配 `vec3` 时用 `0.5f`，使两处推导出的类型均为 `float`。

`c_Arithmetic` 接受无 cv 限定的算术类型，包括 `bool`。`c_FloatingPoint` 要求浮点类型。以下说明假定浮点输入有限。每个分量都须满足相应函数的前置条件。

## 概要

以下声明省略了 `[[nodiscard]]`。

### mix

```cpp
template <c_Arithmetic T>
constexpr T mix(T x, T y, T a) noexcept;  // (1)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> mix(const Vec<L, T, Q>& x,
                           const Vec<L, T, Q>& y, T a) noexcept;  // (2)
```

| 参数 | 说明 |
| --- | --- |
| `x`, `y` | 两个端点。 |
| `a` | 标量权重，表示 `y` 的占比。 |

**返回值**　`x * (1 - a) + y * a`。浮点运算采用分量精度。有限端点相等时，任意有限权重均保持该值。权重超出 `[0, 1]` 时进行外插。端点不等时须保证中间量可表示。

**注解**　两个端点为异号零时，结果保留 `x` 的符号，即使权重为 `1`。

对于整数，权重同样为 `T`。运算使用无符号整数中间量，结果转回 `T`。若需小数权重，请选用浮点分量。

### lerp

```cpp
template <c_Arithmetic T>
constexpr T lerp(T x, T y, T a) noexcept;  // (1)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> lerp(const Vec<L, T, Q>& x,
                            const Vec<L, T, Q>& y, T a) noexcept;  // (2)
```

[`mix(x, y, a)`](#mix)。两者提供相同的重载，对相等端点和外插的保证也相同。

### clamp

```cpp
template <c_Arithmetic T>
constexpr T clamp(T x, T min_value, T max_value) noexcept;  // (1)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> clamp(const Vec<L, T, Q>& x, T min_value, T max_value) noexcept;  // (2)
```

| 参数 | 说明 |
| --- | --- |
| `x` | 输入标量或向量。 |
| `min_value`, `max_value` | 标量下界和上界，允许相等。 |

**返回值**　当 `x < min_value` 时，返回 `min_value`。当 `x > max_value` 时，返回 `max_value`。其余情况返回 `x`。上下界均为标量。

**错误处理**　上下界允许相等。若 `min_value > max_value`，两个重载都会调用 `std::abort()`。

**注解**　当 `x` 与边界相等时，结果保留 `x` 的零符号。例如，`clamp(-0.f, 0.f, 1.f)` 返回负零。用 M3Lib 的 `min` 和 `max` 组合计算可能得到正零，因为这两个函数相等时选第二个参数。

[示例 · 限制插值权重](#限制插值权重)

### abs

```cpp
template <c_Arithmetic T>
constexpr T abs(T x) noexcept;  // (1)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> abs(const Vec<L, T, Q>& x) noexcept;  // (2)
```

若 `x < 0`，返回 `-x`，否则返回 `x`。浮点负零会保留负号。

**错误处理**　绝对值须能用 `T` 表示。任一有符号整数分量等于 `std::numeric_limits<T>::lowest()` 时，函数调用 `std::abort()`。

### sign

```cpp
template <c_Arithmetic T>
constexpr T sign(T x) noexcept;  // (1)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> sign(const Vec<L, T, Q>& x) noexcept;  // (2)
```

`x` 为负数、零、正数时依次返回 `-1`、`0`、`1`，类型均为 `T`。正零和负零的结果相同。无符号输入的结果只有 `0` 或 `1`。

### floor

```cpp
template <c_FloatingPoint T>
constexpr T floor(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> floor(const Vec<L, T, Q>& x) noexcept;  // (2)
```

`std::floor(x)`，即不大于 `x` 的最大整数，以浮点数表示。例如 `floor(-1.25)` 得到 `-2.0`。

### ceil

```cpp
template <c_FloatingPoint T>
constexpr T ceil(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> ceil(const Vec<L, T, Q>& x) noexcept;  // (2)
```

`std::ceil(x)`，即不小于 `x` 的最小整数，以浮点数表示。例如 `ceil(-1.25)` 得到 `-1.0`。

### fract

```cpp
template <c_FloatingPoint T>
constexpr T fract(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> fract(const Vec<L, T, Q>& x) noexcept;  // (2)
```

`x - std::floor(x)`。例如 `fract(-1.25)` 得到 `0.75`。负数非常接近零时，结果可能舍入到 `1`。

### mod

```cpp
template <c_FloatingPoint T>
constexpr T mod(T x, T y) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> mod(const Vec<L, T, Q>& x,
                           const Vec<L, T, Q>& y) noexcept;  // (2)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> mod(const Vec<L, T, Q>& x, T y) noexcept;  // (3)
```

| 参数 | 说明 |
| --- | --- |
| `x` | 被除数。 |
| `y` | 非零除数。重载 (2) 使用对应分量，重载 (3) 对所有分量使用同一除数。 |

**返回值**　按向下取整的商计算的浮点余数 `x - y * floor(x / y)`。在精确运算下，非零余数与 `y` 同号。

**注解**　舍入可能改变余数的值，甚至符号。采用最近舍入和渐进下溢的 binary32 运算中，`mod(33554432.f, 3.f)` 得到 `0.f`，`mod(-0x1p-149f, 4.f)` 得到 `-0x1p-149f`。

商或乘积接近溢出时，结果可能与直接计算公式不同。下表中 `M` 表示 `float` 的最大有限值。

| 被除数 | 除数为 `11.f` | 除数为 `-11.f` |
| --- | --- | --- |
| `std::nextafter(M, 0.f)` | `0.f` | `0.f` |
| `M` | `9.f` | `-2.f` |

[示例 · 正负除数](#正负除数)

### min

```cpp
template <c_Arithmetic T>
constexpr T min(T x, T y) noexcept;  // (1)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> min(const Vec<L, T, Q>& x,
                           const Vec<L, T, Q>& y) noexcept;  // (2)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> min(const Vec<L, T, Q>& x, T y) noexcept;  // (3)
```

若 `x < y`，返回 `x`，否则返回 `y`。两值相等时选取第二个参数，正负零也如此。重载 (3) 将每个分量与同一标量 `y` 比较。

### max

```cpp
template <c_Arithmetic T>
constexpr T max(T x, T y) noexcept;  // (1)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> max(const Vec<L, T, Q>& x,
                           const Vec<L, T, Q>& y) noexcept;  // (2)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> max(const Vec<L, T, Q>& x, T y) noexcept;  // (3)
```

若 `x > y`，返回 `x`，否则返回 `y`。两值相等时选取第二个参数，正负零也如此。重载 (3) 将每个分量与同一标量 `y` 比较。

### step

```cpp
template <c_FloatingPoint T>
constexpr T step(T edge, T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> step(T edge, const Vec<L, T, Q>& x) noexcept;  // (2)
```

若 `x < edge`，返回 `T{0}`，否则返回 `T{1}`。第一个参数是标量阈值。恰好位于阈值时结果为 `1`。

### smoothstep

```cpp
template <c_FloatingPoint T>
constexpr T smoothstep(T edge0, T edge1, T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> smoothstep(T edge0, T edge1,
                                  const Vec<L, T, Q>& x) noexcept;  // (2)
```

| 参数 | 说明 |
| --- | --- |
| `edge0`, `edge1` | 过渡区间的标量端点，要求 `edge0 < edge1`。 |
| `x` | 输入标量或向量。 |

**返回值**　`x <= edge0` 时返回 `0`，`x >= edge1` 时返回 `1`。区间内令 `t = (x - edge0) / (edge1 - edge0)`，返回 `t * t * (3 - 2 * t)`。

**注解**　边界相等或颠倒时不保证结果。下降曲线可写成 `1.f - m3::smoothstep(0.f, 1.f, x)`。

[示例 · 区间中点](#区间中点)

## 示例

### 限制插值权重

```cpp
import std;
import m3;

int main() {
  const m3::vec2 a{1.f, 2.f}, b{5.f, 6.f};
  const float t = 1.5f;
  const auto u = m3::lerp(a, b, t);
  const auto v = m3::mix(a, b, m3::clamp(t, 0.f, 1.f));
  std::println("({}, {}) ({}, {})", u[0], u[1], v[0], v[1]);
}
```

**可能的输出**

```text
(7, 8) (5, 6)
```

### 正负除数

```cpp
import std;
import m3;

int main() {
  const auto r = m3::mod(m3::vec2{-5.f, 5.f}, m3::vec2{3.f, -3.f});
  std::println("{} {}", r[0], r[1]);
}
```

**可能的输出**

```text
1 -1
```

### 区间中点

```cpp
import std;
import m3;

int main() {
  const float x = 0.5f;
  std::println("{}", m3::step(0.5f, x));
  std::println("{}", m3::smoothstep(0.f, 1.f, x));
}
```

**可能的输出**

```text
1
0.5
```

## 参阅

[幂、对数与三角函数](transcendental.zh-CN.md) · [向量几何](geometry.zh-CN.md)
