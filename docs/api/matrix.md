# Square matrices and inversion

[API index](../API.md) · [简体中文](matrix.zh-CN.md)

Square matrices of order two to four use column-major storage. Use `import m3;` for matrices, vectors and inversion.

## Contents

1. [Types](#types)
2. [Functions](#functions)
   1. [Member functions](#member-functions)
   2. [Non-member functions](#non-member-functions)
   3. [Matrix inversion](#matrix-inversion)
3. [Helper classes](#helper-classes)
4. [Floating-point environment](#floating-point-environment)
5. [Synopsis](#synopsis)
6. [Examples](#examples)
7. [See also](#see-also)

## Types

Exported by module `m3.matrix` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`Mat`](#mat) | Column-major square matrix of order two to four (class template) |
| [`Mat2`](#type-aliases) [`Mat3`](#type-aliases) [`Mat4`](#type-aliases) | Alias templates for square matrices of order two to four |

Exported by module `m3.math` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`InverseError`](#inverseerror) | Matrix inversion errors (enumeration) |

## Functions

Exported by module `m3.matrix` · Namespace `m3`

### Member functions

| Name | Description |
| --- | --- |
| [`Mat::Mat`](#matmat) | Constructs a square matrix |
| [`operator[]`](#operator-operator) [`operator()`](#operator-operator) | Accesses a column or an element by column and row |
| [`column_span`](#column_span) | Returns a view of one column |
| [`to_column_major_array`](#to_column_major_array) | Copies all entries into a packed column-major array |

### Non-member functions

| Name | Description |
| --- | --- |
| [`operator*`](#products) | Multiplies matrices or a matrix and a vector |
| [`operator*=`](#products) | Stores the matrix product in the left operand |
| [`component_multiply`](#component_multiply-component_divide) [`component_divide`](#component_multiply-component_divide) | Multiplies or divides corresponding entries, with division for floating-point types only |
| [`operator+`](#other-operators) [`operator-`](#other-operators) [`operator*`](#other-operators) [`operator/`](#other-operators) | Performs entrywise addition, subtraction, negation and scalar arithmetic |
| [`operator+=`](#other-operators) [`operator-=`](#other-operators) [`operator*=`](#other-operators) [`operator/=`](#other-operators) | Assigns sums, differences or the result of scalar arithmetic |
| [`operator==`](#other-operators) [`operator!=`](#other-operators) | Compares two matrices for equality |

### Matrix inversion

Exported by module `m3.math` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`inverse`](#inverse) | Returns an approximate inverse or a matrix of NaNs on failure |
| [`try_inverse`](#try_inverse) | Returns a verified approximate inverse or an error |

Both functions accept square matrices of order 2, 3 or 4 with `float`, `double` or `long double` elements. Neither modifies the input.

## Helper classes

Available through `m3.matrix` · Namespace `std`

| Name | Description |
| --- | --- |
| [`std::formatter`](#stdformatter) | Formats a matrix as a sequence of columns with the prefix `cols` |

## Floating-point environment

`inverse` and `try_inverse` assume round-to-nearest with ties to even, gradual underflow and preserved NaN and infinity semantics. Avoid optimizations that allow arbitrary reassociation. The functions leave the calling thread’s settings unchanged. Treating subnormal inputs or results as zero (DAZ or FTZ) can change values, success and error classification.

## Synopsis

`M` denotes `Mat<C, R, T, Q>`.

With `import std;` and `import m3.matrix;` you can format a matrix or any of its columns and use structured bindings on a column. Use `M::column_type` to name the column type. To name `m3::Vec` or `m3::vec2` directly, also import `m3.vector`.

### Mat

```cpp
template <int C, int R, c_Arithmetic T, Qualifier Q = Qualifier::aligned_none>
  requires c_ValidMatrixSize<C, R>
class Mat;
```

A square matrix stored as column vectors of `R` elements each.

#### Template parameters

| Parameter | Description |
| --- | --- |
| `C`, `R` | Column and row counts. Both must have the same value, either 2, 3 or 4. |
| `T` | A cv-unqualified arithmetic type. |
| `Q` | [Column alignment](types.md#qualifier) |

### Type aliases

| Name | Meaning |
| --- | --- |
| `Mat2<T, Q>`, `Mat3<T, Q>`, `Mat4<T, Q>` | `Mat<N, N, T, Q>` for `N = 2, 3, 4`. `Q` defaults to `aligned_none`. |

### Member types

| Member type | Definition |
| --- | --- |
| `value_type` | `T` |
| `column_type` | `Vec<R, T, Q>` |
| `qualifier_type` | `m3::Qualifier` |

### Member constants

| Member constant | Value |
| --- | --- |
| `static constexpr int columns` | `C` |
| `static constexpr int rows` | `R` |

### Mat::Mat

```cpp
Mat() = default;                                               // (1)
constexpr explicit Mat(T scalar) noexcept;                     // (2)
template <class P> constexpr explicit Mat(P&& ptr) noexcept;     // (3)
template <std::size_t N>
constexpr explicit Mat(const T (&values)[N]) noexcept;         // (4)
template <class U, std::size_t N>
constexpr explicit Mat(std::span<U, N> values) noexcept;       // (5)
```

(1) Constructs the zero matrix. (2) Sets the diagonal to `scalar` and all other entries to zero. (3)–(5) copy `C * R` scalars from one array in column-major order, ignoring any trailing values.

| Parameter | Description |
| --- | --- |
| `scalar` | Value of each diagonal entry. |
| `ptr` | Convertible to `const T*` and points to at least `C * R` readable elements. |
| `values` | An array or span of compatible elements with static extent `N ≥ C * R`. |

**Error handling** A null `T*` or `const T*` calls `std::abort`. The pointer overload cannot check the available length. The Boolean diagonal constructor rejects mismatched raw pointers, member pointers and the literal `nullptr`.

### operator[], operator()

```cpp
constexpr decltype(auto) operator[](this auto&& self, std::size_t c) noexcept;
constexpr decltype(auto) operator()(this auto&& self, std::size_t c,
                                    std::size_t r) noexcept;
```

| Parameter | Description |
| --- | --- |
| `c` | Zero-based column index. |
| `r` | Zero-based row index. |

**Return value** `m[c]` selects column `c`. `m(c, r)` selects row `r` in that column, equivalent in value to `m[c][r]`. An lvalue returns a reference with matching constness. An rvalue returns a copy. Assigning `m[1] = m[0]` copies the whole first column.

**Error handling** Calls `std::abort` if `c ≥ C` or `r ≥ R`.

### column_span

```cpp
constexpr std::span<T, R> column_span(std::size_t c) & noexcept;
constexpr std::span<const T, R> column_span(std::size_t c) const & noexcept;
```

| Parameter | Description |
| --- | --- |
| `c` | Zero-based column index. |

**Return value** A view of column `c` that shares storage with the matrix. The matrix must be an lvalue and must outlive the view.

**Error handling** Calls `std::abort` if the column index is out of range.

### to_column_major_array

```cpp
constexpr std::array<T, C * R> to_column_major_array() const noexcept;
```

**Return value** An independent packed copy in column-major order. Element `c * R + r` equals `m(c, r)`.

**Notes** Columns may have trailing padding. A pointer into the first column cannot traverse other columns. Check the strides and offsets required by the shader buffer.

[Example · Exporting a matrix in column-major order](#exporting-a-matrix-in-column-major-order)

### Products

```cpp
constexpr M operator*(const M& a, const M& b) noexcept;                       // (1)
constexpr Vec<R, T, Q> operator*(const M& m, const Vec<C, T, Q>& v) noexcept; // (2)
constexpr Vec<C, T, Q> operator*(const Vec<R, T, Q>& v, const M& m) noexcept; // (3)
constexpr M& operator*=(M& a, const M& b) noexcept;                           // (4)
```

| Parameter | Description |
| --- | --- |
| `a`, `b` | Square matrices. Overload (4) writes the product to `a`. |
| `m`, `v` | A matrix and a vector. Overload (2) uses a column vector on the right. Overload (3) uses a row vector on the left. |

**Return value** (1) The matrix product. Entry `(c, r)` is the sum of `a(k, r) * b(c, k)` over `k`.

(2)–(3) The product of the matrix and vector.

(4) A reference to `a`. Self-multiplication is supported.

**Complexity** For matrices of order `N`, matrix multiplication takes O(N³) operations and matrix–vector multiplication takes O(N²).

**Notes** In `(a * b) * v`, the transformation `b` is applied first.

For signed integers the exact final value of each entry must fit `T`. Intermediate products and partial sums may exceed that range and cancel.

Summation can change the sign of a zero even when multiplying by the identity matrix.

### component_multiply, component_divide

```cpp
constexpr M component_multiply(const M& a, const M& b) noexcept;
constexpr M component_divide(const M& a, const M& b) noexcept; // floating T
```

| Parameter | Description |
| --- | --- |
| `a`, `b` | Square matrices of the same type. Entrywise division requires floating-point elements. |

**Return value** Returns the matrix of pairwise products or quotients. For integer quotients see [try_component_divide](division.md#try_component_divide).

### Other operators

| Other expressions | Meaning |
| --- | --- |
| `-a`, `a + b`, `a - b` | Entrywise negation, addition, subtraction |
| `a + t`, `t + a`, `a - t`, `a * t`, `t * a`, `a / t` | Apply scalar `t` of type `T` to every entry. Division requires floating point. |
| `+=`, `-=`, `*=`, `/=` | Assign the corresponding result and return `M&`. Division accepts a floating scalar only. |
| `a == b`, `a != b` | Compare every entry for equality, or negate the result |

**Notes** As with [vectors](vector.md#operators), keep each signed integer sum, difference and product representable in the element type for both entrywise and scalar operations. Signed overflow in addition or subtraction can cause undefined behavior. Negating the minimum signed integer calls `std::abort`.

### InverseError

```cpp
enum class InverseError {
  non_finite_input,
  singular,
  result_overflow,
  numerical_failure,
  unreliable_result
};
```

[Error meanings, common causes and suggested actions](../API.md#inverseerror)

### inverse

```cpp
template <int N, c_FloatingPoint T, Qualifier Q>
constexpr Mat<N, N, T, Q> inverse(const Mat<N, N, T, Q>& matrix) noexcept;
```

| Parameter | Description |
| --- | --- |
| `matrix` | Square matrix to invert. |

**Return value** An approximate inverse on success. On failure, every entry is a quiet NaN.

**Notes** Numerical risks trigger further verification or recomputation. Rounding and success may differ from [`try_inverse`](#try_inverse). Both functions have the same [floating-point requirements](#floating-point-environment).

### try_inverse

```cpp
template <int N, c_FloatingPoint T, Qualifier Q>
constexpr std::expected<Mat<N, N, T, Q>, InverseError>
try_inverse(const Mat<N, N, T, Q>& matrix) noexcept;
```

| Parameter | Description |
| --- | --- |
| `matrix` | Square matrix to invert. |

**Return value** A finite, full-rank approximate inverse on success.

**Error handling** Failure yields an [`InverseError`](../API.md#inverseerror). Only `singular` confirms that the input is singular.

**Notes** For input `A` and result `X`, the check scales each entry of `I - A * X` and `I - X * A` by the magnitudes of its contributing terms and accounts for underflow in final rounding. An ill-conditioned matrix or a homogeneous divisor close to zero can still cause large position errors.

On success, dereference the returned `std::expected` to obtain the inverse. There is no need to call [`inverse`](#inverse) again. See [Floating-point environment](#floating-point-environment) for the requirements shared by both functions.

[Example · Transforming coordinates with an inverse matrix](#transforming-coordinates-with-an-inverse-matrix)

### std::formatter

If `std::formattable<Vec<R, T, Q>, char>` holds, `std::formatter<M, char>` inherits from `std::range_formatter<Vec<R, T, Q>, char>`. Each inner list represents a [column vector](vector.md#stdformatter) `m[c]` in increasing column order. The first colon introduces the format for the matrix, the second for each column and the third for each scalar.

| Format string | Effect |
| --- | --- |
| `"{}"` | Prints the columns with the prefix `cols`, as in `cols[[1, 2], [3, 4]]`. |
| `"{:n}"` | Omits the prefix and outer brackets, leaving `[1, 2], [3, 4]`. |
| `"{:::.2f}"` | Prints each floating-point entry with two digits after the decimal point. |

**Errors** `"{::.2f}"` applies the precision to a column and fails compile-time format checking. For invalid runtime format strings, the standard library throws `std::format_error` for the caller to handle.

[Example · Exporting a matrix in column-major order](#exporting-a-matrix-in-column-major-order)

## Examples

### Exporting a matrix in column-major order

`packed[2]` holds the first entry of the second column at the time of export. Assigning to `x` through a structured binding updates that column and leaves the copy unchanged.

```cpp
import std;
import m3.matrix;

int main() {
  const float data[]{1.f, 2.f, 3.f, 4.f};
  m3::Mat2<float> m{data};
  const auto packed = m.to_column_major_array();
  auto& [x, y] = m[1];
  x = 2.f * y;
  std::println("packed = {}", packed);
  std::println("column = {}", m[1]);
  std::println("m = {:::.2f}", m);
}
```

**Possible output**

```text
packed = [1, 2, 3, 4]
column = [8, 4]
m = cols[[1.00, 2.00], [8.00, 4.00]]
```

### Transforming coordinates with an inverse matrix

```cpp
import std;
import m3;

int main() {
  const m3::Mat2<float> scale{2.f};
  const m3::vec2 screen{8.f, 6.f};
  if (const auto inv = m3::try_inverse(scale)) {
    const auto local = *inv * screen;
    std::println("{}", local);
  } else {
    std::println("Cannot invert the transform");
  }
}
```

**Possible output**

```text
[4, 3]
```

## See also

[Point transformation](rotation.md#transform_point) · [Direction transformation](rotation.md#transform_direction) · [Vectors](vector.md) · [Division and output parameters](division.md)
