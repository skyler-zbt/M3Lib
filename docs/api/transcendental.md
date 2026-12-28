# Powers, logarithms and trigonometric functions

[API index](../API.md) · [简体中文](transcendental.zh-CN.md)

These functions accept floating-point scalars or vectors. Trigonometric and inverse trigonometric functions use radians.

## Contents

1. [Functions](#functions)
   1. [Power and square root functions](#power-and-square-root-functions)
   2. [Exponential and logarithmic functions](#exponential-and-logarithmic-functions)
   3. [Trigonometric functions](#trigonometric-functions)
   4. [Inverse trigonometric functions](#inverse-trigonometric-functions)
   5. [Angle conversions](#angle-conversions)
2. [Overloads and domains](#overloads-and-domains)
3. [Synopsis](#synopsis)
4. [Examples](#examples)
5. [See also](#see-also)

## Functions

Exported by module `m3.math` · Namespace `m3`

### Power and square root functions

| Name | Description |
| --- | --- |
| [`pow`](#pow) | Raises a base to a power |
| [`sqrt`](#sqrt) | Square root |
| [`inversesqrt`](#inversesqrt) | Reciprocal square root |

### Exponential and logarithmic functions

| Name | Description |
| --- | --- |
| [`exp`](#exp) | Natural exponential |
| [`log`](#log) | Natural logarithm |
| [`exp2`](#exp2) | Base-2 exponential |
| [`log2`](#log2) | Base-2 logarithm |

### Trigonometric functions

| Name | Description |
| --- | --- |
| [`sin`](#sin) | Sine |
| [`cos`](#cos) | Cosine |
| [`tan`](#tan) | Tangent |

### Inverse trigonometric functions

| Name | Description |
| --- | --- |
| [`asin`](#asin) | Inverse sine |
| [`acos`](#acos) | Inverse cosine |
| [`atan`](#atan) | Inverse tangent |
| [`atan2`](#atan2) | Polar angle from two coordinates |

### Angle conversions

| Name | Description |
| --- | --- |
| [`radians`](#radians) | Converts degrees to radians |
| [`degrees`](#degrees) | Converts radians to degrees |

## Overloads and domains

`T` must be a floating-point type. Overload (1) operates on scalars. Overload (2) applies the same operation to each component and preserves the dimension `L` (`1 ≤ L ≤ 4`), element type `T` and qualifier `Q`. For `pow` and `atan2`, supply two scalars of the same type or two vectors of the same type.

Unless otherwise specified, the descriptions assume finite inputs. The domains below apply to every component. Calls outside those domains and results outside the range of `T` have no additional M3Lib guarantees. The underlying standard library and floating-point environment govern math errors. A `constexpr` declaration allows constant evaluation when the arguments and underlying operations permit it.

## Synopsis

The declarations omit `[[nodiscard]]`.

### pow

```cpp
template <c_FloatingPoint T>
constexpr T pow(T x, T y) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> pow(const Vec<L, T, Q>& x,
                           const Vec<L, T, Q>& y) noexcept;  // (2)
```

| Parameter | Description |
| --- | --- |
| `x` | Base. |
| `y` | Exponent. Use an integer-valued exponent for a negative base and a positive exponent for a zero base. |

**Return value** `std::pow(x, y)`. Overload (2) computes `std::pow(x[i], y[i])` for each `i`. To apply one exponent to a `vec3`, use a vector such as `m3::vec3{2.f}` for `y`.

### sqrt

```cpp
template <c_FloatingPoint T>
constexpr T sqrt(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> sqrt(const Vec<L, T, Q>& v) noexcept;  // (2)
```

`std::sqrt(x)`, the principal square root of `x`. Zero is a valid input. Negative values lie outside the real domain.

### inversesqrt

```cpp
template <c_FloatingPoint T>
constexpr T inversesqrt(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> inversesqrt(const Vec<L, T, Q>& v) noexcept;  // (2)
```

`T{1} / std::sqrt(x)` for positive finite `x`. Either zero gives infinity with the same sign. Positive infinity gives positive zero. Negative values and NaN give NaN. To normalize a vector that might be zero, use [`normalize`](geometry.md#normalize).

### exp

```cpp
template <c_FloatingPoint T>
constexpr T exp(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> exp(const Vec<L, T, Q>& v) noexcept;  // (2)
```

`std::exp(x)`, the value of *e* raised to the power `x`. Its inverse on positive results is [`log`](#log).

### log

```cpp
template <c_FloatingPoint T>
constexpr T log(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> log(const Vec<L, T, Q>& v) noexcept;  // (2)
```

`std::log(x)`, the logarithm of `x` to base *e*. The argument must be positive. Zero is a pole and negative values lie outside the real domain.

### exp2

```cpp
template <c_FloatingPoint T>
constexpr T exp2(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> exp2(const Vec<L, T, Q>& v) noexcept;  // (2)
```

`std::exp2(x)`, the value of 2 raised to the power `x`. A negative exponent yields the reciprocal of the corresponding positive power, subject to rounding and underflow.

### log2

```cpp
template <c_FloatingPoint T>
constexpr T log2(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> log2(const Vec<L, T, Q>& v) noexcept;  // (2)
```

`std::log2(x)` for positive `x`. Zero is a pole and negative values lie outside the real domain.

[Example · Component-wise powers](#component-wise-powers)

### sin

```cpp
template <c_FloatingPoint T>
constexpr T sin(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> sin(const Vec<L, T, Q>& v) noexcept;  // (2)
```

`std::sin(x)`, the sine of an angle in radians. Convert a degree measure with [`radians`](#radians) before the call.

### cos

```cpp
template <c_FloatingPoint T>
constexpr T cos(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> cos(const Vec<L, T, Q>& v) noexcept;  // (2)
```

`std::cos(x)`, the cosine of an angle in radians. The cosine is the first coordinate of the point at angle `x` on the unit circle.

### tan

```cpp
template <c_FloatingPoint T>
constexpr T tan(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> tan(const Vec<L, T, Q>& v) noexcept;  // (2)
```

`std::tan(x)`, the tangent of an angle in radians. The mathematical poles occur at odd multiples of π/2. A rounded input close to a pole can produce a large finite result.

### asin

```cpp
template <c_FloatingPoint T>
constexpr T asin(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> asin(const Vec<L, T, Q>& v) noexcept;  // (2)
```

`std::asin(x)` in radians, in the interval `[−π/2, π/2]`. The input must lie in `[-1, 1]`.

### acos

```cpp
template <c_FloatingPoint T>
constexpr T acos(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> acos(const Vec<L, T, Q>& v) noexcept;  // (2)
```

`std::acos(x)` in radians, in the interval `[0, π]`. The input must lie in `[-1, 1]`. If rounding puts the dot product of two known unit vectors just outside that interval, use [`clamp`](common.md#clamp) before calling `acos`.

### atan

```cpp
template <c_FloatingPoint T>
constexpr T atan(T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> atan(const Vec<L, T, Q>& v) noexcept;  // (2)
```

`std::atan(x)`, the principal inverse tangent of the ratio `x` in radians. For finite inputs the mathematical angle lies between `−π/2` and `π/2`. To preserve quadrant information, pass the two coordinates to [`atan2`](#atan2).

### atan2

```cpp
template <c_FloatingPoint T>
constexpr T atan2(T y, T x) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> atan2(const Vec<L, T, Q>& y,
                             const Vec<L, T, Q>& x) noexcept;  // (2)
```

| Parameter | Description |
| --- | --- |
| `y` | Vertical coordinate, supplied first. |
| `x` | Horizontal coordinate. |

**Return value** `std::atan2(y, x)`, the signed angle in radians from the positive x-axis to `(x, y)`, in `[−π, π]`. The signs of both coordinates determine the quadrant. Overload (2) computes one angle for each pair `(x[i], y[i])`.

**Notes** A point at the origin has no defined direction.

[Example · Angles in two quadrants](#angles-in-two-quadrants)

### radians

```cpp
template <c_FloatingPoint T>
constexpr T radians(T degrees) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> radians(const Vec<L, T, Q>& v) noexcept;  // (2)
```

`degrees * (π / 180)`, with π rounded to `T` from a `long double` literal. The result can span multiple turns.

### degrees

```cpp
template <c_FloatingPoint T>
constexpr T degrees(T radians) noexcept;  // (1)

template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> degrees(const Vec<L, T, Q>& v) noexcept;  // (2)
```

`radians * (180 / π)`, with π rounded to `T` from a `long double` literal. The result is not reduced modulo 360. Converting to radians and back can introduce rounding error.

## Examples

### Component-wise powers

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

**Possible output**

```text
(3.0, 4.0)
```

### Angles in two quadrants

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

**Possible output**

```text
45.0 135.0
0.707 0.707
```

## See also

[Common mathematical functions](common.md) · [Vector geometry](geometry.md)
