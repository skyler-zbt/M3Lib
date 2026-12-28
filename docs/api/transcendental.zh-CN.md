# 幂、对数与三角函数

[API 索引](../API.zh-CN.md) · [English](transcendental.md)

以下函数接受浮点标量或浮点向量。三角函数和反三角函数使用弧度。

## 目录

1. [函数](#函数)
   1. [幂与平方根](#幂与平方根)
   2. [指数与对数函数](#指数与对数函数)
   3. [三角函数](#三角函数)
   4. [反三角函数](#反三角函数)
   5. [角度换算](#角度换算)
2. [重载与定义域](#重载与定义域)
3. [概要](#概要)
4. [示例](#示例)
5. [参阅](#参阅)

## 函数

由模块 `m3.math` 导出 · 命名空间 `m3`

### 幂与平方根

| 名称 | 说明 |
| --- | --- |
| [`pow`](#pow) | 求指定次幂 |
| [`sqrt`](#sqrt) | 平方根 |
| [`inversesqrt`](#inversesqrt) | 平方根的倒数 |

### 指数与对数函数

| 名称 | 说明 |
| --- | --- |
| [`exp`](#exp) | 自然指数 |
| [`log`](#log) | 自然对数 |
| [`exp2`](#exp2) | 以 2 为底的指数 |
| [`log2`](#log2) | 以 2 为底的对数 |

### 三角函数

| 名称 | 说明 |
| --- | --- |
| [`sin`](#sin) | 正弦 |
| [`cos`](#cos) | 余弦 |
| [`tan`](#tan) | 正切 |

### 反三角函数

| 名称 | 说明 |
| --- | --- |
| [`asin`](#asin) | 反正弦 |
| [`acos`](#acos) | 反余弦 |
| [`atan`](#atan) | 反正切 |
| [`atan2`](#atan2) | 由两个坐标求极角 |

### 角度换算

| 名称 | 说明 |
| --- | --- |
| [`radians`](#radians) | 将度转换为弧度 |
| [`degrees`](#degrees) | 将弧度转换为度 |

## 重载与定义域

`T` 须为浮点类型。重载 (1) 处理标量。重载 (2) 对每个分量做相同运算，并保留维数 `L`（`1 ≤ L ≤ 4`）、元素类型 `T` 和限定符 `Q`。调用 `pow` 和 `atan2` 时，传入两个同类型的标量或两个同类型的向量。

除另有说明外，以下说明假定输入有限。每个分量均须落在所述定义域内。输入超出定义域或结果超出 `T` 的范围时，M3Lib 不提供额外保证。数学错误的处理取决于底层标准库和浮点环境。只有实参和底层运算均允许时，`constexpr` 声明的函数才能在常量求值中使用。

## 概要

以下声明省略了 `[[nodiscard]]`。

### pow

```cpp
template <c_FloatingPoint T>
constexpr T pow(T x, T y) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> pow(const Vec<L, T, Q>& x,
                           const Vec<L, T, Q>& y) noexcept;  // (2)
```

| 参数 | 说明 |
| --- | --- |
| `x` | 底数。 |
| `y` | 指数。底数为负时须取整数值，底数为零时应取正值。 |

**返回值**　`std::pow(x, y)`。重载 (2) 对每个 `i` 计算 `std::pow(x[i], y[i])`。若要对 `vec3` 的所有分量使用同一指数，可将 `m3::vec3{2.f}` 这样的向量传给 `y`。

### sqrt

```cpp
template <c_FloatingPoint T>
constexpr T sqrt(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> sqrt(const Vec<L, T, Q>& v) noexcept;  // (2)
```

`std::sqrt(x)`，即 `x` 的算术平方根。允许输入零。负数在实数定义域之外。

### inversesqrt

```cpp
template <c_FloatingPoint T>
constexpr T inversesqrt(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> inversesqrt(const Vec<L, T, Q>& v) noexcept;  // (2)
```

对有限正数 `x`，返回 `T{1} / std::sqrt(x)`。正零和负零得到同号无穷，正无穷得到正零。负数和 NaN 得到 NaN。若需要归一化可能为零的向量，请使用 [`normalize`](geometry.zh-CN.md#normalize)。

### exp

```cpp
template <c_FloatingPoint T>
constexpr T exp(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> exp(const Vec<L, T, Q>& v) noexcept;  // (2)
```

`std::exp(x)`，即自然常数 *e* 的 `x` 次幂。对应的反函数为 [`log`](#log)。

### log

```cpp
template <c_FloatingPoint T>
constexpr T log(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> log(const Vec<L, T, Q>& v) noexcept;  // (2)
```

`std::log(x)`，即以自然常数 *e* 为底的 `x` 的对数。参数须为正数。零是极点，负数在实数定义域之外。

### exp2

```cpp
template <c_FloatingPoint T>
constexpr T exp2(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> exp2(const Vec<L, T, Q>& v) noexcept;  // (2)
```

`std::exp2(x)`，即 2 的 `x` 次幂。负指数对应正指数幂的倒数，结果可能舍入或下溢。

### log2

```cpp
template <c_FloatingPoint T>
constexpr T log2(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> log2(const Vec<L, T, Q>& v) noexcept;  // (2)
```

正数 `x` 以 2 为底的对数 `std::log2(x)`。零是极点，负数在实数定义域之外。

[示例 · 逐分量求幂](#逐分量求幂)

### sin

```cpp
template <c_FloatingPoint T>
constexpr T sin(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> sin(const Vec<L, T, Q>& v) noexcept;  // (2)
```

`std::sin(x)`，即弧度角 `x` 的正弦值。若已知角度数，可先用 [`radians`](#radians) 转为弧度。

### cos

```cpp
template <c_FloatingPoint T>
constexpr T cos(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> cos(const Vec<L, T, Q>& v) noexcept;  // (2)
```

`std::cos(x)`，即弧度角 `x` 的余弦值。它是单位圆上该角所对应点的横坐标。

### tan

```cpp
template <c_FloatingPoint T>
constexpr T tan(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> tan(const Vec<L, T, Q>& v) noexcept;  // (2)
```

`std::tan(x)`，即弧度角 `x` 的正切值。数学上的极点位于 π/2 的奇数倍处。接近极点的角经舍入后可能得到很大的有限结果。

### asin

```cpp
template <c_FloatingPoint T>
constexpr T asin(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> asin(const Vec<L, T, Q>& v) noexcept;  // (2)
```

`std::asin(x)`，以弧度表示，取值范围为 `[−π/2, π/2]`。输入须在 `[-1, 1]` 内。

### acos

```cpp
template <c_FloatingPoint T>
constexpr T acos(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> acos(const Vec<L, T, Q>& v) noexcept;  // (2)
```

`std::acos(x)`，以弧度表示，取值范围为 `[0, π]`。输入须在 `[-1, 1]` 内。若两个已知单位向量的点积因舍入略超出该区间，可先用 [`clamp`](common.zh-CN.md#clamp) 限制范围。

### atan

```cpp
template <c_FloatingPoint T>
constexpr T atan(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> atan(const Vec<L, T, Q>& v) noexcept;  // (2)
```

`std::atan(x)`，即比值 `x` 的反正切主值，以弧度表示。对有限输入，数学结果位于 `−π/2` 与 `π/2` 之间。需要保留象限信息时，请将两个坐标传给 [`atan2`](#atan2)。

### atan2

```cpp
template <c_FloatingPoint T>
constexpr T atan2(T y, T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> atan2(const Vec<L, T, Q>& y,
                             const Vec<L, T, Q>& x) noexcept;  // (2)
```

| 参数 | 说明 |
| --- | --- |
| `y` | 纵坐标，先传入。 |
| `x` | 横坐标。 |

**返回值**　`std::atan2(y, x)`，即从 x 轴正向到 `(x, y)` 的有向角，以弧度表示，取值范围为 `[−π, π]`。两个坐标的符号共同决定象限。重载 (2) 为每对 `(x[i], y[i])` 分别计算一个角。

**注解**　原点没有确定的方向。

[示例 · 两个象限中的极角](#两个象限中的极角)

### radians

```cpp
template <c_FloatingPoint T>
constexpr T radians(T degrees) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> radians(const Vec<L, T, Q>& v) noexcept;  // (2)
```

`degrees * (π / 180)`，其中 π 从 `long double` 字面量转换为 `T`。结果可跨越多圈。

### degrees

```cpp
template <c_FloatingPoint T>
constexpr T degrees(T radians) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> degrees(const Vec<L, T, Q>& v) noexcept;  // (2)
```

`radians * (180 / π)`，其中 π 从 `long double` 字面量转换为 `T`。结果不对 360 取模。角度与弧度往返转换可能产生舍入误差。

## 示例

### 逐分量求幂

```cpp
import std;
import m3;

int main()
{
  const m3::vec2 base{2.f, 4.f};
  const auto powers = m3::pow(base, m3::vec2{3.f, 2.f});
  const auto logs = m3::log2(powers);
  std::println("({:.1f}, {:.1f})", logs[0], logs[1]);
}
```

**可能的输出**

```text
(3.0, 4.0)
```

### 两个象限中的极角

```cpp
import std;
import m3;

int main()
{
  const m3::vec2 x{1.f, -1.f}, y{1.f, 1.f};
  const auto angles = m3::degrees(m3::atan2(y, x));
  const auto heights = m3::sin(m3::radians(angles));
  std::println("{:.1f} {:.1f}", angles[0], angles[1]);
  std::println("{:.3f} {:.3f}", heights[0], heights[1]);
}
```

**可能的输出**

```text
45.0 135.0
0.707 0.707
```

## 参阅

[通用数学函数](common.zh-CN.md) · [向量几何](geometry.zh-CN.md)
