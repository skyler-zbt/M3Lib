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
| [`smoothstep`](#smoothstep) | Cubic interpolation between two edges |

## Overloads and domains

Overload (1) operates on scalars. The vector overloads apply it independently to each of the `L` components (`1 ≤ L ≤ 4`). All vector arguments have the same element type `T`, dimension `L` and qualifier `Q`. A scalar argument of type `T` applies to every component. For example, use `0.5f` with `vec3` so both arguments deduce `float`.

`c_Arithmetic` accepts unqualified arithmetic types, including `bool`. `c_FloatingPoint` requires a floating-point type. The descriptions assume finite floating-point inputs. Each precondition applies to every component.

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

**Return value** `x * (1 - a) + y * a`, evaluated in the element type for floating-point inputs. Equal finite endpoints retain their value for any finite weight. A weight outside `[0, 1]` extrapolates. Keep the intermediate values in range for unequal endpoints.

**Notes** For endpoints of opposite signed zeros, the result preserves the sign of `x` even at weight `1`.

For integers the weight also has type `T`. The calculation uses unsigned intermediates and converts the result back to `T`. Use a floating-point element type for fractional weights.

### lerp

```cpp
template <c_Arithmetic T>
constexpr T lerp(T x, T y, T a) noexcept;  // (1)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> lerp(const Vec<L, T, Q>& x,
                            const Vec<L, T, Q>& y, T a) noexcept;  // (2)
```

[`mix(x, y, a)`](#mix). Both names have the same overloads and the same guarantees for equal endpoints and extrapolation.

### clamp

```cpp
template <c_Arithmetic T>
constexpr T clamp(T x, T min_value, T max_value) noexcept;  // (1)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> clamp(const Vec<L, T, Q>& x, T min_value, T max_value) noexcept;  // (2)
```

| Parameter | Description |
| --- | --- |
| `x` | Input scalar or vector. |
| `min_value`, `max_value` | Scalar lower and upper bounds. They may be equal. |

**Return value** `min_value` if `x < min_value`, `max_value` if `x > max_value`, and `x` otherwise. Both bounds are scalars.

**Error handling** Equal bounds are valid. If `min_value > max_value`, both overloads call `std::abort()`.

**Notes** Ties with a bound preserve the sign of an input zero. For example, `clamp(-0.f, 0.f, 1.f)` returns negative zero. Composing M3Lib's `min` and `max` can give positive zero because both select the second operand on ties.

[Example · Clamping a blend weight](#clamping-a-blend-weight)

### abs

```cpp
template <c_Arithmetic T>
constexpr T abs(T x) noexcept;  // (1)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> abs(const Vec<L, T, Q>& x) noexcept;  // (2)
```

`-x` if `x < 0`, otherwise `x`. This preserves floating-point negative zero.

**Error handling** The magnitude must be representable in `T`. A signed integer equal to `std::numeric_limits<T>::lowest()` in any component causes a call to `std::abort()`.

### sign

```cpp
template <c_Arithmetic T>
constexpr T sign(T x) noexcept;  // (1)

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> sign(const Vec<L, T, Q>& x) noexcept;  // (2)
```

`-1` for a negative `x`, `0` for either zero and `1` for a positive `x`, all of type `T`. Unsigned inputs can yield only `0` or `1`.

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

`x - std::floor(x)`. For example, `fract(-1.25)` is `0.75`. For negative values very close to zero, rounding can produce `1`.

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
| `y` | Nonzero divisor. Overload (2) uses corresponding components. Overload (3) uses one divisor for all components. |

**Return value** The floating-point remainder based on the floored quotient, `x - y * floor(x / y)`. In exact arithmetic a nonzero remainder has the sign of `y`.

**Notes** Rounding may change the value or even the sign of the remainder. In binary32 with round-to-nearest and gradual underflow, `mod(33554432.f, 3.f)` gives `0.f` and `mod(-0x1p-149f, 4.f)` gives `-0x1p-149f`.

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

`x` if `x < y`, otherwise `y`. A tie selects the second argument, including for signed zeros. Overload (3) compares every component with the same `y`.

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

`x` if `x > y`, otherwise `y`. A tie selects the second argument, including for signed zeros. Overload (3) compares every component with the same `y`.

### step

```cpp
template <c_FloatingPoint T>
constexpr T step(T edge, T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> step(T edge, const Vec<L, T, Q>& x) noexcept;  // (2)
```

`T{0}` if `x < edge`, otherwise `T{1}`. The scalar threshold comes first. At the threshold the result is `1`.

### smoothstep

```cpp
template <c_FloatingPoint T>
constexpr T smoothstep(T edge0, T edge1, T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> smoothstep(T edge0, T edge1,
                                  const Vec<L, T, Q>& x) noexcept;  // (2)
```

| Parameter | Description |
| --- | --- |
| `edge0`, `edge1` | Scalar edges of the transition interval. Requires `edge0 < edge1`. |
| `x` | Input scalar or vector. |

**Return value** Returns `0` if `x <= edge0` and `1` if `x >= edge1`. Between the edges, returns `t * t * (3 - 2 * t)` with `t = (x - edge0) / (edge1 - edge0)`.

**Notes** The result is unspecified for equal or reversed edges. For a falling curve use `1.f - m3::smoothstep(0.f, 1.f, x)`.

[Example · Midpoint of a transition](#midpoint-of-a-transition)

## Examples

### Clamping a blend weight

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

**Possible output**

```text
(7, 8) (5, 6)
```

### Positive and negative divisors

```cpp
import std;
import m3;

int main() {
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

int main() {
  const float x = 0.5f;
  std::println("{}", m3::step(0.5f, x));
  std::println("{}", m3::smoothstep(0.f, 1.f, x));
}
```

**Possible output**

```text
1
0.5
```

## See also

[Powers, logarithms and trigonometric functions](transcendental.md) · [Vector geometry](geometry.md)
