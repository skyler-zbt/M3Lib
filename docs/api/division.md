# Division and output parameters

[API index](../API.md) · [简体中文](division.zh-CN.md)

Floating-point division returns the quotient directly. Integer division uses `std::expected` to report the first failing component.

## Contents

1. [Types](#types)
2. [Functions](#functions)
   1. [Integer division](#integer-division)
   2. [Output functions](#output-functions)
3. [Division operators](#division-operators)
4. [Synopsis](#synopsis)
5. [Complexity](#complexity)
6. [Example](#example)
7. [See also](#see-also)

## Types

Exported by module `m3.division` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`DivideError`](#divideerror-dividereason) | Cause and component index of the first invalid quotient (class) |
| [`DivideReason`](#divideerror-dividereason) | Integer division errors (enumeration) |

## Functions

### Integer division

Exported by module `m3.vector` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`try_divide`](#try_divide) | Divides an integer vector by another vector or by a scalar |

Exported by module `m3.matrix` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`try_divide`](#try_divide) | Divides an integer matrix by a scalar |
| [`try_component_divide`](#try_component_divide) | Divides integer matrices entry by entry |

The element type `T` must satisfy [`c_DivisionInteger`](types.md#c_arithmetic-c_floatingpoint-c_divisioninteger). Quotients are truncated toward zero.

### Output functions

Exported by module `m3.vector` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`try_divide_into`](#try_divide_into) | Writes the integer vector quotient if every component succeeds |
| [`add_into`](#add_into-subtract_into-multiply_into-divide_into) [`subtract_into`](#add_into-subtract_into-multiply_into-divide_into) | Writes a vector sum or difference |
| [`multiply_into`](#add_into-subtract_into-multiply_into-divide_into) [`divide_into`](#add_into-subtract_into-multiply_into-divide_into) | Writes a component-wise product or floating-point quotient |

## Division operators

The following declarations use `V` for `Vec<L, T, Q>` and `M` for `Mat<C, R, T, Q>`. Container arguments in a call have the same type. A scalar divisor has the element type `T`.

| Operation | Floating point | Integer other than `bool` |
| --- | --- | --- |
| `V` by `V` | [`a / b`](vector.md#operators) | [`try_divide(a, b)`](#try_divide) |
| `V` or `M` by `T` | `a / t` | [`try_divide(a, t)`](#try_divide) |
| `M` by `M`, entrywise | [`component_divide(a, b)`](matrix.md#component_multiply-component_divide) | [`try_component_divide(a, b)`](#try_component_divide) |
| Write a vector quotient | [`divide_into(out, a, b)`](#add_into-subtract_into-multiply_into-divide_into) | [`try_divide_into(out, a, b)`](#try_divide_into) |

Floating division uses scalar division for each component. Under IEEE arithmetic with masked exceptions and fast-math disabled, `1 / -0.0` yields negative infinity and `0.0 / 0.0` yields NaN at run time. These expressions need not be constant expressions.

## Synopsis

### DivideError, DivideReason

```cpp
enum class DivideReason { zero_divisor, quotient_out_of_range };
struct DivideError {
  DivideReason reason;
  std::size_t component;
};
```

#### Data members

| Member | Description |
| --- | --- |
| `reason` | [Causes and suggested actions](../API.md#divideerror) |
| `component` | Checked division reports the first failing component in traversal order. A vector uses the zero-based index. A matrix uses `column * R + row`. Recover the column by dividing by `R` and the row by taking the remainder. |

### try_divide

```cpp
constexpr std::expected<V, DivideError> try_divide(const V& a, const V& b) noexcept; // (1)
constexpr std::expected<V, DivideError> try_divide(const V& a, T divisor) noexcept; // (2)
constexpr std::expected<M, DivideError> try_divide(const M& a, T divisor) noexcept; // (3)
```

| Parameter | Description |
| --- | --- |
| `a` | Vector or matrix dividend with element type satisfying `c_DivisionInteger`. |
| `b` | Vector of divisors in overload (1). |
| `divisor` | Scalar divisor shared by every component in overloads (2) and (3). |

**Return value** The vector or matrix of quotients. The inputs are unchanged.

**Error handling** Failure yields a [`DivideError`](../API.md#divideerror) for the first failing component.

### try_component_divide

```cpp
constexpr std::expected<M, DivideError>
try_component_divide(const M& a, const M& b) noexcept;
```

| Parameter | Description |
| --- | --- |
| `a`, `b` | Dividend and divisor matrices of the same integer type, excluding `bool`. |

**Return value** The integer matrix with entries `a(c, r) / b(c, r)`.

**Error handling** Failure yields a [`DivideError`](../API.md#divideerror) for the first failing component.

### try_divide_into

```cpp
constexpr std::expected<void, DivideError>
try_divide_into(V& out, const V& a, const V& b) noexcept;
```

| Parameter | Description |
| --- | --- |
| `out` | Destination vector. It may alias either input or both. |
| `a`, `b` | Dividend and divisor vectors of the same integer type, excluding `bool`. |

**Return value** On success, writes all quotients to `out` and returns a successful `std::expected<void, DivideError>`.

**Error handling** On failure, returns a [`DivideError`](../API.md#divideerror) for the first failing component and leaves `out` unchanged.

[Example](#example)

### add_into, subtract_into, multiply_into, divide_into

```cpp
constexpr V& add_into(V& out, const V& a, const V& b) noexcept;       // (1)
constexpr V& subtract_into(V& out, const V& a, const V& b) noexcept;  // (2)
constexpr V& multiply_into(V& out, const V& a, const V& b) noexcept;  // (3)
constexpr V& divide_into(V& out, const V& a, const V& b) noexcept;    // (4)
```

| Parameter | Description |
| --- | --- |
| `out` | Destination vector. It may alias either input. |
| `a`, `b` | Input vectors of the same type. |

**Effects** Writes the component-wise sum, difference, product or floating quotient into `out`. Overloads (1)–(3) take arithmetic elements and have the same [integer range requirements](vector.md#operators) as the corresponding operators. (4) requires floating point.

**Return value** A reference to `out`.

## Complexity

All operations on this page take time linear in the number of elements in the worst case.

## Example

```cpp
import std;
import m3;

int main() {
  m3::ivec3 values{8, 6, 9};
  const m3::ivec3 divisors{2, 2, 3};
  if (auto result = m3::try_divide_into(values, values, divisors)) {
    std::println("{}", values);
  } else {
    std::println("Division failed at component {}", result.error().component);
  }
}
```

**Possible output**

```text
[4, 3, 3]
```

## See also

[Vectors](vector.md) · [Square matrices and inversion](matrix.md)
