# Division and output parameters

[API index](../API.md) · [简体中文](division.zh-CN.md)

Use `import m3;`. The following declarations use `V` for `Vec<L, T, Q>` and `M` for `Mat<C, R, T, Q>`. Container arguments in a call have the same type. A scalar divisor has the element type `T`.

| Operation | Floating point | Integer other than `bool` |
| --- | --- | --- |
| `V` by `V` | `a / b` | [`try_divide(a, b)`](#try_divide) |
| `V` or `M` by `T` | `a / t` | [`try_divide(a, t)`](#try_divide) |
| `M` by `M`, entrywise | [`component_divide(a, b)`](matrix.md#component_multiply-component_divide) | [`try_component_divide(a, b)`](#try_component_divide) |
| Write a vector quotient | `divide_into(out, a, b)` | [`try_divide_into(out, a, b)`](#try_divide_into) |

Floating division uses scalar division for each component. Under IEEE arithmetic with masked exceptions and fast-math disabled, `1 / -0.0` yields negative infinity and `0.0 / 0.0` yields NaN at run time. These expressions need not be constant expressions.

## DivideError, DivideReason

```cpp
enum class DivideReason { zero_divisor, quotient_out_of_range };
struct DivideError {
  DivideReason reason;
  std::size_t component;
};
```

Checked division reports the first failing component in traversal order. A vector uses the zero-based index. A matrix uses `column * R + row`. Recover the column by dividing by `R` and the row by taking the remainder.

See [`DivideError` causes and suggested actions](../API.md#divideerror).

## try_divide

```cpp
constexpr std::expected<V, DivideError> try_divide(const V& a, const V& b) noexcept; // (1)
constexpr std::expected<V, DivideError> try_divide(const V& a, T divisor) noexcept; // (2)
constexpr std::expected<M, DivideError> try_divide(const M& a, T divisor) noexcept; // (3)
```

**Parameters** `T` satisfies `c_DivisionInteger`. Overload (1) divides by the corresponding component of `b`. Overloads (2) and (3) use the same `divisor` for each component.

**Return value** Quotients truncated toward zero, or a [division error](#divideerror-dividereason). The inputs are unchanged.

## try_component_divide

```cpp
constexpr std::expected<M, DivideError>
try_component_divide(const M& a, const M& b) noexcept;
```

Returns the matrix of integer quotients `a(c,r) / b(c,r)` truncated toward zero, or the first error in column-major order. `T` satisfies `c_DivisionInteger`.

## try_divide_into

```cpp
constexpr std::expected<void, DivideError>
try_divide_into(V& out, const V& a, const V& b) noexcept;
```

**Parameters** `T` must satisfy `c_DivisionInteger`. `out` may refer to the same vector as either input or both.

**Return value** Once every quotient is valid, the function writes them all to `out` and returns a successful `std::expected`. On failure, `error()` gives the first [division error](#divideerror-dividereason) and **the entire output remains unchanged**.

### Example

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

Possible output

```text
[4, 3, 3]
```

## add_into, subtract_into, multiply_into, divide_into

```cpp
constexpr V& add_into(V& out, const V& a, const V& b) noexcept;       // (1)
constexpr V& subtract_into(V& out, const V& a, const V& b) noexcept;  // (2)
constexpr V& multiply_into(V& out, const V& a, const V& b) noexcept;  // (3)
constexpr V& divide_into(V& out, const V& a, const V& b) noexcept;    // (4)
```

**Effects** Writes the component-wise sum, difference, product or floating quotient into `out`. Overloads (1)–(3) take arithmetic elements and have the same [integer range requirements](vector.md#operators) as the corresponding operators. (4) requires floating point. Either input may alias `out`.

**Return value** A reference to `out`. All operations on this page take time linear in the number of elements in the worst case.
