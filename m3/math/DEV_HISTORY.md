# Math development history

[简体中文](DEV_HISTORY.zh-CN.md) · [API reference](../../docs/API.md) · [Project history](../../docs/DEV_HISTORY.md)

## Key changes

### 2026-06-01 to 2026-07-10 · Split and expand math functions

The first module split separated geometry from common math functions. Later additions included trigonometric and exponential functions and transformations of points and directions. Component-wise vector functions follow the scalar rules, including rounding the quotient down in `mod`.

### 2026-11-09 · Correct intermediate calculations for extreme inputs

- Integer `length` widens components before squaring. Integer `distance` computes the difference in unsigned arithmetic before conversion so that adjacent large integers stay distinct.
- The floating-point fallback for `length` originally used repeated calls to `hypot`. [The December 17 change](#2026-12-17--stabilize-floating-point-geometry) revised the handling of finite vectors. `normalize` already scaled the components to avoid an unrepresentable norm.
- `smoothstep` checks endpoints first. When the interval width risks overflowing the component type, it halves the input and both endpoints before subtracting. Scalar and vector `mod` share a fallback for extreme inputs.

### 2026-11-09 · Floating-point square matrix inversion

The original Gauss–Jordan implementation used partial pivoting and fixed-size storage. It terminated the process on a zero pivot, non-finite input or a non-finite intermediate result. [The December 9 change](#2026-12-09--add-checked-inverse-and-fix-arithmetic-range-errors) replaced that failure policy.

### 2026-11-21 · Plan a recoverable matrix inverse

When picking objects in an editor, a caller may want to skip an object with zero scale and continue the search. The proposed `std::expected` interface distinguished non-finite input, a zero pivot and a range failure. Overflow alone cannot establish singularity.

The proposal also specified quiet NaNs in **every** element on failure of the value-returning function. Passing a NaN to the [scalar matrix constructor](../matrix/mat.cppm) would leave zeros off the diagonal, which could be mistaken for valid coefficients.

A Windows x64 experiment used GCC 16.2, `float` and `-O2 -fno-fast-math -ffp-contract=off`. Scalar GLM and both scalar and SSE2 DirectXMath produced 16 NaNs for the zero 4×4 matrix. For `diag(0, 1, 1, 1)`, each produced one infinity and 15 NaNs. The [failure tests](../../tests/regression/test_inverse.cpp) check M3Lib's own policy. For comparison, see [GLM's implementation](https://github.com/g-truc/glm/blob/6f14f4792a0cde5d0cf2c910506724d61cb95834/glm/detail/func_matrix.inl#L388-L445) and [XMMatrixInverse](https://learn.microsoft.com/en-us/windows/win32/api/directxmath/nf-directxmath-xmmatrixinverse).

### 2026-11-21 · Checked projection proposal

A proposed projection function would return `std::optional` for callers that only need to know whether a finite projected point exists. The proposal remains unimplemented. [`transform_point`](transform.cppm) returns the unscaled transformed xyz coordinates when the homogeneous coordinate w is zero.

### 2026-11-21 · Keep integer dot products and define signed input ranges

Intermediate terms in an integer dot product can cancel even when a partial sum overflows. With `M = INT_MAX`, the dot product of `(M, 2, M)` and `(1, 1, -1)` is 2 even though `M + 2` exceeds the range of `int`. At the time, signed `abs` and unary negation excluded the minimum signed value because its magnitude could not fit in the same type.

### 2026-12-09 · Add checked inverse and fix arithmetic range errors

[`try_inverse`](matrix_math.cppm) initially reported three errors, `non_finite_input`, `zero_pivot` and `out_of_range`. Only a range failure can trigger a retry with a separate power-of-two scale for each column. For a diagonal scaling matrix D, the original inverse is `D * inverse(A * D)`. The value-returning `inverse` adopted the all-NaN failure result.

Integer dot, cross and matrix products began using unsigned intermediates to preserve cancellation. Scalar and vector interpolation began sharing one implementation. Signed `abs` reused the negation guard, and both `clamp` overloads handled reversed bounds consistently.

### 2026-12-17 · Recheck matrix inverses after cancellation

Rounding during pivot row normalization can produce a nonzero pivot for exactly dependent rows. Even a one-sided identity check can pass. A second elimination using cross multiplication still missed dependent rows with large integer coefficients.

For an N×N input A and candidate inverse X, `N² max|Aij| max|Xij|` bounds the product of their infinity norms. When this bound times machine epsilon reaches one, [the elimination routine](matrix_math.cppm) checks both `I - AX` and `I - XA`. Large translations alone can trigger the check. A non-finite residual or an infinity norm of at least one in either order gives the new error `unreliable_result`. In exact arithmetic a norm below one would imply invertibility. Rounding and selective checking limit what success can guarantee.

The residual calculation uses `double` for `float`, since binary64 holds exact products of binary32 coefficients. Other types use `long double`. On MSVC 19.52, both `long double` and `double` have 53 significand bits. Product and sum rounding hid exact dependencies in eight [sampled matrices](../../tests/DEV_HISTORY.md#2026-12-17--cross-toolchain-regressions-and-benchmarks). When the accumulator offers no extra precision, the residual calculation compensates summation errors and recovers product errors. It uses `std::fma` at runtime and splits the operands during constant evaluation because support for constant evaluation of `std::fma` varied across the tested standard libraries. Compensation leaves the elimination, the trigger and the tolerance unchanged.

A nonzero subnormal quotient or product can lose precision before later elimination amplifies the error. For subnormal quotients in the left half of the augmented matrix and subnormal products below the pivot row, the routine checks whether reversing the operation recovers the original coefficient. A failed check reports a range error and can trigger the scaled retry. [Tests](../../tests/regression/test_inverse.cpp) check the analytical inverse and both multiplication orders for unequal column scales, as well as dependent rows and columns and a one-ULP separation.

Separate Clang and MSVC runs each enumerated all 1,185,921 two-by-two matrices with integer entries from −16 to 16. For both `float` and `double`, the result status agreed with the exact integer determinant on every input, including all 10,881 singular matrices. This finite grid cannot establish complete singularity detection.

### 2026-12-17 · Stabilize floating-point geometry

- [Common math](common.cppm) rounds the product before subtraction in `mod`, and [geometry](vector_math.cppm) compares the two rounded products before subtraction in `cross`. Fusing a multiplication with the subtraction had changed the `float` result of `mod(2²⁵, 3)` from zero to −1 and produced a nonzero normal for parallel vectors. The `fmod` fallback includes the rounded overflow boundary. For equal finite endpoints and a finite interpolation factor, `mix` and `lerp` preserve the endpoint.
- If the sum of squares is outside the normal range, the length calculation rescales finite vectors by the largest absolute component. Four minimum positive subnormals yield a norm of two subnormal units. Reflection subtracts the projection twice to avoid doubling a large coefficient first.
- Refraction preserves the incident vector for equal refractive indices on the front face. With `d = dot(N, I)`, the usual `float` calculation uses `k = (1 - eta)(1 + eta) + (eta d)²`. For `eta < 1`, this avoids subtracting nearly equal terms. For `eta > 1`, the sensitivity of the square root grows roughly as `eta² / sqrt(k)` near the critical angle. For `1 < eta < 4` with `abs(k) ≤ (eta² / 16)²`, or for `eta ≥ 4`, the function switches to `double`. The guard selects the precision. The sign of the recomputed discriminant determines whether total internal reflection occurs. The fallback separates tangential and normal components. Near normal incidence, if the cosine rounds to unit magnitude, the remaining tangential component determines whether transmission is possible.
- [Point projection](transform.cppm) can recompute a non-finite homogeneous product at runtime when a type with sufficient exponent range exists and w is nonzero. Intermediate range limits still apply. [Geometry tests](../../tests/regression/test_geometry.cpp) cover a scaled identity and the zero-w fallback.

### 2026-12-17 · Preserve angle precision

In the tested CLANG64 libc++ 23.1.5 headers, `pi_v<long double>` was initialized from an unsuffixed literal. Half of that value differed from the result of `atan2(1.L, 0.L)` by about 6.13 × 10⁻¹⁷. [Angle conversions](trig.cppm) now share a `long double` literal and convert it to the component type. Independent hexadecimal half-turn checks retain the `long double` tolerance.

### 2026-12-17 · Keep routine graphics paths in component precision

A spurious nonzero cross product can become a false unit normal after normalization. A wrong discriminant sign can switch between transmission and total reflection. These cases motivated targeted checks. Routine lighting, length and projection operations keep the caller's component type. Separate helpers handle extreme norms and attempt to recover overflowing homogeneous products. The [test history](../../tests/DEV_HISTORY.md#2026-12-17--cross-toolchain-regressions-and-benchmarks) records the measurements and their limits.

### 2026-12-18 · Separate the optimization goals for matrix inversion

`inverse` targets throughput for routine graphics transforms. `try_inverse` prioritizes recoverable failures and numerical range. The [tests](../../tests/regression/test_inverse.cpp) compare each entry point independently with reference values.

A 4×4 `float` prototype checked both residuals of a fast cofactor inverse. All 4,096 transforms with translation components in [−10,000, 10,000) passed without a second inversion. Near singularity, the same check accepted candidates with substantial forward error. In one example, every entry in the 3×3 linear block was 1 except the first two diagonal entries, which were `1 + 3 × 2⁻¹³`. Transforming (1, 0, −1) and applying the candidate inverse gave (1.125, 0, −1.125) even though both residual norms were 0.25. This led to a separate check for large translations with a well-conditioned linear block.

At translation ranges of ±10⁷ and ±10⁸, a prototype returned finite results for 357 and 23 inputs respectively that pivoted elimination rejected. The [two interfaces](../../docs/api/matrix.md#inverse) can round differently and may disagree on success for extreme inputs. Callers that handle failures should use the result of `try_inverse` directly.

At runtime, [`inverse`](matrix_math.cppm) can use a cofactor expansion for 4×4 binary32 matrices when `double` has at least 53 significand bits. It checks column scales before computing minors, then screens the normalized determinant, the finiteness of the result and coefficient growth. For an affine transform with linear block L and translation t, it preserves the exact bottom row `(0, 0, 0, 1)` and computes `−L⁻¹t` after division to avoid underflow in translation cofactors. When translation alone triggers a recheck, both product orders must pass, including the translation terms. An unsuitable candidate falls back to `try_inverse`. Other matrix sizes, component types and constant evaluation continue to use pivoted elimination.

In the [benchmark of the implemented algorithm](../../tests/DEV_HISTORY.md#2026-12-18--inverse-dispatch), the same translation ranges yielded 407 and 31 additional finite results relative to the previous wrapper around `try_inverse`. At ±10⁸, 4,051 of 4,096 candidates required a second inversion. The benchmark also records the cost of falling back on near-singular inputs. These figures depend on the input distribution.

### 2026-12-20 · Interpolation, constant evaluation and small cofactors

The scalar `mod` and `smoothstep` now accept explicitly specified const floating types. Vector `smoothstep` checks the shared interval once. For ordinary widths, it clamps each input before subtraction and division. This order avoids overflowing the ratio when a large input lies outside a narrow interval. Extreme widths still use the scaled scalar calculation.

For `length`, `distance` and `normalize`, constant evaluation now tries the same order of squaring and accumulation as the runtime path. Conservative bounds guard each multiply and add. Scaling remains necessary near overflow and for very small sums. Fused operations and the choice of path can still change rounding.

The largest entry in a column can hide a much smaller term. In the 4×4 `float` inverse, a cofactor could underflow even when division by the determinant would produce a representable result. For matrices that pass the column scale checks, a nonzero magnitude below 2⁻³⁰ now selects `double` for the cofactors, including the affine translation. This avoids rounding the inverse linear block to `float` before computing that translation. Both precisions retain the exact affine bottom row and the existing checks. With large translations, rounding can change which candidates pass both residual tests.

### 2026-12-20 · Inverse cancellation and the upper limit of a norm

Rounding two nearly equal products can turn an exact zero into a nonzero projective divisor or erase a small inverse translation. The runtime 4×4 `float` inverse now recomputes selected cofactors from the input entries, retaining the low parts of the products and sums. After successful pivoting, `try_inverse` can also refine the inverse image of the origin. A replacement must pass both residual checks.

For a floating vector with a component at least half the maximum finite magnitude, `length` and `distance` now scale by a power of two. Near the upper limit, the calculation uses a wider sum for `float` or compensates for rounding in the sum of squares and the square root for the other floating types.

### 2026-12-21 · Inverse quality, rank and failure classification

[Both inverse functions](matrix_math.cppm) share the adjugate calculation and recovery code. Binary32 cofactors use double precision. Cancellation in a minor can trigger recomputation from the input. The inverse translation is computed before the linear block is rounded. The ordinary function can return early using component error estimates and a norm bound. The checked function verifies both products at the scale of their individual terms and establishes full rank separately. Verification accounts for proven underflow in final rounding.

A zero working pivot cannot establish singularity. An intermediate overflow cannot establish overflow of the exact inverse. The two elimination passes and origin refinement were removed. Bounded integer arithmetic supports exact minors and nearest-even division across the exponent ranges of binary32 and binary64. Wider formats can exceed the workspace.

[`InverseError`](../../docs/API.md#inverseerror) no longer has `zero_pivot` or `out_of_range`. Callers should distinguish confirmed `singular` and `result_overflow` from `numerical_failure` and `unreliable_result`. Non-finite input still takes precedence.

### 2026-12-28 · Define special values and reversed intervals

[Common functions](common.cppm) propagate NaN through `min`, `max`, `clamp`, `step` and `sign`. For zeros of opposite signs, `min` selects negative zero and `max` selects positive zero in either argument order. Floating-point `abs` maps both zeros to positive zero. `clamp` accepts bounds in either order and preserves the sample's sign on a zero tie.

`smoothstep` uses the signed interval width to preserve the transition direction. For `smoothstep(0.f, -1.f, -0x1p-20f)`, subtracting the forward curve from one gave zero in binary32. Computing from the specified start gave approximately 2.72848 × 10⁻¹². Equal finite endpoints select `step`. An infinite endpoint gives NaN.

`fract` and `mod` return NaN for non-finite operands. `mod` also returns NaN for a zero divisor and can use `std::fmod` to avoid an overflowing quotient. [`inversesqrt`](exp.cppm) maps signed zeros to infinities of the same sign and positive infinity to positive zero. [`normalize`](vector_math.cppm) returns zero for a zero vector and fills the result with NaNs if any component is non-finite.

### 2026-12-29 · Separate absolute value from negation and reuse nonzero divisors

The magnitude of the signed minimum exceeds the component type's range. [`abs`](common.cppm) kept its saturated result, the signed maximum, when [integer negation](../detail/DEV_HISTORY.md#2026-12-29--verify-integer-negation-identities) switched to retaining the low bits. The two operations now handle this input independently.

When the sum of squares is a positive normal number, [`normalize`](vector_math.cppm) divides directly by its square root. Before scaling by the largest absolute component, `length` and `normalize` establish that it is finite and positive. Dividing by it makes at least one component exactly `+1` or `-1`. The scaled norm is therefore nonzero, so normalization can omit a second divisor check.
