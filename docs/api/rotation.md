# Quaternions, rotations and homogeneous transforms

[API index](../API.md) · [简体中文](rotation.zh-CN.md)

Quaternions use `(x, y, z, w)` coefficient order. Unit quaternions represent rotations in three dimensions.

## Contents

1. [Types](#types)
2. [Functions](#functions)
   1. [Member functions](#member-functions)
   2. [Non-member functions](#non-member-functions)
   3. [Rotations](#rotations)
   4. [Homogeneous transforms](#homogeneous-transforms)
3. [Helper classes](#helper-classes)
4. [Rotation conventions](#rotation-conventions)
5. [Synopsis](#synopsis)
6. [Error types](#error-types)
7. [Examples](#examples)
8. [See also](#see-also)

## Types

Exported by module `m3.quaternion` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`Quat`](#quat) [`quat`](#quat) | Quaternion class template and its single-precision alias |

## Functions

Exported by module `m3.quaternion` · Namespace `m3`

### Member functions

| Name | Description |
| --- | --- |
| [`Quat::Quat`](#quatquat) | Constructs the identity quaternion |
| [`Quat::from_xyzw`](#from_xyzw) | Constructs from raw coefficients |
| [`Quat::to_xyzw`](#to_xyzw) | Copies the coefficients into an array |
| [`Quat::x, y, z, w`](#x-y-z-w) | Reads individual coefficients |

### Non-member functions

| Name | Description |
| --- | --- |
| [`operator*`](#operator) | Hamilton product and rotation composition |
| [`conjugate`](#conjugate) | Quaternion conjugate |

### Rotations

Exported by module `m3.math` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`try_normalize`](#try_normalize) | Checks and normalizes a quaternion |
| [`try_quat_from_axis_angle`](#try_quat_from_axis_angle) | Constructs a unit quaternion from an axis and an angle |
| [`rotate`](#rotate) | Rotates a three-dimensional vector |
| [`to_mat3`](#to_mat3) | Converts a rotation to a 3×3 matrix |
| [`to_mat4`](#to_mat4) | Embeds a rotation in a 4×4 matrix |

### Homogeneous transforms

Exported by module `m3.math` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`transform_point`](#transform_point) | Transforms a point and divides by the homogeneous coordinate when nonzero |
| [`transform_direction`](#transform_direction) | Transforms a direction without translation |

## Helper classes

Available through `m3.quaternion` · Namespace `std`

| Name | Description |
| --- | --- |
| [`std::formatter`](#stdformatter) | Formats raw quaternion coefficients with the prefix `xyzw` |

## Rotation conventions

M3Lib uses right-handed active rotations and column vectors. A positive quarter-turn about +Z sends +X to +Y. Angles are in radians. Quaternion coefficients are ordered `(x, y, z, w)`, with the scalar part last. A unit quaternion and its coefficient-wise negative represent the same rotation.

All operands of a function share the floating-point element type `T` and qualifier `Q`. Use finite inputs and keep intermediate products, sums and results within range. The two `try_` functions return a `std::expected` and check their inputs. `rotate`, `to_mat3` and `to_mat4` require a finite unit quaternion up to rounding.

## Synopsis

The declarations omit `[[nodiscard]]` and the class alignment specifier.

### Quat

```cpp
template <c_FloatingPoint T, Qualifier Q = Qualifier::aligned_none>
requires c_Arithmetic<T>
class Quat;

using quat = Quat<float>;
```

`Quat<T, Q>` stores four coefficients of unqualified floating-point type `T`. `Q` selects the [alignment policy](types.md#qualifier). Use [`from_xyzw`](#from_xyzw) and [`to_xyzw`](#to_xyzw) to exchange coefficients in a specified order.

#### Template parameters

| Parameter | Description |
| --- | --- |
| `T` | A cv-unqualified floating-point type. |
| `Q` | [Quaternion alignment](types.md#qualifier) |

### Member types

| Member | Meaning |
| --- | --- |
| `value_type` | `T` |
| `qualifier_type` | `Qualifier` |

### Quat::Quat

```cpp
constexpr Quat() noexcept;
```

Constructs the identity quaternion `(0, 0, 0, 1)`, representing no rotation.

### from_xyzw

```cpp
static constexpr Quat from_xyzw(T x, T y, T z, T w) noexcept;
```

| Parameter | Description |
| --- | --- |
| `x`, `y`, `z` | Coefficients of the vector part. |
| `w` | Scalar part. |

**Return value** A quaternion with vector part `(x, y, z)` and scalar part `w`. This static member copies the coefficients without validating or normalizing them. Use [`try_normalize`](#try_normalize) before treating an arbitrary input as a rotation.

### to_xyzw

```cpp
constexpr std::array<T, 4> to_xyzw() const noexcept;
```

**Return value** An independent `std::array<T, 4>` containing `(x, y, z, w)` in that order. Use `import std;` alongside `import m3.quaternion;` or `import m3;` for structured bindings of the array. Indexed access works with the M3Lib module alone.

### x, y, z, w

```cpp
constexpr T x() const noexcept;
constexpr T y() const noexcept;
constexpr T z() const noexcept;
constexpr T w() const noexcept;
```

**Return value** The named coefficient by value. The first three accessors read the vector part. `w()` reads the scalar part.

[Example · Coefficient order](#coefficient-order)

### operator*

```cpp
template <c_FloatingPoint T, Qualifier Q>
constexpr Quat<T, Q> operator*(const Quat<T, Q>& a,
                               const Quat<T, Q>& b) noexcept;
```

| Parameter | Description |
| --- | --- |
| `a`, `b` | Left and right quaternion operands. When composing rotations, `b` acts first. |

**Return value** The Hamilton product `a * b`. If `a = (u, s)` and `b = (v, t)` with vector parts `u`, `v` and scalar parts `s`, `t`, the vector part of the product is `s * v + t * u + cross(u, v)`. Its scalar part is `s * t - dot(u, v)`.

**Notes** For unit quaternions the right operand acts first. `rotate(a * b, p)` agrees with `rotate(a, rotate(b, p))` up to rounding. The product retains its computed coefficients. Repeated compositions can accumulate drift, which [`try_normalize`](#try_normalize) can correct.

### conjugate

```cpp
template <c_FloatingPoint T, Qualifier Q>
constexpr Quat<T, Q> conjugate(const Quat<T, Q>& q) noexcept;
```

| Parameter | Description |
| --- | --- |
| `q` | Quaternion to conjugate. |

**Return value** `(-x, -y, -z, w)` for `q = (x, y, z, w)`. For a unit quaternion this represents the inverse rotation. For a general quaternion `q * conjugate(q)` has zero vector part and scalar part equal to the squared norm in exact arithmetic.

### try_normalize

```cpp
template <c_FloatingPoint T, Qualifier Q>
constexpr std::expected<Quat<T, Q>, RotationError>
try_normalize(const Quat<T, Q>& q) noexcept;
```

| Parameter | Description |
| --- | --- |
| `q` | Quaternion to normalize. |

**Return value** A unit quaternion proportional to `q`. The input is unchanged.

**Error handling** Returns `zero_norm` or `non_finite_input` from [`RotationError`](../API.md#rotationerror).

**Notes** Both checked operations accept very large finite coefficients and, with gradual underflow, nonzero subnormal inputs.

### try_quat_from_axis_angle

```cpp
template <c_FloatingPoint T, Qualifier Q>
constexpr std::expected<Quat<T, Q>, RotationError>
try_quat_from_axis_angle(const Vec<3, T, Q>& axis, T radians) noexcept;
```

| Parameter | Description |
| --- | --- |
| `axis` | Finite, nonzero axis. The function normalizes it. The axis must be nonzero even for a zero angle. |
| `radians` | Finite signed angle in radians. Use [`m3::radians`](transcendental.md#radians) to convert degrees. |

**Return value** For a normalized axis `u` and half-angle `h = radians / 2`, the rotation has vector part `u * sin(h)` and scalar part `cos(h)`.

**Error handling** Returns `zero_axis` or `non_finite_input` from [`RotationError`](../API.md#rotationerror). A non-finite angle takes precedence over a zero axis.

**Notes** The function checks the axis and angle for validity. For very large angles, accuracy depends on the standard library's sine and cosine of the half-angle. The function does not independently verify the angular error.

### rotate

```cpp
template <c_FloatingPoint T, Qualifier Q>
constexpr Vec<3, T, Q> rotate(const Quat<T, Q>& q,
                              const Vec<3, T, Q>& v) noexcept;
```

| Parameter | Description |
| --- | --- |
| `q` | Unit quaternion representing the rotation. |
| `v` | Vector to rotate. |

**Return value** The vector `v` after applying the rotation represented by the unit quaternion `q`. For vector part `u` and scalar part `s`, the result is mathematically `v + 2 * (s * cross(u, v) + cross(u, cross(u, v)))`.

[Example · Rotation order](#rotation-order)

### to_mat3

```cpp
template <c_FloatingPoint T, Qualifier Q>
constexpr Mat3<T, Q> to_mat3(const Quat<T, Q>& q) noexcept;
```

| Parameter | Description |
| --- | --- |
| `q` | Unit quaternion representing the rotation. |

**Return value** A 3×3 matrix whose columns are the rotated positive coordinate axes. For a unit quaternion `q`, `to_mat3(q) * v` agrees with [`rotate(q, v)`](#rotate) up to rounding.

### to_mat4

```cpp
template <c_FloatingPoint T, Qualifier Q>
constexpr Mat4<T, Q> to_mat4(const Quat<T, Q>& q) noexcept;
```

| Parameter | Description |
| --- | --- |
| `q` | Unit quaternion representing the rotation. |

**Return value** A 4×4 homogeneous matrix with [`to_mat3(q)`](#to_mat3) in its upper-left block. The last row and last column are both `(0, 0, 0, 1)`. Translation is zero.

### transform_point

```cpp
template <c_FloatingPoint T, Qualifier Q>
constexpr Vec<3, T, Q> transform_point(const Mat<4, 4, T, Q>& m,
                                       const Vec<3, T, Q>& p) noexcept;
```

| Parameter | Description |
| --- | --- |
| `m` | 4×4 transformation matrix. |
| `p` | Three-dimensional point. |

**Return value** Let `(x, y, z, w) = m * (p.x, p.y, p.z, 1)` in homogeneous coordinates. When `w != 0` the function returns `(x/w, y/w, z/w)`. If `w == 0`, it returns `(x, y, z)` unchanged. The comparison with zero is exact.

**Notes** When `w == 0`, scaling the entire matrix also scales the returned components. The matrix product is formed in `T` before division. A common scale can overflow the product even when the projected coordinates would fit.

When the product has a non-finite component and `w != 0`, the function may retry at run time in a wider floating-point type. Recovery of a finite result depends on the platform and the input range.

To detect points at infinity or to check a small `w`, multiply a four-component column vector directly and inspect its fourth component.

### transform_direction

```cpp
template <c_FloatingPoint T, Qualifier Q>
constexpr Vec<3, T, Q> transform_direction(const Mat<4, 4, T, Q>& m,
                                           const Vec<3, T, Q>& d) noexcept;
```

| Parameter | Description |
| --- | --- |
| `m` | 4×4 transformation matrix. |
| `d` | Three-dimensional direction vector. |

**Return value** The first three components of `m * (d.x, d.y, d.z, 0)` in homogeneous coordinates. The translation column has no effect. The result is neither divided by the resulting `w` nor normalized. Scaling in `m` can change its length.

[Example · Translation along the x-axis](#translation-along-the-x-axis)

### std::formatter

If `std::formattable<T, char>` holds, `std::formatter<Quat<T, Q>, char>` inherits from `std::range_formatter<T, char>`. It prints the raw coefficients in [`to_xyzw()`](#to_xyzw) order without normalizing the quaternion. The second colon introduces the format for each coefficient.

| Format string | Effect |
| --- | --- |
| `"{}"` | Prints the coefficients with the prefix `xyzw`, as in `xyzw[0, 0, 0, 1]` for the identity quaternion. |
| `"{:n}"` | Omits the prefix and brackets, leaving `0, 0, 0, 1`. |
| `"{::.2f}"` | Prints each coefficient with two digits after the decimal point. |

**Error handling** An invalid specification such as `"{:.2f}"` fails compile-time format checking. At run time, the standard library throws [`std::format_error`](../API.md#error-handling) for an invalid format string.

[Example · Coefficient order](#coefficient-order)

## Error types

Exported by module `m3.math` · Namespace `m3`

### RotationError

```cpp
enum class RotationError
{
  zero_axis,
  zero_norm,
  non_finite_input
};
```

[Error meanings, common causes and suggested actions](../API.md#rotationerror)

## Examples

### Coefficient order

```cpp
import std;
import m3.quaternion;

int main()
{
  constexpr auto q = m3::quat::from_xyzw(1.f, 2.f, 3.f, 4.f);
  const auto [x, y, z, w] = q.to_xyzw();
  std::println("{} {} {} {}", x, y, z, w);
  std::println("{::.2f}", q);
}
```

**Possible output**

```text
1 2 3 4
xyzw[1.00, 2.00, 3.00, 4.00]
```

### Rotation order

Starting at +Y, a quarter-turn about X followed by one about Y gives +X. Reversing the order gives +Z. The example prints the corresponding components.

```cpp
import std;
import m3;

int main()
{
  const float angle = m3::radians(90.f);
  const auto x = m3::try_quat_from_axis_angle(m3::vec3{1.f, 0.f, 0.f}, angle);
  const auto y = m3::try_quat_from_axis_angle(m3::vec3{0.f, 1.f, 0.f}, angle);
  if (!x || !y)
    return 1;
  const m3::vec3 v{0.f, 1.f, 0.f};
  const auto a = m3::rotate(*y * *x, v);
  const auto b = m3::rotate(*x * *y, v);
  std::println("{:.1f} {:.1f}", a.x(), b.z());
}
```

**Possible output**

```text
1.0 1.0
```

### Translation along the x-axis

```cpp
import std;
import m3;

int main()
{
  m3::Mat4<float> m{1.f};
  m(3, 0) = 5.f;
  const m3::vec3 v{2.f, 0.f, 0.f};
  const auto p = m3::transform_point(m, v);
  const auto d = m3::transform_direction(m, v);
  std::println("{} {}", p.x(), d.x());
}
```

**Possible output**

```text
7 2
```

## See also

[Vectors](vector.md) · [Square matrices and inversion](matrix.md) · [Vector geometry](geometry.md)
