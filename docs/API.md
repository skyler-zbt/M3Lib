# M3Lib API guide

Use `import m3;` for the vector, matrix, math and error types below. The [README](../README.md) also shows how an external xmake target imports and links the library.

## Types, access and lifetime

`Vec<L,T,Q>` supports one to four components. `Mat<C,R,T,Q>` supports square matrices of order two to four. Both own writable, cv-unqualified arithmetic elements. Use `const Vec<3,float>` for a read-only object. The public alignment enum is `m3::Qualifier`. Custom concepts use the `c_` prefix, for example `m3::c_VectorLike<V>` and `m3::c_MatrixLike<M>`.

Replace `m3::detail::Qualifier` with `m3::Qualifier` and `m3::detail::VectorLike` with `m3::c_VectorLike` in downstream source. Rebuild dependent modules after migration.

On an lvalue vector, `v.x()`, `v.r()`, `v.s()` and `v[0]` refer to the same scalar. Changing one changes every alias. Reading a named component or index on a temporary yields a value. Structured bindings follow the tuple protocol. In particular, a reference returned by an explicit `get<I>(std::move(v))` is valid only while `v` lives. Formatting a vector with `{}` uses the default scalar format, for example `[1, 2, 3]`.

C arrays and fixed-extent spans must have a known extent of at least the number of scalars required by the constructor. Any trailing elements are ignored. The raw pointer constructor requires a non-null pointer into a single scalar array with enough remaining elements. For an external declaration such as `extern bool flags[];`, use `Vec<3, bool>{&flags[0]}` when the caller can guarantee three elements, or publish the bound in the declaration.

## Matrix products and storage

`m[c]` is column `c`; `m(c,r)` is its row `r` entry. An lvalue matrix returns an actual column reference. A temporary matrix returns its column or element by value. For example, `m[1] = m[0]` copies the first column into the second.

`a*b` and `a*=b` compute a linear algebra product. `m*v` multiplies a column vector, and `v*m` multiplies a row vector. Thus `(A*B)*v` applies B first. Use `component_multiply(a,b)` for entrywise multiplication.

Each column owns its own scalar array and can have tail padding. For a borrowed range of exactly R scalars use `matrix.column_span(c)`. Replace old `matrix.value_ptr()` calls that read the whole matrix with a packed copy. Keep the returned array alive for as long as the receiving API needs it.

```cpp
const auto packed = matrix.to_column_major_array();
// packed[c * matrix.rows + r] == matrix(c, r)
consume(packed.data(), packed.size());
```

This export packs coefficients for every qualifier. Shader buffer layouts with a specified matrix stride, array stride or field offset require packing to that declared layout. A vector's `value_ptr()` borrows its L contiguous scalars. Vector pointers and matrix column spans require a live lvalue owner.

## Division and write-back

Floating vector `/`, `/=`, and `divide_into` perform scalar floating division on each component. `matrix / scalar` and `component_divide(a,b)` follow the same rule. Under IEEE arithmetic with masked exceptions and fast-math disabled, dividing `(6,1,1,0)` by `(2,+0,-0,+0)` produces `(3,+inf,-inf,NaN)`. These exceptional runtime inputs need not be valid C++ constant expressions.

Integer division uses named operations returning `std::expected`. Both operands use the same component type, and `bool` is excluded. Division truncates toward zero. The first failing component has reason `DivideReason::zero_divisor` or `DivideReason::quotient_out_of_range` (signed minimum divided by −1, including narrow types). `DivideError::component` is the vector index or the matrix's zero-based `c*R+r` index.

| Previous integer call | Replacement |
| --- | --- |
| `v / w`, `v / scalar`, `m / scalar` | `try_divide(v,w)`, `try_divide(v,scalar)`, `try_divide(m,scalar)` |
| `v /= w`, `divide_into(out,v,w)` | `try_divide_into(v,v,w)`, `try_divide_into(out,v,w)` |
| `v /= scalar`, `m /= scalar` | Compute `try_divide` and assign its value on success |
| `component_divide(a,b)` on integer matrices | `try_component_divide(a,b)` |

```cpp
if (auto quotient = m3::try_divide(matrix, divisor)) {
    matrix = *quotient;
} else {
    report(quotient.error().component, quotient.error().reason);
}
```

