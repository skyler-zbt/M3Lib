# M3Lib current design decisions

[简体中文](CURRENT_DECISIONS.zh-CN.md) · [Home](../README.md) · [API reference](API.md) · [Development history](DEV_HISTORY.md)

M3Lib targets CPU graphics calculations in game engines and real-time rendering. This document records the choices, reasons and trade-offs that guide design and review. The API reference lists available interfaces. A separate section covers decisions that still need implementation.

**Added complexity must address a real need and deliver a verifiable benefit.** First check the published mathematical, numerical and safety requirements. Then compare ease of use, runtime and build costs, and maintainability. Investigate the cause of a counterexample and prefer a simple solution that handles the whole class of cases.

- [API design](#api-design)
- [Mathematical conventions and numerical trade-offs](#mathematical-conventions-and-numerical-trade-offs)
- [Modules and storage](#modules-and-storage)
- [Implementation and validation](#implementation-and-validation)
- [Documentation and comments](#documentation-and-comments)
- [Decisions awaiting implementation](#decisions-awaiting-implementation)

## API design

### Ordinary and checked functions

Every public mathematical operation must have an ordinary form. Callers who can meet its input requirements can compose expressions directly with operators or functions. Matching a checked operation to an ordinary one requires the same operand types, mathematical operation and output destination. For example, `normalize(v)` for vectors cannot normalize a quaternion.

Provide a `try_` form when the caller needs to act on success or distinguish failure causes. Both forms can share an algorithm, working precision and validated intermediate results to avoid repeating work. Keep routine calculations efficient. Numerical risk and the cost of verification determine whether the ordinary form needs additional checks.

| Interface | Library responsibility | Caller responsibility |
| --- | --- | --- |
| Ordinary | Preserve numerical quality within the documented domain. Guard against unsafe evaluation and invalid access before producing the specified result. | Use the result directly. Choose the checked form when a substitute value could be mistaken for a valid result. |
| Checked | Define verifiable success criteria. Return an accepted result or a specific reason for failure through `std::expected`. | Use the returned value or the updated output on success. The application decides whether to retry, skip an object or log a failure. |

Success depends on the operation. [Integer division](api/division.md#division-operators) checks the divisor and the range of the quotient. [Axis-angle construction](api/rotation.md#try_quat_from_axis_angle) validates the axis and angle without separately checking rotation error for very large angles. [Matrix inversion](api/matrix.md#try_inverse) must also verify the quality of an approximation. An inconclusive computation and a proven input error require distinct diagnoses.

### Errors and side effects

- Both forms must avoid undefined behavior. Checking a result after an out-of-bounds access or division by zero would be too late.
- M3Lib does not explicitly throw exceptions. Value types such as `std::optional`, `std::expected` and `std::variant` can represent different outcomes. Declare `noexcept` according to each function's behavior. The caller handles `std::format_error` from standard library formatting. See [Error handling](API.md#error-handling).
- Handle numerical failures locally where possible so that the application can continue processing other objects. Ordinary subscripts accept runtime integer indices. An invalid index has no valid target reference, so bounds guards currently call `std::abort()`. The project has [paused use of C++ Contracts](DEV_HISTORY.md#2026-11-09--pause-contracts).
- Output functions specify whether the destination may alias an input. `try_divide_into` waits for every quotient to succeed before writing. On failure the original data remains available.

## Mathematical conventions and numerical trade-offs

### Vectors, matrices and rotations

- **Products and division.** Vector multiplication is component-wise. Use `dot` for an inner product. Between matrices, `*` denotes matrix multiplication. Use `component_multiply` and `component_divide` for entrywise operations. A matrix can be divided by a scalar. Calling inversion explicitly keeps its cost visible in expressions that might otherwise use `A / B`. [Matrix operator design](../m3/matrix/DEV_HISTORY.md#2026-11-09--separate-linear-algebra-and-component-wise-operations)
- **Composition order.** Matrices use column-major storage. Both `m[c][r]` and `m(c, r)` take the column first. Transforms act on column vectors, so `A * B * v` applies `B` first. Explicit `v * M` treats the vector as a row on the left.
- **Rotations.** Use right-handed active rotations, radians and `(x, y, z, w)` coefficient order. A positive quarter turn about +Z takes +X to +Y. Quaternion multiplication uses the Hamilton product. Unit quaternions compose in the same order as matrices. Multiplication preserves the computed coefficients. Callers normalize when needed. [Rotation conventions](api/rotation.md#rotation-conventions)
- **Points and directions.** Homogeneous multiplication uses `w = 1` for points and `w = 0` for directions, so translation affects only points. Keep the full four-component product to inspect the resulting `w` or obtain clip coordinates. [Homogeneous transforms](api/rotation.md#homogeneous-transforms)

### Integer and floating-point arithmetic

| Operation | Decision | Rationale |
| --- | --- | --- |
| Non-Boolean integer addition, subtraction, multiplication and negation | Keep the low bits up to the component width. Negating the signed minimum leaves it unchanged. | Products or partial sums can cancel after exceeding the component range. [Saturating at each step can destroy that cancellation](../m3/detail/DEV_HISTORY.md#2026-12-28--preserve-cancellation-in-integer-arithmetic). |
| Integer absolute value and ordinary division | Taking the absolute value of the signed minimum or dividing it by `-1` yields the signed maximum. A zero divisor yields zero in that component. | The first two mathematical results exceed the positive limit. Zero and the maximum can also be valid quotients. Use the [corresponding checked operation](api/division.md#division-operators) to detect failure. |
| Floating-point division | Handle both signs of zero in the divisor before built-in division. Zero or NaN divided by zero yields NaN. Any other value divided by zero yields infinity with the sign determined by both operands. Handle infinity divided by infinity separately during constant evaluation. | One invalid quotient leaves other components usable. Internal paths can omit repeated checks for a proven nonzero divisor. [Division implementation](../m3/detail/DEV_HISTORY.md#2026-12-29--limit-runtime-division-checks-to-zero-divisors) |
| Extrema and signs | `min`, `max` and `sign` propagate NaN. For zeros of opposite signs, `min` chooses negative zero and `max` chooses positive zero. Floating-point `abs` maps both zeros to positive zero. | Swapping the arguments of either extremum operation preserves the sign of the resulting zero. |
| Clamping and transitions | `clamp` accepts bounds in either order. `smoothstep` preserves direction, calls `step` for equal finite endpoints and returns NaN for an infinite endpoint. All three propagate NaN. | Clamping needs an interval. A transition needs a direction as well. Evaluating a reverse transition from its start avoids subtracting a near-one value from one. [Special values and reversed intervals](../m3/math/DEV_HISTORY.md#2026-12-28--define-special-values-and-reversed-intervals) |
| Interpolation | [`lerp`](api/common.md#lerp) currently follows `mix`. Equal finite endpoints retain their value for any finite weight. | For distinct endpoints, rounding the products and sum can place an interpolated value slightly outside the endpoint interval. |

The caller supplies the [floating-point environment](API.md#numerical-domains) with IEEE 754 arithmetic, round-to-nearest with ties to even, gradual underflow and traps disabled. The library leaves the thread's modes unchanged. Operations may set floating-point status flags. A NaN result specifies only the category. Its sign and payload may vary.

### Precision and performance

Prefer component precision for routine graphics calculations. Choose scaling, wider intermediates or additional checks according to the effect of an error on the result. For instance, normalizing a tiny spurious cross product turns rounding error into an incorrect unit normal. The sign of the refraction discriminant determines whether total internal reflection occurs. [Numerical considerations in geometry](../m3/math/DEV_HISTORY.md#2026-12-17--stabilize-floating-point-geometry)

For a finite floating-point vector whose sum of squares is too large or too small, `length` rescales the vector, using a power of two near the upper limit of the type. [`normalize`](api/geometry.md#normalize) can scale by the largest component magnitude to find a unit direction even when the original length exceeds the component range. It returns zero for a zero vector and NaN in every component if any input component is non-finite.

Both inversion functions reject rank-deficient candidates. `inverse` automatically rechecks candidates at numerical risk and recomputes them when needed. Success in `try_inverse` requires a finite, full-rank result that meets the entrywise residual bounds on both sides. The two functions share inversion and recovery algorithms. Rounding and success may differ for extreme inputs. An internal regression goal is for ordinary inversion to succeed whenever checked inversion succeeds. [Inversion checks](../m3/math/DEV_HISTORY.md#2026-12-21--inverse-quality-rank-and-failure-classification)

## Modules and storage

- **Module boundaries.** `import m3;` provides the full public interface. Types and operators live in their owning modules. Partitions of `m3.math` group mathematical functions by purpose. `m3.division` provides the division error types shared by vectors and matrices. Import internal constraints without re-exporting them to keep implementation names private. [Module organization](DEV_HISTORY.md#2026-12-19--group-implementation-units-by-module)
- **Standard library integration.** Tuple traits and formatter specializations live in the corresponding type module's `:std_support` partition. `std::range_formatter` parses the format specification. Vectors print components, matrices print columns and quaternions print raw coefficients. Test specializations with independent imports because importing the full library can hide dependency problems.
- **Types and shared operations.** `Vec` and `Mat` own private storage that handles arrays, alignment and zero initialization. [`c_VectorLike` and `c_MatrixLike`](api/types.md#c_vectorlike-c_matrixlike) describe type and access requirements. External types need no library base class. Test generic compatibility by instantiating actual calls and checking references and value categories. Functions that explicitly take `Vec` or `Mat` still require that type.
- **Matrix columns.** Storing each column as a `Vec` lets `m[c]` return a column reference for an lvalue matrix. Building `m3.matrix` depends on all of `m3.vector`, including its operators. The matrix module does not re-export the vector module, so importing it alone does not make the name `m3::Vec` visible. Columns may have trailing padding. Use [`to_column_major_array()`](api/matrix.md#to_column_major_array) for contiguous scalars.
- **Component-wise operations.** `m3.detail:ops` holds arithmetic shared by vectors and matrices. `m3.detail:apply` handles traversal and output. Trigonometric and exponential functions remain public functions whose vector overloads reuse scalar semantics. `sin(v)` treats each component as an angle in radians. [Component-wise implementation](../m3/detail/DEV_HISTORY.md#2026-12-18--reuse-scalar-math-functions-for-vector-components)
- **Construction and borrowing.** Passing an undersized array or fixed-extent `span` directly fails at compile time. Raw pointers require an explicit readable element count. The caller guarantees that the range remains valid during the copy. The pointer constructor fills missing components with zeros. A null pointer or nonpositive count produces a zero object. Subscripting returns references for lvalues and copies for temporaries to avoid borrowing destroyed storage. [Vector construction](api/vector.md#vecvec) · [Matrix construction](api/matrix.md#matmat)
- **Shader interoperability.** Follow GLSL names, argument order and mathematical meaning where practical. Each function specifies its own special values and boundary behavior. `Qualifier` controls CPU alignment. Check member offsets, matrix column strides and array strides when passing data to shaders.

## Implementation and validation

Use standard C++26, named modules and `import std;` without compiler extensions. Choose working precision from the properties of the actual types. Do not assume that `long double` has more precision than `double`. Keep `constexpr` on operations suitable for constant evaluation while allowing runtime inputs. Consumers choose their build system, toolchain and target architecture. [Build guide](BUILD.md)

Follow [`.editorconfig`](../.editorconfig) for file formatting and [`.clang-format`](../.clang-format) for C++ sources and complete API examples. Use Allman braces, two-space indentation and `requires` clauses aligned with their declarations. Preserve header and module import order when formatting.

- **Regression testing.** Windows and Linux share the same [Python test scripts](../tests/README.md). Validation targets for major changes include GCC, Clang and MSVC. See the [README](../README.md) for current availability. For each compiler and standard library combination, distinguish passes, failures, skips and tests not run. Keep temporary builds, experiments and validation materials in separate task directories under `build/`.
- **Performance and accuracy.** When comparing implementations of the same operation, identify differences in input ranges, safety checks and accuracy requirements. Measure batch throughput separately from dependent-chain latency. Bitwise comparisons help detect changes. The library makes no uniform guarantee of bitwise agreement or a fixed ULP bound. Preserve existing guarantees during optimization and keep tests strong enough to expose regressions.
- **Reference libraries.** Use GLM and DirectXMath only for tests and [benchmarks](../tests/benchmarks/README.md). Track their upstream default branches and record the exact revisions, compiler, standard library and build flags to reproduce a comparison.

## Documentation and comments

| Document | Scope and style |
| --- | --- |
| README and build guide | Keep the project purpose, a minimal example and documentation links on the home page. Put environment requirements and portable commands in the build guide. Avoid personal installation paths. |
| [API reference](API.md) | Follow the categorized contents of the cppreference mathematics pages. Identify the exporting module and namespace. Include declarations, parameters, preconditions, effects, return values, error handling, notes and examples as applicable. Put equivalent expressions in notes and verify equivalence in tests. |
| [Errors](API.md#errors) | Group error types, meanings, common causes and suggested actions. Topic pages retain the type declarations. Function entries state the failure conditions and link to the relevant error. |
| Current design decisions | Keep the active decision, scope and confirmed reasons under each topic. Replace a superseded rule in place to avoid conflicting guidance. |
| [Development history](DEV_HISTORY.md) | Date changes and record their evidence and effects. Keep cross-module decisions in the project history, component details in their own histories and validation scope, results, skips and known limitations in the [test history](../tests/DEV_HISTORY.md). |

For examples of contents and synopsis layouts, see the cppreference pages for [linear algebra](https://en.cppreference.com/cpp/numeric/linalg), [mathematical functions](https://en.cppreference.com/cpp/numeric/math), [special functions](https://en.cppreference.com/cpp/numeric/special_functions) and [`<cmath>`](https://en.cppreference.com/cpp/header/cmath).

Keep contents, headings, examples and links in sync across English and Chinese pages. Use anchors generated from Markdown headings and check internal references after renaming them. Compile and run each complete example independently and check its output. State behavior and conditions directly. Use specific dates in development histories. Confirm uncertain design motivations with the maintainer before documenting them.

Once a decision takes effect, move its entry from the section below to the relevant topic, update the API reference and record the implementation and validation results in the development history. Keep alternatives under evaluation in experiment reports.

Write new or revised API comments in Doxygen format before the declaration. Use `@brief`, `@tparam`, `@param`, `@return` and `@pre` as needed. Describe boundary behavior that matters to callers. Implementation comments explain conditions and reasons that are hard to infer from the expression alone.

## Decisions awaiting implementation

| Agreed direction | Details still open |
| --- | --- |
| Provide ordinary quaternion normalization and axis-angle construction alongside the existing checked forms. | Ordinary results for zero norms, zero axes and non-finite inputs. |
| Provide checked floating-point division for vector pairs, vector or matrix division by a scalar, entrywise matrix division and vector quotient output. | Error categories, precedence within a component and handling of a nonzero quotient that rounds to zero. |
| Store [`Transform` orientation](../m3/quaternion/DEV_HISTORY.md#2026-12-09--confirm-quaternion-storage-for-future-transform-orientation) as a unit quaternion. Use Euler angles for input, editing and display. | Euler axis order, reference axes, output ranges and singular orientations. |
| Use the existing right-handed, column-vector conventions for basic cameras and projection matrices. | Camera direction, depth range and how to support reversed Z and an infinite far plane. |
| Plan for standard C++ SIMD acceleration with `std::simd`, preserving public storage, reference and numerical guarantees. | Which operations benefit from parallelism within one vector and which benefit from batching across objects. |
| Support data exchange between the CPU and shaders. | Target buffer layouts, transfer types and conversion interfaces. |
