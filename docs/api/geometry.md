# Vector geometry

[API index](../API.md) · [简体中文](geometry.zh-CN.md)

Vector geometry functions compute products, distances, directions, reflection and refraction.

## Contents

1. [Functions](#functions)
   1. [Dot and cross products](#dot-and-cross-products)
   2. [Length and direction](#length-and-direction)
   3. [Reflection and refraction](#reflection-and-refraction)
2. [Overloads and domains](#overloads-and-domains)
3. [Synopsis](#synopsis)
4. [Examples](#examples)
5. [See also](#see-also)

## Functions

Exported by module `m3.math` · Namespace `m3`

### Dot and cross products

| Name | Description |
| --- | --- |
| [`dot`](#dot) | Dot product |
| [`cross`](#cross) | Three-dimensional cross product |

### Length and direction

| Name | Description |
| --- | --- |
| [`length`](#length) | Euclidean norm |
| [`distance`](#distance) | Euclidean distance between points |
| [`normalize`](#normalize) | Unit vector in the same direction |

### Reflection and refraction

| Name | Description |
| --- | --- |
| [`reflect`](#reflect) | Reflection at a surface |
| [`refract`](#refract) | Refraction or total internal reflection |

## Overloads and domains

Vector arguments in a call share their dimension `L` (`1 ≤ L ≤ 4`), element type `T` and qualifier `Q`. `cross` is restricted to three dimensions. The work is linear in `L` and the storage is fixed at compile time.

`c_Arithmetic` accepts unqualified arithmetic types, including `bool`. Use a signed or floating-point type for vectors that need negative components. `c_FloatingPoint` requires floating-point elements. The geometric interpretations below assume finite inputs and representable results. Unless stated otherwise, intermediate floating-point values must also fit their type.

## Synopsis

The declarations omit `[[nodiscard]]`.

### dot

```cpp
template <int L, c_Arithmetic T, Qualifier Q>
constexpr T dot(const Vec<L, T, Q>& a, const Vec<L, T, Q>& b) noexcept;
```

The sum of `a[i] * b[i]` over all components, as a scalar of type `T`. With `bool` elements the result indicates whether any position is `true` in both arguments.

**Notes** For integers other than `bool`, the result follows the [integer arithmetic rules](../API.md#numerical-domains). Products and partial sums may exceed the range of `T` and cancel. For example, if `M` is the largest `int`, the dot product of `(M, 2, M)` and `(1, 1, -1)` is `2`.

### cross

```cpp
template <c_Arithmetic T, Qualifier Q>
constexpr Vec<3, T, Q> cross(const Vec<3, T, Q>& a,
                             const Vec<3, T, Q>& b) noexcept;
```

The right-handed cross product `a × b`. Its x component is `a[1] * b[2] - a[2] * b[1]`. Cyclically permute indices `0 → 1 → 2 → 0` for the y and z components. Reversing the arguments reverses the orientation.

**Notes** Each non-Boolean integer component follows the same rule as [`dot`](#dot). For floating-point inputs, a pair of products that compare equal in `T` yields a zero component. Equal inputs give zero when the products fit. For nearly parallel vectors, small differences can round to zero.

[Example · Face orientation](#face-orientation)

### length

```cpp
template <int L, c_Arithmetic T, Qualifier Q>
constexpr auto length(const Vec<L, T, Q>& v) noexcept
    -> decltype(std::sqrt(dot(v, v)));
```

The square root of the sum of the squared components of `v`. The return type is `T` for floating-point elements and `double` for integer elements. A zero vector has length zero.

**Notes** Integer components are converted to `double` before squaring. A floating-point vector can have a finite, nonzero length even when a component square overflows or underflows. The final length must fit in `T`.

Rounding can change the last bits of `length`, [`distance`](#distance) and [`normalize`](#normalize) between constant evaluation and run time.

### distance

```cpp
template <int L, c_Arithmetic T, Qualifier Q>
constexpr auto distance(const Vec<L, T, Q>& a, const Vec<L, T, Q>& b) noexcept
    -> decltype(length(a - b));
```

The Euclidean distance between points `a` and `b`, with the same result type as [`length(a)`](#length).

**Notes** For floating-point coordinates the function evaluates `length(a - b)`. For integer coordinates it finds each absolute difference before conversion to `double`. This preserves a difference of one between adjacent large integers. For `bool` coordinates the distance is the square root of the number of differing positions.

### normalize

```cpp
template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> normalize(const Vec<L, T, Q>& v) noexcept;
```

A unit vector in the direction of `v`, up to rounding. A zero vector yields a zero vector. If any component is NaN or infinite, all components of the result are NaN. The input is unchanged.

**Notes** A finite nonzero vector can be normalized even when its length exceeds the range of `T`. Preserving subnormal inputs requires [gradual underflow](../API.md#numerical-domains).

[Example · Direction of displacement](#direction-of-displacement)

### reflect

```cpp
template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> reflect(const Vec<L, T, Q>& I,
                               const Vec<L, T, Q>& N) noexcept;
```

| Parameter | Description |
| --- | --- |
| `I` | Incident vector pointing toward the surface. |
| `N` | Unit surface normal. Reversing it leaves the reflected direction unchanged. |

**Return value** The reflected vector `I - 2 * dot(N, I) * N`.

**Notes** Floating-point rounding can differ from direct evaluation of the formula. Integer components other than `bool` follow the [integer arithmetic rules](../API.md#numerical-domains). Use floating-point components for directions because `bool` cannot represent the factor `2`.

### refract

```cpp
template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> refract(const Vec<L, T, Q>& I,
                               const Vec<L, T, Q>& N, T eta) noexcept;
```

| Parameter | Description |
| --- | --- |
| `I` | Unit incident direction pointing toward the interface |
| `N` | Unit normal pointing into the incident medium, with `dot(N, I) <= 0` |
| `eta` | Positive, finite ratio of incident to transmitted refractive index |

**Return value** Let `d = dot(N, I)` and `k = 1 - eta² (1 - d²)`.

- At normal incidence (`I == -N`), the function returns `I` directly, even if rounding would give a dot product slightly different from `-1`.
- If `eta == 1`, the incoming direction is preserved for the orientation above.
- If `k < 0`, total internal reflection yields a zero vector. Use [`reflect`](#reflect) to obtain the reflected direction.
- Otherwise the transmitted direction is `eta * (I - d * N) - sqrt(k) * N`. At `k == 0` it is tangent to the interface.

**Notes** The function does not normalize its inputs. Near the critical angle, rounding can change the sign of `k` and affect the test for total internal reflection.

[Example · Total internal reflection](#total-internal-reflection)

## Examples

### Face orientation

```cpp
import std;
import m3;

int main()
{
  constexpr m3::ivec3 u{2, 0, 0}, v{0, 3, 0};
  constexpr auto normal = m3::cross(u, v);
  std::println("{}", normal);
}
```

**Possible output**

```text
[0, 0, 6]
```

### Direction of displacement

```cpp
import std;
import m3;

int main()
{
  const m3::vec2 a{1.f, 1.f}, b{4.f, 5.f};
  const auto u = m3::normalize(b - a);
  std::println("{:.1f} {:.1f}", m3::distance(a, b), m3::length(u));
  std::println("({:.1f}, {:.1f})", u[0], u[1]);
}
```

**Possible output**

```text
5.0 1.0
(0.6, 0.8)
```

### Total internal reflection

```cpp
import std;
import m3;

int main()
{
  const m3::vec2 incident{0.8f, -0.6f}, normal{0.f, 1.f};
  const auto t = m3::refract(incident, normal, 1.5f);
  const auto r = m3::reflect(incident, normal);
  std::println("({:.1f}, {:.1f})", t[0], t[1]);
  std::println("({:.1f}, {:.1f})", r[0], r[1]);
}
```

**Possible output**

```text
(0.0, 0.0)
(0.8, 0.6)
```

## See also

[Vectors](vector.md) · [Quaternions and rotations](rotation.md)
