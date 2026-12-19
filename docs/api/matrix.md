# Square matrices and inversion

[API index](../API.md) · [简体中文](matrix.zh-CN.md)

Matrix types and products are defined in `m3.matrix`. Inversion is defined in `m3.math`. Use `import m3;` for both. If you import modules individually, also import `m3.vector` to name `m3::Vec` directly. `M` denotes `m3::Mat<C, R, T, Q>`.

## Mat

```cpp
template<int C, int R, c_Arithmetic T, Qualifier Q = Qualifier::aligned_none>
  requires c_ValidMatrixSize<C, R>
class Mat;
```

Owns `C` column vectors with `R` entries each. `C == R` and the order is 2, 3 or 4. `Q` specifies [column alignment](types.md#qualifier).

| Name | Meaning |
| --- | --- |
| `value_type`, `column_type`, `qualifier_type` | `T`, `Vec<R, T, Q>`, `m3::Qualifier` |
| `static constexpr int columns`, `static constexpr int rows` | `C`, `R` |
| `Mat2<T, Q>`, `Mat3<T, Q>`, `Mat4<T, Q>` | `Mat<N, N, T, Q>` for `N = 2, 3, 4`. `Q` defaults to `aligned_none`. |

## Mat::Mat

```cpp
Mat() = default;                                               // (1)
constexpr explicit Mat(T scalar) noexcept;                     // (2)
template<class P> constexpr explicit Mat(P&& ptr) noexcept;     // (3)
template<std::size_t N>
constexpr explicit Mat(const T (&values)[N]) noexcept;         // (4)
template<class U, std::size_t N>
constexpr explicit Mat(std::span<U, N> values) noexcept;       // (5)
```

(1) Constructs the zero matrix. (2) Sets the diagonal to `scalar` and all other entries to zero. (3)–(5) copy `C * R` scalars from one array in column-major order, ignoring any trailing values.

**Parameters** `ptr` must be convertible to `const T*` and point to enough readable elements. Arrays and spans must have compatible elements and fixed extent `N ≥ C * R`.

**Error handling** A null `T*` or `const T*` calls `std::abort`. The pointer overload cannot check the available length. The Boolean diagonal constructor rejects mismatched raw pointers, member pointers and the literal `nullptr`.

## operator[], operator()

```cpp
constexpr decltype(auto) operator[](this auto&& self, std::size_t c) noexcept;
constexpr decltype(auto) operator()(this auto&& self, std::size_t c,
                                    std::size_t r) noexcept;
```

**Return value** `m[c]` selects column `c`. `m(c, r)` selects row `r` in that column, equivalent in value to `m[c][r]`. An lvalue returns a reference with matching constness. An rvalue returns a copy. Assigning `m[1] = m[0]` copies the whole first column.

**Error handling** Indices are zero-based. If `c ≥ C` or `r ≥ R`, the operation calls `std::abort`.

## column_span

```cpp
constexpr std::span<T, R> column_span(std::size_t c) & noexcept;
constexpr std::span<const T, R> column_span(std::size_t c) const & noexcept;
```

Returns a borrowed view of column `c`. Changes are visible through both the span and the matrix. Requires a live lvalue matrix. An invalid column calls `std::abort`.

## to_column_major_array

```cpp
constexpr std::array<T, C * R> to_column_major_array() const noexcept;
```

Returns an independent packed copy. Element `c * R + r` equals `m(c, r)`. The matrix stores separate columns that may include padding. A pointer to column zero cannot be traversed as a single array of all entries. Shader buffers may require a different stride or explicit offsets.

### Example

```cpp
import std;
import m3;

int main() {
  const int data[]{1, 2, 3, 4};
  m3::Mat2<int> m{data};
  const auto packed = m.to_column_major_array();
  m(1, 0) = 8;
  std::println("{} {}", packed[2], m(1, 0));
}
```

Possible output

```text
3 8
```

**Note** `packed[2]` holds the first entry of the second column at the time of export. Changing the matrix later leaves the copy unchanged.

## Products

```cpp
constexpr M operator*(const M& a, const M& b) noexcept;                   // (1)
constexpr Vec<R,T,Q> operator*(const M& m, const Vec<C,T,Q>& v) noexcept; // (2)
constexpr Vec<C,T,Q> operator*(const Vec<R,T,Q>& v, const M& m) noexcept; // (3)
constexpr M& operator*=(M& a, const M& b) noexcept;                       // (4)
```

**Return value** (1) The entry at `(c,r)` is the sum of `a(k,r) * b(c,k)` over `k`. (2) Multiplies a column vector. (3) Multiplies a row vector. (4) Assigns the product to `a` and returns `a` by reference. Self-multiplication is supported.

**Integer range** For signed integers the exact final value of each entry must fit `T`. Intermediate products and partial sums may exceed that range and cancel.

**Notes** `(a * b) * v` applies `b` first. Matrix multiplication takes cubic work in the order, matrix-vector multiplication takes quadratic work.

## component_multiply, component_divide

```cpp
constexpr M component_multiply(const M& a, const M& b) noexcept;
constexpr M component_divide(const M& a, const M& b) noexcept; // floating T
```

Returns the matrix of pairwise products or quotients. For integer quotients see [try_component_divide](division.md#try_component_divide).

| Other expressions | Meaning |
| --- | --- |
| `-a`, `a + b`, `a - b` | Entrywise negation, addition, subtraction |
| `a + t`, `t + a`, `a - t`, `a * t`, `t * a`, `a / t` | Apply scalar `t` of type `T` to every entry. Division requires floating point. |
| `+=`, `-=`, `*=`, `/=` | Assign the corresponding result and return `M&`. Division accepts a floating scalar only. |
| `a == b`, `a != b` | Compare every entry for equality, or negate the result |

Negating the minimum signed integer calls `std::abort`. Signed integer sums and differences must fit the element type.

## try_inverse

```cpp
enum class InverseError { non_finite_input, zero_pivot, out_of_range, unreliable_result };

template<int N, c_FloatingPoint T, Qualifier Q>
constexpr std::expected<Mat<N, N, T, Q>, InverseError>
try_inverse(const Mat<N, N, T, Q>& matrix) noexcept;
```

**Parameters** `matrix` is a floating-point square matrix of order 2, 3 or 4. It is left unchanged.

Use `try_inverse` when a failure should skip an object, preserve a previous value or produce a diagnostic. For example, an editor can skip an object with zero scale during picking and continue with the remaining objects.

**Return value** An approximate inverse on success. On failure, the result contains one of the following errors.

| Error | Meaning |
| --- | --- |
| `non_finite_input` | An input entry is infinite or NaN. |
| `zero_pivot` | Elimination encountered a zero pivot at working precision. |
| `out_of_range` | The calculation detected overflow, loss of precision due to underflow or loss of data during scaling. |
| `unreliable_result` | The candidate inverse failed the two-sided residual check. |

On `out_of_range`, the function may rescale the columns and retry. If the retry fails, the function reports the error detected on that attempt. For example, encountering a zero pivot after scaling gives `zero_pivot`.

**Residual check** Let `A` be the input, `X` the candidate inverse and `max_abs` the largest absolute entry. When `N² × max_abs(A) × max_abs(X) × ε` reaches or exceeds 1, the function checks `I - A * X` and `I - X * A` using `double` accumulation for `float` inputs and `long double` otherwise. If the accumulator has the same precision as the input, the check compensates for rounding in both multiplication and addition. In each residual matrix the sum of absolute values in every row must be less than 1. Here `ε` is `std::numeric_limits<T>::epsilon()`.

**Notes** Success gives no condition-number or error bound. Applications with stricter accuracy requirements can set their own tolerances for `I - A * X` and `I - X * A`. A tiny nonzero pivot alone does not establish singularity.

### Example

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

Possible output

```text
[4, 3]
```

**Note** On success, `*inv` already holds the inverse. If NaNs are acceptable on failure, you can replace the entire `if` statement with `std::println("{}", m3::inverse(scale) * screen);`.

## inverse

```cpp
template<int N, c_FloatingPoint T, Qualifier Q>
constexpr Mat<N, N, T, Q> inverse(const Mat<N, N, T, Q>& matrix) noexcept;
```

**Return value** An approximate inverse on success or a matrix of quiet NaNs on failure. When subsequent calculations can tolerate NaN propagation, use the result directly in an expression. For example, given a model matrix `model` and a world-space point `world`, `m3::transform_point(m3::inverse(model), world)` gives the local coordinates.

**Notes** At runtime, `inverse` first tries the adjugate formula for `Mat4<float, Q>` with any alignment. It normally returns the candidate directly. If only the translation of an affine transform triggers a recheck, the function returns the candidate when it passes the two-sided residual check described under [`try_inverse`](#try_inverse). If the check fails or the function detects other numerical risks, it recomputes the inverse with `try_inverse`. Constant evaluation, other matrix orders and other component types use `try_inverse` directly.

The two algorithms can round differently. On extreme inputs, one function may succeed while the other fails. If your code needs to handle failure, call `try_inverse` and use the matrix it returns on success.

**See also** [Point transformation](rotation.md#transform_point) · [Direction transformation](rotation.md#transform_direction)
