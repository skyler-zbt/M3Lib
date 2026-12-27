# Detail Development History

[简体中文](DEV_HISTORY.zh-CN.md) · [Project history](../../docs/DEV_HISTORY.md) · [Division and write-back](../../docs/api/division.md) · [Types and constraints](../../docs/api/types.md)

## Key changes

### 2026-05-13 to 2026-06-05 · Establish the shared implementation layer

The shared `apply` helpers began using the `VectorLike` concept so they could operate on vectors without importing the concrete vector module. `AlignmentTraits` gained an element type parameter to determine natural alignment.

### 2026-06-06 · Check division by zero explicitly

The compilers in use had limited support for contracts in function object templates. `Div` called `std::abort()` on a zero divisor until [December's changes](#2026-12-09--separate-integer-and-floating-point-division).

### 2026-06-19 · Move storage to its owning types

Vector storage moved to the vector module, and the new matrix module defined its own storage. Removing the storage re-export from the shared layer broke an import cycle between storage, concrete types and shared helpers. The shared layer retained the concepts and alignment rules.

### 2026-11-09 · Direct output helpers and division checks

`apply_binary_into` and `apply_scalar_binary_right_into` let [vector operations](../vector/DEV_HISTORY.md#2026-11-09--direct-output-and-compound-assignment) reuse a destination. At the time, the division path checked divisors for zero before writing.

### 2026-11-21 · Plan recoverable integer division

To let callers continue processing a batch after an invalid input, the design proposed returning `std::expected` from `try_divide`. The checks had to cover both zero divisors and quotients outside the element type's range. For example, dividing the minimum signed integer by `-1` exceeds the maximum value of that type. The plan covered both integer division operators and functions that write to an output parameter.

### 2026-11-21 · Use per-component results for floating-point division

The design called for independent component results so that a zero divisor in one component would leave the others usable. A comparison on Windows x64 used GCC 16.2 with floating-point traps masked and fast-math disabled. Dividing `(6, 1, 1, 0)` by `(2, +0, -0, +0)` yielded `(3, +Inf, -Inf, NaN)` in [scalar GLM](https://github.com/g-truc/glm/blob/6f14f4792a0cde5d0cf2c910506724d61cb95834/glm/detail/type_vec4.inl#L758-L786) and in the [scalar and SSE2 implementations of DirectXMath](https://github.com/microsoft/DirectXMath/blob/6ac6a3c51d4d99237656f22486ae5177c14c565d/Inc/DirectXMathVector.inl#L2634-L2668).

### 2026-12-09 · Separate integer and floating-point division

Floating-point division began using native scalar division for each component. The checked integer operations report the first failing index, in column-major order for matrices. `try_divide_into` writes the output vector only after every quotient succeeds. On failure, the destination stays unchanged even if it is also an input. See the [division API](../../docs/api/division.md) and [output tests](../../tests/regression/test_division_output.cpp).

### 2026-12-17 · Check the shapes and calls used by shared helpers

The [shape concepts](concepts.cppm) require compile-time dimensions and arithmetic elements. They accept vectors of length 1–4 and square matrices of order 2–4. A matrix column must meet the vector requirements, match the row count and use the matrix's element type. At the time, the [operation constraints](operations/apply.cppm) also checked that the helper could construct the function object, call it with const operands and convert the result to the element type.

### 2026-12-18 · Reuse scalar math functions for vector components

The [`apply` helpers](operations/apply.cppm) now take a callable by const reference. The constraints check the call and its return type. This lets a lambda capture values such as the interpolation factor in `mix` or the two edges in `smoothstep`.

Vector overloads in [trigonometry](../math/trig.cppm), [powers and logarithms](../math/exp.cppm) and [common functions](../math/common.cppm) reuse the scalar rules. Vector `clamp` checks the bounds once before applying `std::clamp` to each component. Vectors and matrices still share the [basic arithmetic operations](operations/ops.cppm).

### 2026-12-19 · Separate the pointer constraint from public concepts

The `Vec` and `Mat` constructors use the same rule to prevent unintended pointer-to-`bool` conversions. [`c_PointerArgument`](constraints.cppm) moved from [the public concepts](concepts.cppm) to `m3.detail.constraints`. Both type partitions import this module without re-exporting it, so `import m3;` no longer exposes the name.
