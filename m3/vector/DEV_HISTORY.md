# Vector Development History

[简体中文](DEV_HISTORY.zh-CN.md) · [Project history](../../docs/DEV_HISTORY.md) · [Type requirements and alignment](../../docs/api/types.md) · [Vectors](../../docs/api/vector.md)

## Key changes

### 2026-05-12 · Introduce layered vector types

The initial design separated the vector interface from storage to leave room for possible SIMD implementations.

### 2026-06-01 to 2026-06-07 · Construction, layout, and bounds checks

In a bounds test with GCC 16.1.0, UBSan reported a violated `[[assume]]` before the runtime guard could handle an invalid index. Moving the guard ahead of the assumption made the invalid index reach `std::abort()` first. The [current subscript operator](vec.cppm) checks the index explicitly and no longer uses `[[assume]]`.

The vector type gained support for structured bindings and a diagnostic for construction from a vector of a different dimension. The default qualifier changed from `aligned_high` to `aligned_none`, giving vectors the natural alignment of their element type.

### 2026-06-19 to 2026-07-10 · Move storage and add GLSL-style aliases

[Moving storage](../detail/DEV_HISTORY.md#2026-06-19--move-storage-to-its-owning-types) put `VectorStorage` in the vector module. GLSL-style aliases `vec2`, `vec3`, `vec4` and `ivec2`, `ivec3`, `ivec4` were added for `float` and `int` vectors.

### 2026-11-09 · Direct output and compound assignment

A local analysis dated 2026-10-28 examined batched addition of aligned three-component `float` vectors in a GCC 16.2 Release build. The notes describe stack temporaries, padding handling and whole-object copies in the assembly. They report lower time per object with direct component writes for that workload. The original report is missing from the repository, as are the workload and configuration of an earlier GLM comparison. Neither record provides a reproducible performance baseline.

The `*_into` operations allowed callers to supply a destination and wrote only the vector's components. Compound assignment reused the [output helpers](../detail/DEV_HISTORY.md#2026-11-09--direct-output-helpers-and-division-checks). In December, [checked integer division](../detail/DEV_HISTORY.md#2026-12-09--separate-integer-and-floating-point-division) began deferring output until all quotients succeeded.

### 2026-11-15 · Resolve scalar and pointer constructor ambiguity

The pointer overload began requiring a pointer type convertible to `const T*`. This let `Vec<3, float>{0}` select scalar construction and excluded objects offering only a user-defined pointer conversion. The [Boolean scalar overload](#2026-12-17--reject-pointer-values-as-boolean-components) needed a separate fix.

The generic base alias was corrected to `VectorBase<L, T, Q>` for MSVC. The cross-dimension constructor kept its `= delete` declaration.

### 2026-11-21 · Retain array storage and writable component aliases

Coordinate, color and texture names refer to the same elements. A write through `v.r()` is visible through `v.x()`, `v.s()` and `v[0]`. The design retained [array storage](vector_storage.cppm) and [named accessors](vec.cppm) so that all naming conventions stay usable at once. A `std::variant` would have only one active alternative at a time.

### 2026-12-09 · Preserve component aliases and bound vector borrows

Subscripts and named accessors kept references for lvalues and began returning copies for rvalues. `value_ptr()` became available only on lvalues. Constructors for arrays of known bound and fixed-extent `std::span` arguments check the size at compile time. The vector module also began exporting the tuple and `std::formatter` specializations. Formatting requires `std::formattable<T, char>`.

### 2026-12-10 · Reject arrays of unknown bound

The [constructors](vec.cppm) began rejecting arrays of unknown bound because their length cannot be checked at compile time. The pointer-only overload then required at least `L` readable elements. [Adding an element count](#2026-12-28--count-pointer-inputs-and-enable-integer-division) later allowed shorter buffers.

### 2026-12-17 · Reject pointer values as Boolean components

When a pointer failed to match the buffer overload, the scalar overload could convert a non-null pointer to `true`. [Single-argument construction](vec.cppm) began rejecting incompatible raw pointers and member pointers as Boolean values. At the time, it still accepted `bool*` and `const bool*` as buffer inputs and `{0}` as a scalar. The component constructors also rejected direct pointer and array arguments for Boolean components. The checks inspect the argument types and do not cover user-defined conversions. See the [constructor tests](../../tests/regression/test_arithmetic.cpp).

### 2026-12-19 · Move vector construction and access into Vec

[`Vec`](vec.cppm) was the only class template in the library that inherited from `VectorBase`. It took over the constructors, subscripting and `value_ptr()` when the base class was removed. [`VectorStorage`](vector_storage.cppm) remains responsible for array alignment and zero initialization. The storage member is now private to `Vec`.

### 2026-12-27 · Use standard range formatting for vectors

The [`m3.vector:std_support` partition](std_support.cppm) groups the `std::tuple_size`, `std::tuple_element` and `std::formatter` specializations. It imports [`m3.vector:vec`](vec.cppm), which still defines `Vec` and the `m3::get` overloads.

The vector formatter now passes a read-only span of the `L` components to `std::range_formatter`. The standard library parses both the vector and component specifications and reports invalid runtime formats with `std::format_error`. Numeric vectors keep their default output. Character components now appear in quotes by default. See the [format examples](../../docs/api/vector.md#stdformatter).

### 2026-12-28 · Count pointer inputs and enable integer division

[`Vec`](vec.cppm) replaced `Vec{ptr}` with `Vec{ptr, count}`. It copies at most `L` readable elements and zero-fills the rest. A null pointer or a nonpositive count yields a zero vector. The [pointer constraint](../detail/constraints.cppm) excludes Boolean counts and keeps arrays on the overload that checks their extent at compile time.

The [division operators](operators.cppm) and `divide_into` now accept non-Boolean integers. For example, `ivec3{8, 6, 9} / ivec3{2, 0, 3}` gives `[4, 0, 3]`. Ordinary output may alias either input. On failure, [`try_divide_into`](../../docs/api/division.md#try_divide_into) reports the first failing component and leaves the output unchanged.
