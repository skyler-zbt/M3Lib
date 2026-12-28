# Matrix development history

[简体中文](DEV_HISTORY.zh-CN.md) · [Project history](../../docs/DEV_HISTORY.md) · [Matrix products and storage](../../docs/API.md#matrix-products-and-storage) · [Matrix inverse](../../docs/API.md#matrix-inverse)

## Key changes

### 2026-06-19 · Introduce square matrices

The first version of `Mat` provided [column-major storage](../detail/DEV_HISTORY.md#2026-06-19--move-storage-to-its-owning-types), element access and arithmetic for square matrices. Rectangular matrices were deferred.

### 2026-11-09 · Correct matrix multiplication indexing

The product at `(c, r)` pairs row `r` of the left matrix with column `c` of the right matrix. Because the column index comes first, each term is `a(k, r) * b(c, k)`. The [implementation](mat_operators.cppm) computes `A *= B` into a temporary before writing back to `A`, so `A *= A` also works. The result length of `Vec * Mat` is the matrix's column count. [Tests](../../tests/regression/test_matrix.cpp) cover noncommuting matrices, both matrix–vector product orders and self-multiplication.

### 2026-11-09 · Separate linear algebra and component-wise operations

Matrix `*` and `*=` retained their usual meaning for composing transformations. The library added `component_multiply` for element-wise multiplication. The former element-wise operations `A / B` and `A /= B` became `component_divide(A, B)` and `A = component_divide(A, B)` for matrices. Division by a scalar remained available. At the time, `component_divide` called `std::abort()` on either sign of zero. The [December change](../detail/DEV_HISTORY.md#2026-12-09--separate-integer-and-floating-point-division) introduced distinct [integer and floating-point rules](../../docs/API.md#division-and-write-back).

For square matrices, [GLM](https://github.com/g-truc/glm/blob/6f14f4792a0cde5d0cf2c910506724d61cb95834/glm/detail/type_mat4x4.inl#L247-L252) implements `A /= B` as `A *= inverse(B)`. M3Lib exposes [inversion separately](../math/DEV_HISTORY.md#2026-11-09--floating-point-square-matrix-inversion), as does [DirectXMath](https://learn.microsoft.com/en-us/windows/win32/api/directxmath/nf-directxmath-xmmatrixinverse). Callers can compute the inverse once and choose which side to multiply it on.

### 2026-11-15 · Enable constant evaluation of pointer construction

The pointer constructor became `constexpr`, allowing a constant array to be copied in column-major order during constant evaluation. At the time, `Mat` and its base class `MatrixBase` restricted this overload to pointers convertible to `const T*`. Arrays, `T*` and `const T*` still worked. Objects with only a user-defined conversion to a pointer no longer matched. The change resolved `Mat3<float>{0}` in favor of scalar construction. The [Boolean diagonal case](#2026-12-17--reject-mismatched-pointers-as-boolean-diagonals) needed a separate fix.

### 2026-11-21 · Propose a packed column-major export

The former matrix `value_ptr()` pointed into the scalar array of the first column. Each [column](matrix_storage.cppm) owns a distinct array, and alignment may add padding after its last component. Even without padding, that first array does not span the remaining columns. The proposed export copied element `(c, r)` to offset `c * R + r` in a single array for C APIs. A shader buffer may require a different column stride.

A Windows x64 comparison used GCC 16.2 with `-O3 -march=x86-64 -mtune=generic -fno-fast-math -ffp-contract=off`. For the default `float` types, the compiler emitted identical instructions for flat and column-vector storage when reading `Mat3` element `(2, 1)`, multiplying `Mat3` or `Mat4` by a vector, and multiplying two `Mat4` matrices. The instructions differed for the product of two `Mat3` matrices. Instruction sequences alone do not establish a performance difference.

Column assignment was another constraint. If subscripting returned a `std::span`, `m[c] = other[c]` would reassign the view without copying the components. The [singular-matrix test](../../tests/regression/test_inverse.cpp) relies on that expression copying a column.

### 2026-12-09 · Provide bounded column views and packed export

The [matrix implementation](mat.cppm) kept vector columns and replaced matrix `value_ptr()` with two operations. `column_span(c)` borrows one column from an lvalue, and `to_column_major_array()` copies all elements without padding. Accessing a column or element of a temporary returns a value.

### 2026-12-10 · Avoid signed overflow in scalar compound multiplication

On systems with 32-bit `int`, multiplying two `uint16_t` operands can overflow after integer promotion. [Matrix `*=` with a scalar](mat_operators.cppm) now applies the [vector operator](../vector/operators.cppm) to each column, using unsigned intermediates. The [regression test](../../tests/regression/test_matrix.cpp) checks that multiplying a `uint16_t` diagonal of 65,535 by 65,535 gives 1 on the diagonal.

Arrays of unknown bound were also excluded from construction. This prevents an array such as `extern bool data[]` from selecting a scalar overload when its length is unavailable.

### 2026-12-17 · Reject mismatched pointers as Boolean diagonals

A non-null `int*` could convert to `true` and initialize a Boolean identity matrix. `MatrixBase` began rejecting incompatible raw pointers and member pointers in this overload set. Boolean buffers, Boolean scalars and `{0}` remained valid inputs at the time. See the [constructor tests](../../tests/regression/test_arithmetic.cpp).

### 2026-12-19 · Move matrix construction and access into Mat

[`Mat`](mat.cppm) took over construction, indexing, column views and packed export from `MatrixBase`. The base class was removed. `Mat` now holds a private [`MatrixStorage`](matrix_storage.cppm) member containing an array of `Vec` columns. For an lvalue matrix, `m[c]` still returns a reference to the stored column.

### 2026-12-27 · Format matrices by column

The [`m3.matrix:std_support` partition](std_support.cppm) imports [`m3.matrix:mat`](mat.cppm) and uses a non-exported import of `m3.vector` to reuse the [vector formatter](../vector/std_support.cppm). The [matrix example](../../docs/api/matrix.md#exporting-a-matrix-in-column-major-order) shows how to bind and format a column with only `std` and `m3.matrix` imported.

The matrix formatter passes a read-only span of column vectors to `std::range_formatter`. The `cols` prefix identifies the column order in output such as `cols[[1, 2], [3, 4]]`. Alignment padding never appears in the output.

With MSVC 19.52, the [independent import test](../../tests/DEV_HISTORY.md#2026-12-27--msvc-compilation-failure-when-importing-the-matrix-module-alone) failed to compile when it queried the column vector's tuple traits.

### 2026-12-28 · Count input elements and enable integer division

In [`Mat{ptr, count}`](mat.cppm), `count` gives the number of readable scalars. The constructor copies up to `C * R` elements in column-major order, skipping alignment padding. It fills the unused part of the last column and any missing columns with zeros. A null pointer or a nonpositive count yields a zero matrix.

[Matrix operators](mat_operators.cppm) now support scalar `/` and `/=` and element-wise `component_divide` for non-Boolean integers. Matrix-by-matrix `/` remains unavailable. The [checked component quotient](../../docs/api/division.md#try_component_divide) reports the first error at index `column * R + row`. Compound addition and subtraction now use the same low-bit arithmetic as their value-returning forms.
