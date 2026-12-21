# Vector geometry

[API index](../API.md) · [简体中文](geometry.zh-CN.md)

Exported by module `m3.math`. After `import m3;`, these functions are available in namespace `m3`. The declarations omit `[[nodiscard]]`.

| Function | Description |
| --- | --- |
| [`dot`](#dot) | Dot product |
| [`cross`](#cross) | Three-dimensional cross product |
| [`length`](#length) | Euclidean norm |
| [`distance`](#distance) | Euclidean distance between points |
| [`normalize`](#normalize) | Unit vector in the same direction |
| [`reflect`](#reflect) | Reflection at a surface |
| [`refract`](#refract) | Refraction or total internal reflection |

Vector arguments in a call share their dimension `L` (`1 ≤ L ≤ 4`), element type `T` and qualifier `Q`. `cross` is restricted to three dimensions. The work is linear in `L` and the storage is fixed at compile time.

`c_Arithmetic` accepts unqualified arithmetic types, including `bool`. Use a signed or floating-point type for vectors that need negative components. `c_FloatingPoint` requires floating-point elements. The geometric interpretations below assume finite inputs and representable results. Unless stated otherwise, intermediate floating-point values must also fit their type.

## dot

```cpp
template <int L, c_Arithmetic T, Qualifier Q>
constexpr T dot(const Vec<L, T, Q>& a, const Vec<L, T, Q>& b) noexcept;
```

**Return value** The sum of `a[i] * b[i]` over all components, as a scalar of type `T`. With `bool` elements the result indicates whether any position is `true` in both arguments.

**Integer range** For signed integers, the exact final sum must fit `T`. The products and partial sums may exceed that range and cancel. Integer arithmetic uses unsigned intermediates and converts the sum back to `T`.

## cross

```cpp
template <c_Arithmetic T, Qualifier Q>
constexpr Vec<3, T, Q> cross(const Vec<3, T, Q>& a,
                             const Vec<3, T, Q>& b) noexcept;
```

**Return value** The right-handed cross product `a × b`. Its x component is `a[1] * b[2] - a[2] * b[1]`. Cyclically permute indices `0 → 1 → 2 → 0` for the y and z components. Reversing the arguments reverses the orientation.

**Precision** For signed integers, each exact final component must fit `T`. For floating-point inputs, a pair of products that compare equal in `T` yields a zero component. Equal inputs give zero when the products fit. For nearly parallel vectors, small differences can round to zero.

### Example with an oriented face

```cpp
import std;
import m3;

int main() {
  constexpr m3::ivec3 u{2, 0, 0}, v{0, 3, 0};
  constexpr auto normal = m3::cross(u, v);
  std::println("{}", normal);
}
```

Possible output

```text
[0, 0, 6]
```

## length

```cpp
template <int L, c_Arithmetic T, Qualifier Q>
constexpr auto length(const Vec<L, T, Q>& v) noexcept
    -> decltype(std::sqrt(dot(v, v)));
```

**Return value** The square root of the sum of the squared components of `v`. The return type is `T` for floating-point elements and `double` for integer elements. A zero vector has length zero.

**Precision** Integer components are converted to `double` before squaring. For finite floating-point inputs, `length` and [`normalize`](#normalize) use the unscaled sum of squares when it is normal. Otherwise they generally scale by the largest absolute component.

For floating-point vectors with two to four components, `length` scales by a power of two when any absolute component reaches half the largest finite value. It checks for overflow before restoring the scale so that rounding the component ratios does not turn a representable length into infinity. The final length still has to fit `T`. For a single floating-point component, the scaled path returns its absolute value directly.

During constant evaluation the implementation checks for overflow before each square and addition. Near the upper limit it can choose scaling conservatively. This choice and floating-point contraction at run time can change the last bits of `length`, [`distance`](#distance) and `normalize`.

## distance

```cpp
template <int L, c_Arithmetic T, Qualifier Q>
constexpr auto distance(const Vec<L, T, Q>& a, const Vec<L, T, Q>& b) noexcept
    -> decltype(length(a - b));
```

**Return value** The Euclidean distance between points `a` and `b`, with the same result type as [`length(a)`](#length).

For floating-point coordinates the function evaluates `length(a - b)`. For integer coordinates it finds each absolute difference before conversion to `double`. This preserves a difference of one between adjacent large integers. For `bool` coordinates the distance is the square root of the number of differing positions.

## normalize

```cpp
template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> normalize(const Vec<L, T, Q>& v) noexcept;
```

**Return value** A unit vector in the direction of `v`, up to rounding. A zero vector yields a zero vector. The input is unchanged.

**Notes** For finite nonzero inputs, the implementation can normalize a scaled copy even when the original length is too large for `T`. Preserving subnormal input components requires gradual underflow. Non-finite components are outside the supported domain.

### Example with a displacement

```cpp
import std;
import m3;

int main() {
  const m3::vec2 a{1.f, 1.f}, b{4.f, 5.f};
  const auto u = m3::normalize(b - a);
  std::println("{:.1f} {:.1f}", m3::distance(a, b), m3::length(u));
  std::println("({:.1f}, {:.1f})", u[0], u[1]);
}
```

Possible output

```text
5.0 1.0
(0.6, 0.8)
```

## reflect

```cpp
template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> reflect(const Vec<L, T, Q>& I,
                               const Vec<L, T, Q>& N) noexcept;
```

**Parameters** `I` points toward the surface. `N` is a unit normal to it. Changing the sign of `N` leaves the reflection unchanged. The caller supplies the normalized normal.

**Return value** `I - 2 * dot(N, I) * N`. For floating-point vectors the implementation subtracts the normal projection twice. This avoids overflow from doubling a large projection, at the cost of an extra rounding step. For signed integers the dot product and final components must fit `T`. `bool` accepts only `false` and `true`, so conversion of the factor `2` to `bool` loses its magnitude. Use floating-point components for physical directions.

## refract

```cpp
template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> refract(const Vec<L, T, Q>& I,
                               const Vec<L, T, Q>& N, T eta) noexcept;
```

**Parameters**

| Argument | Meaning |
| --- | --- |
| `I` | Unit incident direction pointing toward the interface |
| `N` | Unit normal pointing into the incident medium, with `dot(N, I) <= 0` |
| `eta` | Positive, finite ratio of incident to transmitted refractive index |

**Return value** Let `d = dot(N, I)` and `k = 1 - eta² (1 - d²)`.

- At normal incidence (`I == -N`), the function returns `I` directly, even if rounding would give a dot product slightly different from `-1`.
- If `eta == 1`, the incoming direction is preserved for the orientation above.
- If `k < 0`, total internal reflection yields a zero vector. Use [`reflect`](#reflect) to obtain the reflected direction.
- Otherwise the transmitted direction is `eta * (I - d * N) - sqrt(k) * N`. At `k == 0` it is tangent to the interface.

**Precision** Ordinary `float` inputs use component precision. When the ratio exceeds one and `k` is near zero, or when `eta ≥ 4`, the calculation can use `double` to resolve the direction and the total-reflection decision. In this fallback, when `(1 - d) * (1 + d) <= 0`, the calculation uses `k = 1 - ‖eta * (I - d*N)‖²` to retain a small tangential component. Near the critical angle, rounding can affect the sign of `k`. The function does not normalize either input.

### Example of total internal reflection

```cpp
import std;
import m3;

int main() {
  const m3::vec2 incident{0.8f, -0.6f}, normal{0.f, 1.f};
  const auto t = m3::refract(incident, normal, 1.5f);
  const auto r = m3::reflect(incident, normal);
  std::println("({:.1f}, {:.1f})", t[0], t[1]);
  std::println("({:.1f}, {:.1f})", r[0], r[1]);
}
```

Possible output

```text
(0.0, 0.0)
(0.8, 0.6)
```