`add_into(out,a,b)`, `subtract_into`, `multiply_into` and floating `divide_into` return `out` by reference. Either input may alias the output. Integer `try_divide_into` returns `std::expected<void, DivideError>` and leaves the entire destination untouched on failure, including when it aliases either input.

## Matrix inverse

`inverse(b)` returns a floating matrix of the same type and qualifier. On detected failure every entry is a quiet NaN. Choose `try_inverse(b)` when the caller must decide whether to continue. It returns `std::expected<Mat, InverseError>`. Both entry points are `constexpr noexcept`.

| Error | Meaning |
| --- | --- |
| `non_finite_input` | An input coefficient is NaN or infinite. |
| `zero_pivot` | Partial pivoting found a zero pivot in the working arithmetic. |
| `out_of_range` | An intermediate or result exceeded the usable numerical range. The solver retries detected range failures with power-of-two column scaling where possible. |

A range error can occur for a mathematically invertible matrix. Near-singular matrices can yield inaccurate finite answers. For a residual check use both `b * inv_b` and `inv_b * b`. The range checks assume masked floating-point exceptions, gradual underflow and disabled fast-math. When applying an inverse, choose the order explicitly, for example `a * inv_b` or `inv_b * a`.

## Quaternion rotations

`Quat<T,Q>` stores floating-point quaternion coefficients. `quat` is the default-aligned float alias. Default construction produces the identity `(0,0,0,1)`. `Quat::from_xyzw(x,y,z,w)` creates a value from raw coefficients. The named accessors read them by value, and `q.to_xyzw()` exports them as an array in that order.

`try_from_axis_angle(axis,radians)` normalizes a finite nonzero axis. A positive quarter-turn about +Z sends +X to +Y. For raw coefficients, use `try_normalize(q)` to obtain a unit quaternion. Both functions return `std::expected<Quat<T,Q>, RotationError>`. A zero axis gives `zero_axis` even at zero angle, an all-zero quaternion gives `zero_norm`, and non-finite input gives `non_finite_input`. With gradual underflow, both functions accept nonzero subnormal inputs.

`a * b` is the Hamilton product. For active rotations it applies `b` first, then `a`. It preserves the product coefficients, so repeated pose updates can be followed by an explicit `try_normalize`. `conjugate(q)` flips the sign of the vector part and represents the inverse rotation for a unit quaternion.

`rotate(q,v)`, `to_mat3(q)` and `to_mat4(q)` expect a finite unit quaternion up to floating-point rounding. They use the same column-vector convention as the rest of M3Lib. The values `q` and `-q` represent the same rotation. `rotate(q,v)` and `to_mat3(q) * v` agree within rounding when the intermediate products and sums fit `T`. `to_mat4(q)` embeds the same rotation in a homogeneous matrix with zero translation.

```cpp
import std;
import m3;

const auto rotation = m3::try_from_axis_angle(m3::vec3{0, 0, 2}, std::numbers::pi_v<float> / 2);
if (rotation) {
    const auto direction = m3::rotate(*rotation, m3::vec3{1, 0, 0}); // approximately +Y
}
```

## Numerical domains

- Integer `dot` keeps its component result type. For signed elements the exact final dot product must fit that type. Intermediate products and sums may exceed it and cancel. The same final-component condition applies to signed matrix products and cross products. Ordinary signed component addition and subtraction require representable results. Signed `abs` and unary negation require an input above the signed minimum and terminate if this precondition fails.
- Scalar and vector `clamp` terminate when the lower bound exceeds the upper bound. `smoothstep` requires `edge0 < edge1`. `normalize` maps a zero vector to zero. `refract` returns zero on total internal reflection.
- Floating `mod` follows the input-precision formula `x - y * floor(x / y)` with a range-reduction fallback for overflow. At binary32 precision, `mod(33554432.0f,3.0f)` yields zero although the exact integer remainder is two.
- `transform_point` divides the transformed xyz by homogeneous w when w is nonzero. When w is zero, it returns the undivided xyz. Callers that need to distinguish a point at infinity can multiply a four-component homogeneous vector and inspect w.
