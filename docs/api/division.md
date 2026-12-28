# Division and output parameters

[API index](../API.md) · [简体中文](division.zh-CN.md)

Ordinary division computes each quotient independently. Use the checked `try_` functions when you need to detect an integer division error and identify its cause and position.

## Contents

1. [Functions](#functions)
   1. [Checked integer division](#checked-integer-division)
   2. [Output functions](#output-functions)
2. [Division operators](#division-operators)
3. [Synopsis](#synopsis)
4. [Error types](#error-types)
5. [Complexity](#complexity)
6. [Example](#example)
7. [See also](#see-also)

## Functions

### Checked integer division

Exported by module `m3.vector` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`try_divide`](#try_divide) | Divides an integer vector by another vector or by a scalar |

Exported by module `m3.matrix` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`try_divide`](#try_divide) | Divides an integer matrix by a scalar |
| [`try_component_divide`](#try_component_divide) | Divides integer matrices entry by entry |

The element type `T` must satisfy [`c_DivisionInteger`](types.md#c_arithmetic-c_floatingpoint-c_divisioninteger).

### Output functions

Exported by module `m3.vector` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`try_divide_into`](#try_divide_into) | Writes the integer vector quotient if every component succeeds |
| [`add_into`](#add_into-subtract_into-multiply_into-divide_into) [`subtract_into`](#add_into-subtract_into-multiply_into-divide_into) | Writes a vector sum or difference |
| [`multiply_into`](#add_into-subtract_into-multiply_into-divide_into) [`divide_into`](#add_into-subtract_into-multiply_into-divide_into) | Writes a component-wise product or quotient |

## Division operators

The following declarations use `V` for `Vec<L, T, Q>` and `M` for `Mat<C, R, T, Q>`. Container arguments in a call have the same type. A scalar divisor has the element type `T`.

| Operation | Ordinary (floating point or integer) | Checked (integer only) |
| --- | --- | --- |
| `V` by `V` | [`a / b`](vector.md#operators), `a /= b` | [`try_divide(a, b)`](#try_divide) |
| `V` or `M` by `T` | `a / t`, `a /= t` | [`try_divide(a, t)`](#try_divide) |
| `M` by `M`, entrywise | [`component_divide(a, b)`](matrix.md#component_multiply-component_divide) | [`try_component_divide(a, b)`](#try_component_divide) |
| Write a vector quotient | [`divide_into(out, a, b)`](#add_into-subtract_into-multiply_into-divide_into) | [`try_divide_into(out, a, b)`](#try_divide_into) |

**Integers** Both forms exclude `bool` and truncate valid quotients toward zero. The element type `T` determines the range of valid quotients, even when the operands promote to `int`.

| Input | Ordinary result for the affected component | [Checked error](../API.md#divideerror) |
| --- | --- | --- |
| Zero divisor | `0` | `DivideReason::zero_divisor` |
| Signed minimum divided by `-1` | `std::numeric_limits<T>::max()` | `DivideReason::quotient_out_of_range` |

Ordinary division preserves the other quotients. Checked division reports the first error and returns no partial result.

**Floating point** A NaN operand, zero divided by zero or infinity divided by infinity yields NaN. A nonzero number divided by either signed zero gives infinity, negative exactly when the signs differ. Other quotients follow [IEEE arithmetic](../API.md#numerical-domains).

## Synopsis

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

**Return value** On success, the returned `std::expected` contains the vector or matrix of quotients. The inputs are unchanged.

**Error handling** Failure yields a [`DivideError`](../API.md#divideerror) for the first failing component.

### try_component_divide

```cpp
constexpr std::expected<M, DivideError>
try_component_divide(const M& a, const M& b) noexcept;
```

| Parameter | Description |
| --- | --- |
| `a`, `b` | Dividend and divisor matrices of the same integer type, excluding `bool`. |

**Return value** On success, the returned `std::expected` contains the integer matrix with entries `a(c, r) / b(c, r)`.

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

**Effects** Writes the quotients to `out` only if every component succeeds.

**Return value** On success, `has_value()` is `true` for the returned `std::expected<void, DivideError>`.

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
| `out` | Destination vector. It may alias either input or both. |
| `a`, `b` | Input vectors of the same type. |

**Effects** Writes the component-wise sum, difference, product or quotient into `out`. Overloads (1)–(3) follow the [vector operators](vector.md#operators). Overload (4) uses [ordinary division](#division-operators) and excludes `bool`.

**Return value** A reference to `out`.

## Error types

Exported by module `m3.division` · Namespace `m3`

### DivideError, DivideReason

```cpp
enum class DivideReason
{
  zero_divisor,
  quotient_out_of_range
};

struct DivideError
{
  DivideReason reason;
  std::size_t component;
};
```

#### Data members

| Member | Description |
| --- | --- |
| `reason` | Why the quotient is invalid. |
| `component` | Zero-based index of the first error. For matrices, the index is `column * R + row` in column-major order. |

[Error meanings, common causes and suggested actions](../API.md#divideerror)

## Complexity

All operations on this page take time linear in the number of elements in the worst case.

## Example

```cpp
import std;
import m3;

int main()
{
  m3::ivec3 values{8, 6, 9};
  const m3::ivec3 divisors{2, 0, 3};
  std::println("{}", values / divisors);
  if (auto result = m3::try_divide_into(values, values, divisors))
  {
    std::println("{}", values);
  }
  else
  {
    std::println("Error at component {}, input = {}", result.error().component, values);
  }
}
```

**Possible output**

```text
[4, 0, 3]
Error at component 1, input = [8, 6, 9]
```

## See also

[Vectors](vector.md) · [Square matrices and inversion](matrix.md)
