# Common mathematical functions

[API index](../API.md) · [简体中文](common.zh-CN.md)

Common mathematical functions operate on scalars or on individual components of vectors.

## Contents

1. [Functions](#functions)
   1. [Interpolation and clamping](#interpolation-and-clamping)
   2. [Absolute value and sign](#absolute-value-and-sign)
   3. [Rounding and remainder](#rounding-and-remainder)
   4. [Minimum and maximum](#minimum-and-maximum)
   5. [Step functions](#step-functions)
2. [Overloads and domains](#overloads-and-domains)
3. [Synopsis](#synopsis)
4. [Examples](#examples)
5. [See also](#see-also)

## Functions

Exported by module `m3.math` · Namespace `m3`

### Interpolation and clamping

| Name | Description |
| --- | --- |
| [`mix`](#mix) | Linear interpolation and extrapolation |
| [`lerp`](#lerp) | Equivalent to `mix` |
| [`clamp`](#clamp) | Restricts a value to a closed interval |

### Absolute value and sign

| Name | Description |
| --- | --- |
| [`abs`](#abs) | Absolute value |
| [`sign`](#sign) | Sign of a value |

### Rounding and remainder

| Name | Description |
| --- | --- |
| [`floor`](#floor) | Rounds toward negative infinity |
| [`ceil`](#ceil) | Rounds toward positive infinity |
| [`fract`](#fract) | Fractional part relative to `floor` |
| [`mod`](#mod) | Floating-point remainder using a floored quotient |

### Minimum and maximum

| Name | Description |
| --- | --- |
| [`min`](#min) | Smaller of two values |
| [`max`](#max) | Larger of two values |

### Step functions

| Name | Description |
| --- | --- |
| [`step`](#step) | Threshold function |
| [`smoothstep`](#smoothstep) | Cubic interpolation from a start value to an end value |

## Overloads and domains

Overload (1) operates on scalars. The vector overloads apply it independently to each of the `L` components (`1 ≤ L ≤ 4`). All vector arguments have the same element type `T`, dimension `L` and qualifier `Q`. A scalar argument of type `T` applies to every component. For example, use `0.5f` with `vec3` so both arguments deduce `float`.

`c_Arithmetic` accepts unqualified arithmetic types, including `bool`. `c_FloatingPoint` requires a floating-point type. NaN propagates to the affected component. A NaN scalar argument therefore affects the entire result.

## Synopsis

The declarations omit `[[nodiscard]]`.

### mix

```cpp
template <c_Arithmetic T>
constexpr T mix(T x, T y, T a) noexcept;  // (1)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> mix(const Vec<L, T, Q>& x,
                           const Vec<L, T, Q>& y, T a) noexcept;  // (2)
```

| Parameter | Description |
| --- | --- |
| `x`, `y` | Endpoints. |
| `a` | Scalar weight of `y`. |

**Return value** `x * (1 - a) + y * a`, evaluated in the element type for floating-point inputs. Equal finite endpoints retain their value for any finite weight. A weight outside `[0, 1]` extrapolates. For unequal floating-point endpoints, keep intermediate values in range.

**Notes** If the endpoints are opposite signed zeros, any finite weight, including `1`, preserves the sign of `x`.

For non-Boolean integers the weight also has type `T` and the result follows the [integer arithmetic rules](../API.md#numerical-domains). For `bool`, `false` selects `x` and `true` selects `y`. Use a floating-point element type for fractional weights.

### lerp

```cpp
template <c_Arithmetic T>
constexpr T lerp(T x, T y, T a) noexcept;  // (1)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> lerp(const Vec<L, T, Q>& x,
                            const Vec<L, T, Q>& y, T a) noexcept;  // (2)
```

**Return value** Equivalent to [`mix(x, y, a)`](#mix), including the rules for equal endpoints and extrapolation.

**Notes** Even with `a` in `[0, 1]`, floating-point rounding can place the result slightly outside the closed interval between the endpoints.

### clamp

```cpp
template <c_Arithmetic T>
constexpr T clamp(T x, T bound0, T bound1) noexcept;  // (1)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> clamp(const Vec<L, T, Q>& x, T bound0, T bound1) noexcept;  // (2)
```

| Parameter | Description |
| --- | --- |
| `x` | Input scalar or vector. |
| `bound0`, `bound1` | Scalar bounds in either order. They may be equal or infinite. |

**Return value** The lower bound if `x` lies below the interval, the upper bound if `x` lies above it, and `x` otherwise. A NaN in any argument yields NaN.

**Notes** If the bounds are opposite signed zeros, negative zero is the lower bound and positive zero the upper bound. An input zero equal to a bound keeps its sign. For example, `clamp(-0.f, 1.f, 0.f)` returns negative zero.

[Example · Clamping a blend weight](#clamping-a-blend-weight)

### abs

```cpp
template <c_Arithmetic T>
constexpr T abs(T x) noexcept;  // (1)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> abs(const Vec<L, T, Q>& x) noexcept;  // (2)
```

The magnitude of `x`. Both floating-point zeros give positive zero, and both infinities give positive infinity.

**Notes** For the signed minimum `std::numeric_limits<T>::lowest()`, the magnitude exceeds the range of `T`. `abs` saturates to `std::numeric_limits<T>::max()`. [Vector negation](vector.md#operators) leaves that component unchanged.

### sign

```cpp
template <c_Arithmetic T>
constexpr T sign(T x) noexcept;  // (1)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> sign(const Vec<L, T, Q>& x) noexcept;  // (2)
```

`-1` for a negative `x`, `0` for either zero and `1` for a positive `x`, all of type `T`. NaN yields NaN. Unsigned inputs can yield only `0` or `1`.

### floor

```cpp
template <c_FloatingPoint T>
constexpr T floor(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> floor(const Vec<L, T, Q>& x) noexcept;  // (2)
```

`std::floor(x)`, the greatest integer value no greater than `x`, as a floating-point number. For example, `floor(-1.25)` is `-2.0`.

### ceil

```cpp
template <c_FloatingPoint T>
constexpr T ceil(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> ceil(const Vec<L, T, Q>& x) noexcept;  // (2)
```

`std::ceil(x)`, the least integer value no less than `x`, as a floating-point number. For example, `ceil(-1.25)` is `-1.0`.

### fract

```cpp
template <c_FloatingPoint T>
constexpr T fract(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> fract(const Vec<L, T, Q>& x) noexcept;  // (2)
```

`x - std::floor(x)`. For example, `fract(-1.25)` is `0.75`. For negative values very close to zero, rounding can produce `1`. Non-finite inputs yield NaN.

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

| Parameter | Description |
| --- | --- |
| `x` | Dividend. |
| `y` | Divisor. Overload (2) uses corresponding components. Overload (3) uses one divisor for all components. |

**Return value** A zero divisor or a non-finite operand gives NaN. Otherwise the result is the floating-point remainder based on the floored quotient, `x - y * floor(x / y)`. In exact arithmetic a nonzero remainder has the sign of `y`.

**Notes** Rounding may change the value or even the sign of the remainder. For binary32 under the [assumed floating-point environment](../API.md#numerical-domains), `mod(33554432.f, 3.f)` gives `0.f` and `mod(-0x1p-149f, 4.f)` gives `-0x1p-149f`.

Near overflow of the quotient or product, the result can differ from direct evaluation. Here `M` is the largest finite `float`.

| Dividend | Divisor `11.f` | Divisor `-11.f` |
| --- | --- | --- |
| `std::nextafter(M, 0.f)` | `0.f` | `0.f` |
| `M` | `9.f` | `-2.f` |

[Example · Positive and negative divisors](#positive-and-negative-divisors)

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

**Return value** The smaller value. A NaN in either argument yields NaN. Opposite signed zeros give negative zero in either order. Overload (3) compares every component with the same `y`.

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

**Return value** The larger value. A NaN in either argument yields NaN. Opposite signed zeros give positive zero in either order. Overload (3) compares every component with the same `y`.

### step

```cpp
template <c_FloatingPoint T>
constexpr T step(T edge, T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> step(T edge, const Vec<L, T, Q>& x) noexcept;  // (2)
```

`T{0}` if `x < edge` and `T{1}` if `x >= edge`. Infinities compare in the usual order. A NaN in either argument yields NaN.

### smoothstep

```cpp
template <c_FloatingPoint T>
constexpr T smoothstep(T start, T end, T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> smoothstep(T start, T end,
                                  const Vec<L, T, Q>& x) noexcept;  // (2)
```

| Parameter | Description |
| --- | --- |
| `start`, `end` | Finite scalar endpoints. The transition falls as `x` increases if `start > end`. |
| `x` | Input scalar or vector. Infinities are allowed. |

**Return value** For distinct finite endpoints the result goes from `0` at `start` to `1` at `end` and stays at the corresponding value beyond either endpoint. Between them it is `t * t * (3 - 2 * t)` with `t = (x - start) / (end - start)`.

Equal finite endpoints give [`step(start, x)`](#step). A NaN in any argument or an infinite endpoint gives NaN.

[Example · Midpoint of a transition](#midpoint-of-a-transition)

## Examples

### Clamping a blend weight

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

**Possible output**

```text
(7, 8) (5, 6)
```

### Positive and negative divisors

```cpp
import std;
import m3;

int main()
{
  const auto r = m3::mod(m3::vec2{-5.f, 5.f}, m3::vec2{3.f, -3.f});
  std::println("{} {}", r[0], r[1]);
}
```

**Possible output**

```text
1 -1
```

### Midpoint of a transition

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

**Possible output**

```text
1
0.5
[1, 0.5, 0]
1
```

## See also

[Powers, logarithms and trigonometric functions](transcendental.md) · [Vector geometry](geometry.md)
