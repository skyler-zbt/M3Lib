# Vectors

[API index](../API.md) · [简体中文](vector.zh-CN.md)

Vectors store one to four contiguous components and support named access and structured bindings.

## Contents

1. [Types](#types)
2. [Functions](#functions)
   1. [Member functions](#member-functions)
   2. [Non-member functions](#non-member-functions)
3. [Helper classes](#helper-classes)
4. [Synopsis](#synopsis)
5. [Example](#example)
6. [See also](#see-also)

## Types

Exported by module `m3.vector` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`Vec`](#vec) | Vector of one to four components (class template) |
| [`vec2`](#type-aliases) [`vec3`](#type-aliases) [`vec4`](#type-aliases) | Single-precision vectors |
| [`ivec2`](#type-aliases) [`ivec3`](#type-aliases) [`ivec4`](#type-aliases) | Integer vectors |

## Functions

Exported by module `m3.vector` · Namespace `m3`

### Member functions

| Name | Description |
| --- | --- |
| [`Vec::Vec`](#vecvec) | Constructs a vector |
| [`operator[]`](#element-access) | Accesses a component by index |
| [`x, y, z, w`](#element-access) [`r, g, b, a`](#element-access) [`s, t, p, q`](#element-access) | Accesses position, color or texture components by name |
| [`value_ptr`](#value_ptr) | Returns a pointer to the first component |

### Non-member functions

| Name | Description |
| --- | --- |
| [`get`](#get) | Accesses a component by compile-time index |
| [`operator+`](#operators) [`operator-`](#operators) [`operator*`](#operators) [`operator/`](#operators) | Performs component-wise arithmetic. Division excludes `bool`. |
| [`operator+=`](#operators) [`operator-=`](#operators) [`operator*=`](#operators) [`operator/=`](#operators) | Stores the result in the left operand |
| [`operator==`](#operators) [`operator!=`](#operators) | Compares two vectors for equality |

## Helper classes

Available through `m3.vector` · Namespace `std`

| Name | Description |
| --- | --- |
| [`std::tuple_size`](#stdtuple_size-stdtuple_element) [`std::tuple_element`](#stdtuple_size-stdtuple_element) | Enables structured bindings for vectors |
| [`std::formatter`](#stdformatter) | Formats a vector using standard range and component format specifications |

## Synopsis

`V` denotes `Vec<L, T, Q>`.

### Vec

```cpp
template <int L, c_Arithmetic T, Qualifier Q = Qualifier::aligned_none>
requires c_ValidVecDimension<L>
class Vec;
```

Owns `L` contiguous components indexed from zero.

#### Template parameters

| Parameter | Description |
| --- | --- |
| `L` | Number of components, either 1, 2, 3 or 4. |
| `T` | A cv-unqualified arithmetic type. |
| `Q` | [Vector alignment](types.md#qualifier) |

### Type aliases

| Name | Meaning |
| --- | --- |
| `vec2`, `vec3`, `vec4` | `Vec<2, float>`, `Vec<3, float>`, `Vec<4, float>` |
| `ivec2`, `ivec3`, `ivec4` | `Vec<2, int>`, `Vec<3, int>`, `Vec<4, int>` |

### Member types

| Member type | Definition |
| --- | --- |
| `value_type` | `T` |
| `qualifier_type` | `m3::Qualifier` |

### Member constants

| Name | Meaning |
| --- | --- |
| `static constexpr int dimension` | `L` |

### Vec::Vec

```cpp
Vec() = default;                                                // (1)
constexpr explicit Vec(T scalar) noexcept;                      // (2)
constexpr Vec(const T& x, const T& y) noexcept;                  // (3)
constexpr Vec(const T& x, const T& y, const T& z) noexcept;      // (4)
constexpr Vec(const T& x, const T& y, const T& z,
              const T& w) noexcept;                             // (5)
template <class P, class Size>
constexpr explicit Vec(P&& ptr, Size count) noexcept;           // (6)
template <std::size_t N>
constexpr explicit Vec(const T (&values)[N]) noexcept;          // (7)
template <class U, std::size_t N>
constexpr explicit Vec(std::span<U, N> values) noexcept;        // (8)
```

(1) Initializes all components to zero.

(2) Copies `scalar` into every component.

(3)–(5) copy the arguments in order. The argument count must equal `L`.

(6)–(8) copy up to `L` components in order and ignore extra elements. The source may be mutable or const.

| Parameter | Description |
| --- | --- |
| `scalar` | Initial value for every component. |
| `x`, `y`, `z`, `w` | Component values in order. |
| `ptr` | A pointer convertible to `const T*`, or `nullptr`. |
| `count` | Number of available elements, of integer type other than `bool`. |
| `values` | An array or span compatible with `const T[]` with static extent `N ≥ L`. |

**Preconditions** In (6), if `ptr` is non-null and `count > 0`, `ptr` must point to at least `count` readable elements in the same array.

**Effects** In (6), a null pointer or `count <= 0` gives a zero vector. A short input leaves trailing components zero. For example, `m3::vec3{p, 2}` copies `p[0]` and `p[1]` from a non-null `float*` and sets the last component to zero.

**Notes** A pointer requires an explicit element count. For a dynamic span `s`, pass `s.data(), s.size()`. Pass an array or fixed-extent span directly to (7) or (8). An unknown array bound or insufficient static extent is a compile-time error.

There is no conversion between vector dimensions or element types. For `bool`, scalar and component overloads reject direct pointer arguments. Use `ptr != nullptr` for a truth value or `ptr, count` to copy Boolean elements. These checks do not cover user-defined conversions.

### Element access

```cpp
constexpr decltype(auto) operator[](this auto&& self, std::size_t i) noexcept;
constexpr decltype(auto) x(this auto&& self) noexcept;  // likewise for the other names
```

| `i` | Position | Color | Texture | Requirement |
| --- | --- | --- | --- | --- |
| 0 | `x()` | `r()` | `s()` | `L ≥ 1` |
| 1 | `y()` | `g()` | `t()` | `L ≥ 2` |
| 2 | `z()` | `b()` | `p()` | `L ≥ 3` |
| 3 | `w()` | `a()` | `q()` | `L = 4` |

| Parameter | Description |
| --- | --- |
| `i` | Component index in `[0, L)`. |

**Return value** Names in the same row access the same component. An lvalue yields `T&` or `const T&`. An rvalue yields a copy of type `T`.

**Error handling** An out-of-range index calls `std::abort`. Accessing a missing named component is ill-formed.

### value_ptr

```cpp
constexpr T* value_ptr() & noexcept;
constexpr const T* value_ptr() const & noexcept;
```

**Return value** Returns a borrowed pointer to the first of `L` scalars. The vector must outlive the use of the pointer. Calling this member on a temporary is ill-formed.

### get

```cpp
template <std::size_t I> constexpr T& get(V& v) noexcept;              // (1)
template <std::size_t I> constexpr const T& get(const V& v) noexcept;  // (2)
template <std::size_t I> constexpr T&& get(V&& v) noexcept;            // (3)
template <std::size_t I> constexpr const T&& get(const V&& v) noexcept; // (4)
```

| Parameter | Description |
| --- | --- |
| `v` | Vector to access. |

**Return value** A reference to component `I`, with `I < L`. Overloads (3) and (4) borrow even from rvalues. Saving a reference to a component of a temporary through `get` can leave it dangling at the end of the full expression.

**Notes** For `m3::ivec3 v`, `v[1]`, `v.y()`, `v.g()`, `v.t()` and `m3::get<1>(v)` refer to the second component. With `auto& [x, y, z] = v;`, `y` also refers to that component. The expression `v.value_ptr()[1]` accesses the same component but bypasses the vector’s bounds check. Use `v[1]` for indexed access and `value_ptr()` when an interface needs a pointer.

### Operators

| Expression | Effect | Result |
| --- | --- | --- |
| `-v` | Negates each component | `V` |
| `v + u`, `v - u`, `v * u` | Component-wise arithmetic | `V` |
| `v + t`, `t + v`, `v - t`, `t - v`, `v * t`, `t * v` | Broadcast `t` of type `T` | `V` |
| `v / u`, `v / t` | [Component-wise division](division.md#division-operators) for `T` other than `bool` | `V` |
| `+=`, `-=`, `*=`, `/=` | Update `v` with a vector or scalar right operand. `/=` excludes `bool`. | `V&` |
| `v == u`, `v != u` | All components equal, or its negation | `bool` |

**Notes** For [non-Boolean integers](../API.md#numerical-domains), addition, subtraction, multiplication and negation wrap. `-v` equals `V{} - v` even when a component is the signed minimum. Use [`try_divide`](division.md#try_divide) to detect integer division errors and [`dot`](geometry.md#dot) for the inner product.

For Boolean vectors, converting each arithmetic result back to `bool` makes `+`, `-` and `*` behave like OR, XOR and AND respectively. Unary `-` leaves a Boolean component unchanged.

### std::tuple_size, std::tuple_element

`std::tuple_size_v<V>` is `L` and `std::tuple_element_t<I, V>` is `T`. Structured bindings use [`m3::get`](#get) to access the components. This also works for a [matrix column](matrix.md#exporting-a-matrix-in-column-major-order).

### std::formatter

If `std::formattable<T, char>` holds, `std::formatter<V, char>` inherits from `std::range_formatter<T, char>`. The first colon introduces the format for the whole vector. A second colon introduces the format for each component.

| Format string | Effect |
| --- | --- |
| `"{}"` | Lists components in order, as in `[1, 2, 3]`. A vector of `char` uses quoted debug output by default, as in `['a', 'b']`. |
| `"{:>20}"` | Right-aligns the whole vector in a field of minimum width 20. |
| `"{:n}"` | Omits the surrounding brackets. |
| `"{::.2f}"` | Prints each floating-point component with two digits after the decimal point. |
| `"{::x}"` | Prints each integer component in lowercase hexadecimal. |

**Error handling** An invalid specification such as `"{:x}"` for an `ivec3` fails compile-time format checking. At run time, the standard library throws [`std::format_error`](../API.md#error-handling) for an invalid format string.

[Example](#example)

## Example

```cpp
import std;
import m3.vector;

int main()
{
  const m3::ivec3 position{7, 8, 9};
  const m3::vec3 velocity{1.f, 1.25f, 2.5f};
  std::println("position = {}", position);
  std::println("velocity = {::.2f}", velocity);
}
```

**Possible output**

```text
position = [7, 8, 9]
velocity = [1.00, 1.25, 2.50]
```

## See also

[Matrix products](matrix.md#products) · [Write-back](division.md#add_into-subtract_into-multiply_into-divide_into)
