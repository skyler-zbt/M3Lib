# Matrix Development History

## Key changes

### 2026-06-19 · Introduce square matrices

Introduced `Mat` with column-major storage, accessors, and basic arithmetic. The initial implementation covered square matrices and deferred rectangular support. The maintainer still needs to confirm the scope of future support. See the [rationale for moving storage](../detail/DEV_HISTORY.md#2026-06-19--move-storage-to-its-owning-types).

### 2026-11-09 · Correct matrix multiplication indexing

Result element `(c, r)` is the dot product of row `r` of the left matrix and column `c` of the right matrix. The implementation sums `a(k, r) * b(c, k)`, and `*=` reuses the matrix product. The `Vec * Mat` signature now uses the column count as the result dimension. Regression tests cover noncommuting products, vector products on both sides, and `A *= A`. See the [multiplication implementation](mat_operators.cppm) and [matrix tests](../../tests/test_matrix.cpp).

### 2026-11-09 · Separate linear algebra and component-wise operations

Retained matrix products `*` and `*=`, as well as matrix division by a scalar. The former matrix `/` and `/=` operators performed component-wise division. Their replacements are `component_divide(A, B)` and `A = component_divide(A, B)`, respectively. `component_divide` checks all denominators before calculating the result and terminates the process on either positive or negative zero.

A review of other math libraries and graphics APIs led to keeping the linear algebra multiplication semantics commonly used in graphics. Matrix products compose graphics transformations, and inverse matrices undo invertible transformations. `component_multiply()` and `component_divide()` provide the separate element-wise operations.

For square matrices, GLM evaluates `A / B` as `A * inverse(B)`, which hides the cost of inversion at the call site. Following DirectXMath, M3Lib exposes inversion as a separate function. Callers choose when to compute the inverse and whether to use `A * inverse(B)` or `inverse(B) * A`. [Inversion implementation history](../math/DEV_HISTORY.md#2026-11-09--floating-point-square-matrix-inversion) · [GLM square matrix division](https://github.com/g-truc/glm/blob/6f14f4792a0cde5d0cf2c910506724d61cb95834/glm/detail/type_mat4x4.inl#L247-L252) · [DirectXMath `XMMatrixInverse`](https://learn.microsoft.com/en-us/windows/win32/api/directxmath/nf-directxmath-xmmatrixinverse)

### 2026-11-15 · Enable constant evaluation of pointer construction

Added `constexpr` to both the declaration and definition of the `MatrixBase` pointer constructor. This completes the constant-evaluation path through `Mat`, allowing a matrix to be constructed from a constant array at compile time while retaining the existing column-major copy order. See the [base constructor](matrix_base.cppm), [public constructor](mat.cppm), and [constructor regression tests](../../tests/test_arithmetic.cpp).

Constrained pointer constructors in both `MatrixBase` and `Mat` to pointer types convertible to `const T*`. This removes the ambiguity between scalar and pointer overloads for expressions such as `Mat3<float>{0}`. Arrays, `T*`, and `const T*` remain accepted; objects that only provide a user-defined conversion to a pointer no longer match.

### 2026-11-21 · Propose a packed column-major export

The review traced `Mat::value_ptr()` to the scalar array inside the first column vector. Each column owns a separate array, and an aligned column may have tail padding. A caller that needs all `C * R` scalars therefore needs an explicit export. The proposal copies element `(c, r)` to offset `c * R + r` in one scalar array. This gives a C API a well-defined range to read. A shader buffer with its own matrix stride requires packing for that declared layout. [Matrix storage](matrix_storage.cppm) · [Pointer access](matrix_base.cppm)

The review compared the existing column vectors with a flat column-major scalar array under GCC 16.2 on Windows x64 (`-O3 -march=x86-64 -mtune=generic -fno-fast-math -ffp-contract=off`). For the default float types, reading element (2, 1) of a Mat3, multiplying a Mat3 or Mat4 by a vector, and multiplying two Mat4s produced identical instructions to the corresponding flat implementation. Mat3 matrix multiplication produced different instructions. A flat array would offer a single scalar range for the whole matrix, but would change how the API borrows and assigns columns. In particular, assigning one standard span to another would leave the destination column's elements untouched in the existing singular-matrix fixture. [Current column constraint](../detail/concepts.cppm) · [Column assignment fixture](../../tests/test_inverse.cpp)

### 2026-12-09 · Provide bounded column views and packed export

Replaced matrix `value_ptr()` with `column_span(c)` for an lvalue borrow and `to_column_major_array()` for a packed copy. Each column is still a vector object and `m[c] = other[c]` copies its components. Temporary matrices return columns and scalar elements by value. The array export traverses coefficients by column and excludes column padding for every qualifier. [Matrix products and storage](../../docs/API.md#matrix-products-and-storage)
