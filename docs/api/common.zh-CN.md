# 通用数学函数

[API 索引](../API.zh-CN.md) · [English](common.md)

由模块 `m3.math` 导出。导入 `m3` 后可在命名空间 `m3` 中使用。下列声明省略了 `[[nodiscard]]`。

| 函数 | 用途 |
| --- | --- |
| [`mix`](#mix) | 线性插值与外插 |
| [`lerp`](#lerp) | 与 `mix` 等价 |
| [`clamp`](#clamp) | 将值限制在闭区间内 |
| [`abs`](#abs) | 绝对值 |
| [`sign`](#sign) | 符号函数 |
| [`floor`](#floor) | 向负无穷取整 |
| [`ceil`](#ceil) | 向正无穷取整 |
| [`fract`](#fract) | 相对向下取整值的小数部分 |
| [`mod`](#mod) | 按向下取整的商计算浮点余数 |
| [`min`](#min) | 两值中的较小值 |
| [`max`](#max) | 两值中的较大值 |
| [`step`](#step) | 阶跃函数 |
| [`smoothstep`](#smoothstep) | 在两条边界之间作三次插值 |

重载 (1) 处理标量。向量重载对 `L` 个分量分别应用标量运算（`1 ≤ L ≤ 4`）。同一次调用中的向量须有相同的元素类型 `T`、维数 `L` 和限定符 `Q`。`T` 类型的标量参数作用于所有分量。例如，搭配 `vec3` 时用 `0.5f`，使两处推导出的类型均为 `float`。

`c_Arithmetic` 接受无 cv 限定的算术类型，包括 `bool`。`c_FloatingPoint` 要求浮点类型。以下说明假定浮点输入有限。每个分量都须满足相应函数的前置条件。

## mix

```cpp
template <c_Arithmetic T>
constexpr T mix(T x, T y, T a) noexcept;  // (1)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> mix(const Vec<L, T, Q>& x,
                           const Vec<L, T, Q>& y, T a) noexcept;  // (2)
```

**参数**　`x`、`y` 为两端点。标量 `a` 为 `y` 的权重。

**返回值**　`x * (1 - a) + y * a`。浮点运算采用分量精度。有限端点相等时，任意有限权重均保持该值。权重超出 `[0, 1]` 时进行外插。端点不等时须保证中间量可表示。

当前实现先判断端点是否相等。若两端点是异号零，结果保留 `x` 的符号，即使权重为 `1`。

对于整数，权重同样为 `T`。运算使用无符号整数中间量，结果转回 `T`。若需小数权重，请选用浮点分量。

## lerp

```cpp
template <c_Arithmetic T>
constexpr T lerp(T x, T y, T a) noexcept;  // (1)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> lerp(const Vec<L, T, Q>& x,
                            const Vec<L, T, Q>& y, T a) noexcept;  // (2)
```

**返回值**　[`mix(x, y, a)`](#mix)。两者提供相同的重载，对相等端点和外插的保证也相同。

## clamp

```cpp
template <c_Arithmetic T>
constexpr T clamp(T x, T min_value, T max_value) noexcept;  // (1)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> clamp(const Vec<L, T, Q>& x, T min_value, T max_value) noexcept;  // (2)
```

**返回值**　当 `x < min_value` 时，返回 `min_value`。当 `x > max_value` 时，返回 `max_value`。其余情况返回 `x`。上下界均为标量。

**错误处理**　上下界允许相等。若 `min_value > max_value`，两个重载都会调用 `std::abort()`。

当 `x` 与边界相等时，结果保留 `x` 的零符号。例如，`clamp(-0.f, 0.f, 1.f)` 返回负零。用 M3Lib 的 `min` 和 `max` 组合计算可能得到正零，因为这两个函数相等时选第二个参数。

### 示例 · 限制插值权重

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

可能的输出

```text
(7, 8) (5, 6)
```

## abs

```cpp
template <c_Arithmetic T>
constexpr T abs(T x) noexcept;  // (1)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> abs(const Vec<L, T, Q>& x) noexcept;  // (2)
```

**返回值**　若 `x < 0`，返回 `-x`，否则返回 `x`。浮点负零会保留负号。

**错误处理**　绝对值须能用 `T` 表示。任一有符号整数分量等于 `std::numeric_limits<T>::lowest()` 时，函数调用 `std::abort()`。

## sign

```cpp
template <c_Arithmetic T>
constexpr T sign(T x) noexcept;  // (1)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> sign(const Vec<L, T, Q>& x) noexcept;  // (2)
```

**返回值**　`x` 为负数、零、正数时依次返回 `-1`、`0`、`1`，类型均为 `T`。正零和负零的结果相同。无符号输入的结果只有 `0` 或 `1`。

## floor

```cpp
template <c_FloatingPoint T>
constexpr T floor(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> floor(const Vec<L, T, Q>& x) noexcept;  // (2)
```

**返回值**　`std::floor(x)`，即不大于 `x` 的最大整数，以浮点数表示。例如 `floor(-1.25)` 得到 `-2.0`。

## ceil

```cpp
template <c_FloatingPoint T>
constexpr T ceil(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> ceil(const Vec<L, T, Q>& x) noexcept;  // (2)
```

**返回值**　`std::ceil(x)`，即不小于 `x` 的最小整数，以浮点数表示。例如 `ceil(-1.25)` 得到 `-1.0`。

## fract

```cpp
template <c_FloatingPoint T>
constexpr T fract(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> fract(const Vec<L, T, Q>& x) noexcept;  // (2)
```

**返回值**　`x - std::floor(x)`。例如 `fract(-1.25)` 得到 `0.75`。负数非常接近零时，结果可能舍入到 `1`。

## mod

```cpp
template <c_FloatingPoint T>
constexpr T mod(T x, T y) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> mod(const Vec<L, T, Q>& x,
                           const Vec<L, T, Q>& y) noexcept;  // (2)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> mod(const Vec<L, T, Q>& x, T y) noexcept;  // (3)
```

**参数**　`x` 为被除数，`y` 为非零除数。重载 (2) 对应分量相除。重载 (3) 对所有分量使用同一除数。

**返回值**　通常为 `x - y * floor(x / y)`。乘积先舍入到 `T`，再做减法。精确运算下，非零余数与 `y` 同号。商很大时，舍入可能改变结果。以向最近值舍入的 binary32 为例，`mod(33554432.f, 3.f)` 得到 `0.f`，而整数余数为 `2`。

绝对值极小的负商可能在调用 `floor` 前舍入为负零。在上述条件下，若保留次正规数，`mod(-0x1p-149f, 4.f)` 返回 `-0x1p-149f`，符号与除数相反。

**注解**　设 `M` 为 `T` 的最大有限值，`b = abs(y)`，`q = floor(x / y)`。以下任一条件成立时，函数使用 `std::fmod(x, y)`，包括恰好等于舍入后阈值的情况。若该余数非零且与 `y` 异号，再加一次 `y`。

- 除法前，`b < 1` 且 `abs(x) >= M * b`。
- 乘法前，`abs(q) > 1` 且 `b >= M / abs(q)`。

以向最近值舍入的 binary32 为例，第二项检查会在输入达到最大有限值时改变计算方式。

| 被除数 | 除数为 `11.f` | 除数为 `-11.f` |
| --- | --- | --- |
| `std::nextafter(M, 0.f)` | `0.f` | `0.f` |
| `M` | `9.f` | `-2.f` |

### 示例 · 正负除数

```cpp
import std;
import m3;

int main() {
  const auto r = m3::mod(m3::vec2{-5.f, 5.f}, m3::vec2{3.f, -3.f});
  std::println("{} {}", r[0], r[1]);
}
```

可能的输出

```text
1 -1
```

## min

```cpp
template <c_Arithmetic T>
constexpr T min(T x, T y) noexcept;  // (1)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> min(const Vec<L, T, Q>& x,
                           const Vec<L, T, Q>& y) noexcept;  // (2)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> min(const Vec<L, T, Q>& x, T y) noexcept;  // (3)
```

**返回值**　若 `x < y`，返回 `x`，否则返回 `y`。两值相等时选取第二个参数，正负零也如此。重载 (3) 将每个分量与同一标量 `y` 比较。

## max

```cpp
template <c_Arithmetic T>
constexpr T max(T x, T y) noexcept;  // (1)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> max(const Vec<L, T, Q>& x,
                           const Vec<L, T, Q>& y) noexcept;  // (2)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> max(const Vec<L, T, Q>& x, T y) noexcept;  // (3)
```

**返回值**　若 `x > y`，返回 `x`，否则返回 `y`。两值相等时选取第二个参数，正负零也如此。重载 (3) 将每个分量与同一标量 `y` 比较。

## step

```cpp
template <c_FloatingPoint T>
constexpr T step(T edge, T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> step(T edge, const Vec<L, T, Q>& x) noexcept;  // (2)
```

**返回值**　若 `x < edge`，返回 `T{0}`，否则返回 `T{1}`。第一个参数是标量阈值。恰好位于阈值时结果为 `1`。

## smoothstep

```cpp
template <c_FloatingPoint T>
constexpr T smoothstep(T edge0, T edge1, T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> smoothstep(T edge0, T edge1,
                                  const Vec<L, T, Q>& x) noexcept;  // (2)
```

**前置条件**　调用者须保证 `edge0 < edge1`。边界相等或颠倒时不保证结果。下降曲线可写成 `1.f - m3::smoothstep(0.f, 1.f, x)`。

**返回值**　`x <= edge0` 时返回 `0`，`x >= edge1` 时返回 `1`。两者之间返回 `t * t * (3 - 2 * t)`，其中 `t` 为限制到 `[0, 1]` 内的 `(x - edge0) / (edge1 - edge0)`。若区间宽度可能超出 `T` 的范围，计算时会先缩放再相减。

### 示例 · 区间中点

```cpp
import std;
import m3;

int main() {
  const float x = 0.5f;
  std::println("{}", m3::step(0.5f, x));
  std::println("{}", m3::smoothstep(0.f, 1.f, x));
}
```

可能的输出

```text
1
0.5
```
