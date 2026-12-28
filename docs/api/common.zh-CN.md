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
| [`smoothstep`](#smoothstep) | 从起点到终点作三次插值 |

## 重载与定义域

重载 (1) 处理标量。向量重载对 `L` 个分量分别应用标量运算（`1 ≤ L ≤ 4`）。同一次调用中的向量须有相同的元素类型 `T`、维数 `L` 和限定符 `Q`。`T` 类型的标量参数作用于所有分量。例如，搭配 `vec3` 时用 `0.5f`，使两处推导出的类型均为 `float`。

`c_Arithmetic` 接受无 cv 限定的算术类型，包括 `bool`。`c_FloatingPoint` 要求浮点类型。NaN 传播到对应分量。若参与运算的标量参数为 NaN，所有分量均返回 NaN。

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

**返回值**　`x * (1 - a) + y * a`。浮点运算采用分量精度。有限端点相等时，任意有限权重均保持该值。权重超出 `[0, 1]` 时进行外插。浮点端点不等时须保证中间量可表示。

**注解**　两个端点为异号零时，任意有限权重（包括 `1`）都保留 `x` 的符号。

对于 `bool` 以外的整数，权重同样为 `T`，结果遵循[整数运算规则](../API.zh-CN.md#数值域)。对于 `bool`，权重为 `false` 时取 `x`，为 `true` 时取 `y`。若需小数权重，请选用浮点分量。

### lerp

```cpp
template <c_Arithmetic T>
constexpr T lerp(T x, T y, T a) noexcept;  // (1)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> lerp(const Vec<L, T, Q>& x,
                            const Vec<L, T, Q>& y, T a) noexcept;  // (2)
```

**返回值**　与 [`mix(x, y, a)`](#mix) 等价，相等端点和外插的处理规则也相同。

**注解**　即使 `a` 在 `[0, 1]` 内，浮点舍入也可能使结果略微超出两个端点之间的闭区间。

### clamp

```cpp
template <c_Arithmetic T>
constexpr T clamp(T x, T bound0, T bound1) noexcept;  // (1)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> clamp(const Vec<L, T, Q>& x, T bound0, T bound1) noexcept;  // (2)
```

| 参数 | 说明 |
| --- | --- |
| `x` | 输入标量或向量。 |
| `bound0`, `bound1` | 两个标量边界，顺序不限，允许相等或为无穷。 |

**返回值**　`x` 低于下界时返回下界，高于上界时返回上界，在闭区间内时返回 `x`。任一参数为 NaN 时返回 NaN。

**注解**　若两个边界为异号零，负零为下界，正零为上界。`x` 为零且与边界相等时保留 `x` 的符号。例如，`clamp(-0.f, 1.f, 0.f)` 返回负零。

[示例 · 限制插值权重](#限制插值权重)

### abs

```cpp
template <c_Arithmetic T>
constexpr T abs(T x) noexcept;  // (1)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> abs(const Vec<L, T, Q>& x) noexcept;  // (2)
```

返回 `x` 的绝对值。正零和负零均得到正零，正负无穷均得到正无穷。

**注解**　有符号最小值 `std::numeric_limits<T>::lowest()` 的绝对值超出 `T` 的范围，`abs` 将结果饱和到 `std::numeric_limits<T>::max()`。[向量取负](vector.zh-CN.md#运算符)则保持该分量不变。

### sign

```cpp
template <c_Arithmetic T>
constexpr T sign(T x) noexcept;  // (1)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> sign(const Vec<L, T, Q>& x) noexcept;  // (2)
```

`x` 为负数、零、正数时依次返回 `-1`、`0`、`1`，类型均为 `T`。正零和负零的结果相同。NaN 返回 NaN。无符号输入的结果只有 `0` 或 `1`。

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

`x - std::floor(x)`。例如 `fract(-1.25)` 得到 `0.75`。负数非常接近零时，结果可能舍入到 `1`。非有限输入返回 NaN。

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
| `y` | 除数。重载 (2) 使用对应分量，重载 (3) 对所有分量使用同一除数。 |

**返回值**　除数为零或任一操作数非有限时返回 NaN。其余情况按向下取整的商计算的浮点余数 `x - y * floor(x / y)`。在精确运算下，非零余数与 `y` 同号。

**注解**　舍入可能改变余数的值，甚至符号。在[约定的浮点环境](../API.zh-CN.md#数值域)下，以 binary32 计算时，`mod(33554432.f, 3.f)` 得到 `0.f`，`mod(-0x1p-149f, 4.f)` 得到 `-0x1p-149f`。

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

**返回值**　返回较小值。任一参数为 NaN 时返回 NaN，异号零取负零，与顺序无关。重载 (3) 将每个分量与同一标量 `y` 比较。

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

**返回值**　返回较大值。任一参数为 NaN 时返回 NaN，异号零取正零，与顺序无关。重载 (3) 将每个分量与同一标量 `y` 比较。

### step

```cpp
template <c_FloatingPoint T>
constexpr T step(T edge, T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> step(T edge, const Vec<L, T, Q>& x) noexcept;  // (2)
```

`x < edge` 时返回 `T{0}`，`x >= edge` 时返回 `T{1}`。无穷按通常大小关系比较。任一参数为 NaN 时返回 NaN。

### smoothstep

```cpp
template <c_FloatingPoint T>
constexpr T smoothstep(T start, T end, T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> smoothstep(T start, T end,
                                  const Vec<L, T, Q>& x) noexcept;  // (2)
```

| 参数 | 说明 |
| --- | --- |
| `start`, `end` | 有限的标量起点和终点。`start > end` 时，曲线随 `x` 增大而下降。 |
| `x` | 输入标量或向量，允许为无穷。 |

**返回值**　两端点有限且不相等时，结果从 `start` 处的 `0` 过渡到 `end` 处的 `1`，区间外保持相应端点的值。区间内令 `t = (x - start) / (end - start)`，返回 `t * t * (3 - 2 * t)`。

两个有限端点相等时，结果为 [`step(start, x)`](#step)。任一参数为 NaN 或任一端点为无穷时返回 NaN。

[示例 · 区间中点](#区间中点)

## 示例

### 限制插值权重

```cpp
import std;
import m3;

int main()
{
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

int main()
{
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

int main()
{
  const float x = 0.5f;
  std::println("{}", m3::step(0.5f, x));
  std::println("{}", m3::smoothstep(0.f, 1.f, x));
  std::println("{}", m3::smoothstep(1.f, 0.f, m3::vec3{0.f, x, 1.f}));
  std::println("{}", m3::smoothstep(x, x, x));
}
```

**可能的输出**

```text
1
0.5
[1, 0.5, 0]
1
```

## 参阅

[幂、对数与三角函数](transcendental.zh-CN.md) · [向量几何](geometry.zh-CN.md)
