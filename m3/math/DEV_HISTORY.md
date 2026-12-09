# Math Development History

## Key changes

### 2026-06-01 to 2026-07-10 · Split and expand math functions

- Split the single-file math module into `vector` and `common` partitions and added vector geometry and common math functions.
- Expanded the GLSL-style common functions. `mod` computes the remainder using a quotient rounded toward negative infinity. Added trigonometric, exponential, point transformation, and direction transformation functions. The vector overloads reuse the existing component-wise helpers.

### 2026-11-09 · Correct intermediate calculations for extreme inputs

- `length` converts integer components to the floating-point result type before squaring. The floating-point path uses `hypot` when a direct sum of squares is unsuitable, reducing precision loss from intermediate overflow or underflow. For integer inputs, `distance` computes the unsigned magnitude of each difference before converting to floating point. This preserves the difference between adjacent large integers that would round to the same value if converted first. `normalize` scales components before computing the normalized result on the extreme-value path. See the [geometry implementation](vector_math.cppm) and [extreme-value tests](../../tests/test_geometry.cpp).
- `smoothstep` handles interval endpoints first. When the interval is too wide, it halves the values before subtracting. Scalar and vector `mod` share the same implementation for extreme values. See the [common math implementation](common.cppm) and [extreme-value tests](../../tests/test_common_math.cpp).

### 2026-11-09 · Floating-point square matrix inversion

`inverse` uses Gauss–Jordan elimination with partial pivoting and fixed-size scratch storage. It terminates on a zero pivot or a detected non-finite computation. Tests compare against GLM, check residuals against the identity for both multiplication orders, exercise row swaps during pivoting and compile-time calls, and verify termination in a separate process. The maintainer still needs to confirm the rationale for the algorithm and whether termination should be a long-term API guarantee. See the [matrix interface changes](../matrix/DEV_HISTORY.md#2026-11-09--separate-linear-algebra-and-component-wise-operations).

### 2026-11-21 · Plan a recoverable matrix inverse

The review retained `inverse` as the value-returning entry point and selected a checked companion for callers that need to recover, provisionally named `try_inverse`. For example, an editor can skip picking an object with a zero scale and continue testing the other objects. The proposed `std::expected` result distinguishes a zero pivot from non-finite input or an intermediate value outside the representable range. An intermediate overflow alone does not establish that the input matrix is singular. The proposed API directs callers that need a success or failure indication to the checked entry point. [Current inversion implementation](matrix_math.cppm)

The review also proposed `std::optional` for a separate projection function when the caller only needs to know whether a finite projected point exists. Today `transform_point` returns the unscaled xyz components when the homogeneous w is zero. This proposal would give callers a way to detect that case. [Point transformation](transform.cppm)

The maintainer selected a matrix filled with quiet NaNs as the return value for every detected failure of ordinary `inverse`. The implementation must fill every element, including off-diagonal entries. The scalar constructor `Mat{nan}` puts its argument on the diagonal and fills the other entries with zero. Regression tests should inspect every element of a failed result, check residuals on successful inversions, and use the checked entry point to verify the error reason. [Matrix scalar constructor](../matrix/matrix_base.cppm)

The two comparison libraries illustrate why tests must use the M3Lib contract as their oracle for failures. On Windows x64 with GCC 16.2, `float`, and `-O2 -fno-fast-math -ffp-contract=off`, scalar GLM and both scalar and SSE2 DirectXMath returned 16 NaNs for the zero 4×4 matrix. For `diag(0, 1, 1, 1)`, each returned one infinity and 15 NaNs. [GLM 4×4 inverse](https://github.com/g-truc/glm/blob/6f14f4792a0cde5d0cf2c910506724d61cb95834/glm/detail/func_matrix.inl#L388-L445) · [DirectXMath documentation](https://learn.microsoft.com/en-us/windows/win32/api/directxmath/nf-directxmath-xmmatrixinverse)

### 2026-11-21 · Keep integer dot products and define signed input ranges

The maintainer chose to keep the integer `dot` overload and document its supported input range. The first repair will address cancellation cases where an intermediate sum or product would overflow even though the final answer fits. With `M = INT_MAX`, the dot product of `(M, 2, M)` and `(1, 1, -1)` must yield `2` without evaluating the overflowing signed sum `M + 2`. The repair must validate the supported range against an exact reference. [Dot product](vector_math.cppm)

For same-type signed `abs` and unary negation, the planned precondition excludes the minimum value of the result type, whose positive magnitude is unrepresentable. A separately named operation returning an unsigned magnitude can be considered when a caller needs the full range. [Absolute value](common.cppm) · [Vector negation](../vector/operators.cppm)

### 2026-12-09 · Add checked inverse and fix arithmetic range errors

`try_inverse` reports a non-finite input, a zero pivot or a detected range failure. On a range failure, it can retry with a power-of-two factor per input column. If the working matrix is `A * D`, the original inverse is `D * inverse(A * D)`. This addresses both extreme uniform scales and a tiny coefficient divided by a pivot from a much larger column. Ordinary `inverse` fills every entry with quiet NaN on a detected failure.

Integer dot products, cross products and matrix products use unsigned intermediates so cancellation can produce a representable signed result. Vector interpolation shares the scalar implementation. The same-type signed `abs` checks its minimum input through the negation helper. Scalar and vector `clamp` handle reversed bounds consistently. See [numerical domains](../../docs/API.md#numerical-domains).
