# Quaternions, rotations and homogeneous transforms

[API index](../API.md) · [简体中文](rotation.zh-CN.md)

Module `m3.quaternion` exports `Quat`, `quat`, `operator*` and `conjugate`. Module `m3.math` exports the remaining operations and `RotationError`. Use `import m3;` for both. The declarations omit `[[nodiscard]]` and the class alignment specifier.

| Name | Description |
| --- | --- |
| [`Quat, quat`](#quat) | Quaternion class template and its `float` alias |
| [`Quat::from_xyzw`](#from_xyzw) | Constructs from raw coefficients |
| [`Quat::to_xyzw`](#to_xyzw) | Copies the coefficients into an array |
| [`Quat::x, y, z, w`](#components) | Reads individual coefficients |
| [`operator*`](#product) | Hamilton product and rotation composition |
| [`conjugate`](#conjugate) | Quaternion conjugate |
| [`RotationError`](#rotationerror) | Failures reported by checked operations |
| [`try_normalize`](#try_normalize) | Checks and normalizes a quaternion |
| [`try_quat_from_axis_angle`](#try_quat_from_axis_angle) | Constructs a unit quaternion from an axis and an angle |
| [`rotate`](#rotate) | Rotates a three-dimensional vector |
| [`to_mat3`](#to_mat3) | Converts a rotation to a 3×3 matrix |
| [`to_mat4`](#to_mat4) | Embeds a rotation in a 4×4 matrix |
| [`transform_point`](#transform_point) | Transforms a point and performs perspective division |
| [`transform_direction`](#transform_direction) | Transforms a direction without translation |

M3Lib uses right-handed active rotations and column vectors. A positive quarter-turn about +Z sends +X to +Y. Angles are in radians. Quaternion coefficients are ordered `(x, y, z, w)`, with the scalar part last. A unit quaternion and its coefficient-wise negative represent the same rotation.

All operands of a function share the floating-point element type `T` and qualifier `Q`. Use finite inputs and keep intermediate products, sums and results within range. The two `try_` functions return a `std::expected` and check their inputs. `rotate`, `to_mat3` and `to_mat4` require a finite unit quaternion up to rounding.

## Quat

```cpp
template <c_FloatingPoint T, Qualifier Q = Qualifier::aligned_none>
  requires c_Arithmetic<T>
class Quat;

using quat = Quat<float>;
```

`Quat<T, Q>` stores four coefficients of unqualified floating-point type `T`. `Q` selects the [alignment policy](types.md#qualifier). Use [`from_xyzw`](#from_xyzw) and [`to_xyzw`](#to_xyzw) to exchange coefficients in a specified order.

**Member types and constructor**

| Member | Meaning |
| --- | --- |
| `value_type` | `T` |
| `qualifier_type` | `Qualifier` |
| `constexpr Quat() noexcept` | Initializes `(0, 0, 0, 1)`, the identity rotation |

## from_xyzw

```cpp
static constexpr Quat from_xyzw(T x, T y, T z, T w) noexcept;
```

**Return value** A quaternion with vector part `(x, y, z)` and scalar part `w`. This static member copies the coefficients without validating or normalizing them. Use [`try_normalize`](#try_normalize) before treating an arbitrary input as a rotation.

## to_xyzw

```cpp
constexpr std::array<T, 4> to_xyzw() const noexcept;
```

**Return value** An independent `std::array<T, 4>` containing `(x, y, z, w)` in that order. Use `import std;` alongside `import m3;` for structured bindings of the array. Indexed access also works with `import m3;` alone.

## components

```cpp
constexpr T x() const noexcept;
constexpr T y() const noexcept;
constexpr T z() const noexcept;
constexpr T w() const noexcept;
```

**Return value** The named coefficient by value. The first three accessors read the vector part. `w()` reads the scalar part.

### Example of coefficient order

```cpp
import std;
import m3;

int main() {
  constexpr auto q = m3::quat::from_xyzw(1.f, 2.f, 3.f, 4.f);
  const auto [x, y, z, w] = q.to_xyzw();
  std::println("{} {} {} {}", x, y, z, w);
}
```

Possible output

```text
1 2 3 4
```

## product

```cpp
template <c_FloatingPoint T, Qualifier Q>
constexpr Quat<T, Q> operator*(const Quat<T, Q>& a,
                               const Quat<T, Q>& b) noexcept;
```

**Return value** The Hamilton product `a * b`. If `a = (u, s)` and `b = (v, t)` with vector parts `u`, `v` and scalar parts `s`, `t`, the vector part of the product is `s * v + t * u + cross(u, v)`. Its scalar part is `s * t - dot(u, v)`.

**Order** For unit quaternions the right operand acts first. `rotate(a * b, p)` agrees with `rotate(a, rotate(b, p))` up to rounding. The product retains its computed coefficients. Repeated compositions can accumulate drift, which [`try_normalize`](#try_normalize) can correct.

## conjugate

```cpp
template <c_FloatingPoint T, Qualifier Q>
constexpr Quat<T, Q> conjugate(const Quat<T, Q>& q) noexcept;
```

**Return value** `(-x, -y, -z, w)` for `q = (x, y, z, w)`. For a unit quaternion this represents the inverse rotation. For a general quaternion `q * conjugate(q)` has zero vector part and scalar part equal to the squared norm in exact arithmetic.

## RotationError

```cpp
enum class RotationError { zero_axis, zero_norm, non_finite_input };
```

| Enumerator | Condition |
| --- | --- |
| `zero_axis` | The three axis components are all zero, even if the angle is zero |
| `zero_norm` | All four quaternion coefficients are zero |
| `non_finite_input` | The angle, an axis component or a quaternion coefficient is infinite or NaN |

An invalid angle is checked before the axis. For example, a non-finite angle with a zero axis gives `non_finite_input`.

## try_normalize

```cpp
template <c_FloatingPoint T, Qualifier Q>
constexpr std::expected<Quat<T, Q>, RotationError>
try_normalize(const Quat<T, Q>& q) noexcept;
```

**Return value** A unit quaternion proportional to `q` on success. The input remains unchanged. Failure yields [`RotationError`](#rotationerror) with `zero_norm` or `non_finite_input`.

**Notes** Both checked operations scale the input by the largest absolute component before computing its norm. This handles very large finite coefficients and, with gradual underflow, nonzero subnormal inputs.

## try_quat_from_axis_angle

```cpp
template <c_FloatingPoint T, Qualifier Q>
constexpr std::expected<Quat<T, Q>, RotationError>
try_quat_from_axis_angle(const Vec<3, T, Q>& axis, T radians) noexcept;
```

**Parameters** `axis` is a finite nonzero axis. The function normalizes it. `radians` is a finite signed angle in radians. Use [`m3::radians`](transcendental.md#radians) for degree input.

**Return value** For a normalized axis `u` and half-angle `h = radians / 2`, the rotation has vector part `u * sin(h)` and scalar part `cos(h)`. Failure yields [`RotationError`](#rotationerror) with `zero_axis` or `non_finite_input`.

## rotate

```cpp
template <c_FloatingPoint T, Qualifier Q>
constexpr Vec<3, T, Q> rotate(const Quat<T, Q>& q,
                              const Vec<3, T, Q>& v) noexcept;
```

**Return value** The vector `v` after applying the rotation represented by the unit quaternion `q`. For vector part `u` and scalar part `s`, the result is mathematically `v + 2 * (s * cross(u, v) + cross(u, cross(u, v)))`.

### Example of rotation order

Starting at +Y, a quarter-turn about X followed by one about Y gives +X. Reversing the order gives +Z. The example prints the corresponding components.

```cpp
import std;
import m3;

int main() {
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

Possible output

```text
1.0 1.0
```

## to_mat3

```cpp
template <c_FloatingPoint T, Qualifier Q>
constexpr Mat3<T, Q> to_mat3(const Quat<T, Q>& q) noexcept;
```

**Return value** A 3×3 matrix whose columns are the rotated positive coordinate axes. For a unit quaternion `q`, `to_mat3(q) * v` agrees with [`rotate(q, v)`](#rotate) up to rounding.

## to_mat4

```cpp
template <c_FloatingPoint T, Qualifier Q>
constexpr Mat4<T, Q> to_mat4(const Quat<T, Q>& q) noexcept;
```

**Return value** A 4×4 homogeneous matrix with [`to_mat3(q)`](#to_mat3) in its upper-left block. The last row and last column are both `(0, 0, 0, 1)`. Translation is zero.

## transform_point

```cpp
template <c_FloatingPoint T, Qualifier Q>
constexpr Vec<3, T, Q> transform_point(const Mat<4, 4, T, Q>& m,
                                       const Vec<3, T, Q>& p) noexcept;
```

**Return value** Let `(x, y, z, w) = m * (p.x, p.y, p.z, 1)` in homogeneous coordinates. When `w != 0` the function returns `(x/w, y/w, z/w)`. If `w == 0`, it returns `(x, y, z)` unchanged. The comparison with zero is exact.

**Range and detection** The matrix product is formed in `T` before division. A common scale can overflow the product even when the projected coordinates would fit.

If the product has a non-finite component and `w != 0`, the implementation can retry at run time in `double` for `float` inputs or `long double` otherwise. The wider type must have enough exponent range for a sum of four products. Only finite projected coordinates within the range of `T` are accepted. This fallback depends on the platform and cannot recover every overflow.

To detect points at infinity or to check a small `w`, multiply a four-component column vector directly and inspect its fourth component.

## transform_direction

```cpp
template <c_FloatingPoint T, Qualifier Q>
constexpr Vec<3, T, Q> transform_direction(const Mat<4, 4, T, Q>& m,
                                           const Vec<3, T, Q>& d) noexcept;
```

**Return value** The first three components of `m * (d.x, d.y, d.z, 0)` in homogeneous coordinates. The translation column has no effect. The result is neither divided by the resulting `w` nor normalized. Scaling in `m` can change its length.

### Example of translation along the x-axis

```cpp
import std;
import m3;

int main() {
  m3::Mat4<float> m{1.f};
  m(3, 0) = 5.f;
  const m3::vec3 v{2.f, 0.f, 0.f};
  const auto p = m3::transform_point(m, v);
  const auto d = m3::transform_direction(m, v);
  std::println("{} {}", p.x(), d.x());
}
```

Possible output

```text
7 2
```
