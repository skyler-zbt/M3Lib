# Detail Development History

## Key changes

### 2026-05-13 to 2026-06-05 · Establish the shared implementation layer

Introduced `detail` to isolate implementation details. Generalized `apply` to work with `VectorLike` and removed its direct import of the concrete `Vec` module. Made `AlignmentTraits` take the element type so it can express natural alignment.

### 2026-06-06 · Check division by zero explicitly

Compiler support for propagating Contracts in function object templates was limited at the time. Added an explicit denominator check in `Div` that calls `std::abort()` on zero.

### 2026-06-19 · Move storage to its owning types

Moved vector storage to `vector`, defined matrix storage in `matrix`, and removed the re-export of the old storage module from `detail`. This broke the import cycle between storage, the concrete types, and the shared layer. The shared layer continued to provide alignment and concepts.

### 2026-11-09 · Direct output helpers and division checks

Added `apply_binary_into` and `apply_scalar_binary_right_into`. The division path checks denominators before applying `/` and writing the output. Vector division that returns a value also uses these helpers. The tests cover aliasing, very small denominators, and termination on a zero denominator. See the [vector development history](../vector/DEV_HISTORY.md#2026-11-09--direct-output-and-compound-assignment) and the [division output tests](../../tests/test_division_output.cpp).

### 2026-11-21 · Plan recoverable integer division

The review selected a named integer division operation returning `std::expected` so a caller can handle a bad component while processing a batch. The proposed spelling is `try_divide`. The checked path must detect a zero divisor and a quotient outside the result type's range before evaluating the division. For example, dividing the minimum signed value by `-1` passes a zero-divisor check but cannot produce a value of the same signed type. The existing division helper still terminates on zero. [Division helper](operations/ops.cppm)

The maintainer chose to migrate the existing integer `/`, `/=`, and output-parameter calls in the same release. M3Lib has yet to publish its first stable release. The migration guide should show how an in-place caller checks the result before writing it back.

### 2026-11-21 · Use per-component results for floating-point division

The maintainer selected GLM and DirectXMath as the models for ordinary floating-point division. On supported IEEE floating-point configurations with traps masked, each component will produce its own result. A finite nonzero numerator divided by signed zero yields an infinity with the quotient's sign, and zero divided by zero yields NaN. A zero in one denominator component allows the remaining components to complete normally. This applies to vector division, matrix division by a scalar, and the named component-wise matrix operation.

On Windows x64 with GCC 16.2, traps masked and fast-math disabled, dividing `(6, 1, 1, 0)` by `(2, +0, -0, +0)` gave `(3, +Inf, -Inf, NaN)` in scalar GLM and both scalar and SSE2 DirectXMath. This case also exercises the sign of zero in the denominator. [GLM vector division](https://github.com/g-truc/glm/blob/6f14f4792a0cde5d0cf2c910506724d61cb95834/glm/detail/type_vec4.inl#L758-L786) · [DirectXMath vector division](https://github.com/microsoft/DirectXMath/blob/6ac6a3c51d4d99237656f22486ae5177c14c565d/Inc/DirectXMathVector.inl#L2634-L2668)

### 2026-12-09 · Separate integer and floating-point division

Floating division now evaluates each scalar division directly. Named integer division returns the first invalid denominator or unrepresentable quotient through `std::expected`. Vector output is assigned only after every quotient succeeds. Matrix diagnostics carry a column-major coefficient index. See the [migration guide](../../docs/API.md#division-and-write-back).
