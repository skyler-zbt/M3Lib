# M3Lib development history

[简体中文](DEV_HISTORY.zh-CN.md) · [Home](../README.md) · [Current design decisions](CURRENT_DECISIONS.md) · [API reference](API.md) · [Build guide](BUILD.md)

The dates below refer to design decisions, implementation work or test runs. They can differ from commit dates.

## History index

| Area | Topics |
| --- | --- |
| [Vector](../m3/vector/DEV_HISTORY.md) | Vector types, storage layout, indexing, and direct output |
| [Matrix](../m3/matrix/DEV_HISTORY.md) | Matrix storage, indexing, products, and component-wise operations |
| [Quaternion](../m3/quaternion/DEV_HISTORY.md) | Rotation conventions, API, and proposed Transform orientation |
| [Math](../m3/math/DEV_HISTORY.md) | Geometry, common math, transforms, and matrix inversion |
| [Detail](../m3/detail/DEV_HISTORY.md) | Shared type constraints, alignment, and arithmetic helpers |
| [Tests](../tests/DEV_HISTORY.md) | Toolchains, independent imports, regression tests, GLM and DirectXMath comparisons, and benchmarks |

## Project changes

### 2026-05-27 · Add a single module entry point

Added [`m3/m3.cppm`](../m3/m3.cppm) as the entry point for `import m3;`. The first [mcpp configuration](../mcpp.toml) was added in the same commit (`810e4f8`) without a recorded build test.

### 2026-06-19 · Export matrices from the main module

Added square matrix types and exported them from `m3`. Storage moved into the vector and matrix modules. Alignment rules and type constraints remained in `detail`. See the [matrix history](../m3/matrix/DEV_HISTORY.md#2026-06-19--introduce-square-matrices) and [storage changes](../m3/detail/DEV_HISTORY.md#2026-06-19--move-storage-to-its-owning-types).

### 2026-07-07 · Split the Xmake build configuration

Separated project setup in the root configuration from the library target in `m3/` so downstream projects could include `m3/` on its own. See the [project configuration](../xmake.lua) and [library target](../m3/xmake.lua).

### 2026-08-12 · Remove the old CI workflows

Removed the GitHub Actions fast-lane and lint workflows in commit `e98f14d`.

### 2026-10-08 · Separate repository defaults from library requirements

Moved the repository's default architecture and platform toolchain settings into the root configuration. The `M3Lib` target retained the language, module, and link requirements, allowing downstream projects to select their own architecture and toolchain. See the [project configuration](../xmake.lua) and [library target](../m3/xmake.lua).

### 2026-10-10 · Start reorganizing the test suite

Removed the old test sources, disabled their targets, and added a script to fetch a local GLM checkout. See the [test history](../tests/DEV_HISTORY.md#2026-10-10--remove-old-tests-and-introduce-glm).

### 2026-11-09 · Update APIs, builds, and validation

- Updated the matrix API and vector output paths, and added floating-point square matrix inversion. See [matrix operations](../m3/matrix/DEV_HISTORY.md#2026-11-09--separate-linear-algebra-and-component-wise-operations), [direct vector output](../m3/vector/DEV_HISTORY.md#2026-11-09--direct-output-and-compound-assignment), and [matrix inversion](../m3/math/DEV_HISTORY.md#2026-11-09--floating-point-square-matrix-inversion).
- Registered the regression tests again in Xmake and switched mcpp to discovering `tests/test_*.cpp`. The GLM benchmark ran as a separate target. See the [test suite rebuild](../tests/DEV_HISTORY.md#2026-11-09--rebuild-numerical-comparisons-and-regression-tests) and [mcpp configuration](../mcpp.toml).

### 2026-11-09 · Pause Contracts

Commit `4b9303f` disabled the experimental Contracts flags in Debug builds and removed contract annotations. Explicit checks remained in the indexing and arithmetic code.

### 2026-11-15 · Honor toolchain selection and improve constructor portability

- The [root configuration](../xmake.lua) began using platform defaults only when no toolchain was selected. An explicit `--toolchain` took precedence. The Linux option `-B/usr/bin` applied only to GCC.
- The [library target](../m3/xmake.lua) kept `stdc++exp` for GCC and added `c++` for the GNU-style Clang driver. The clang-cl and MSVC branches added no libraries.
- Corrected the vector base class alias, resolved the [ambiguity between scalar and pointer constructors](../m3/vector/DEV_HISTORY.md#2026-11-15--resolve-scalar-and-pointer-constructor-ambiguity) for `{0}` and enabled [constant evaluation of the matrix pointer constructor](../m3/matrix/DEV_HISTORY.md#2026-11-15--enable-constant-evaluation-of-pointer-construction).
- Numerical tests used runtime checks where the standard library could not evaluate `<cmath>` calls at compile time. The functions retained `constexpr` and constructor tests added compile-time checks. The [test history](../tests/DEV_HISTORY.md#2026-11-15--validate-constructors-and-numerical-tests-across-toolchains) lists the Windows x64 results for GCC, CLANG64 Clang, clang-cl and MSVC.

### 2026-11-21 · Prioritize repairs to the CPU math API

The design called for error reporting that lets a batch continue after an invalid input. [Integer division](../m3/detail/DEV_HISTORY.md#2026-11-21--plan-recoverable-integer-division) and [matrix inversion](../m3/math/DEV_HISTORY.md#2026-11-21--plan-a-recoverable-matrix-inverse) were the first two cases. The plan put these changes ahead of quaternion support and called for performance comparisons under the same numerical requirements.

### 2026-12-09 · Repair the CPU math API and library-only build

- Removed automatic compilation database generation from [Xmake](../xmake.lua). It had scanned reference targets even during a library-only build.
- Moved `Qualifier` into `m3` and adopted the `c_` prefix for concepts. The public module stopped re-exporting all of `m3.detail` and the storage base modules. Template constraints rejected cv-qualified elements and unsupported matrix shapes.
- Added `try_divide` and `try_inverse`. Indexing a [temporary vector](api/vector.md#element-access) or [temporary matrix](api/matrix.md#operator-operator) with `operator[]` returned a component or column by value. Matrices gained [bounded column views](api/matrix.md#column_span) and a [packed column-major export](api/matrix.md#to_column_major_array).

### 2026-12-09 · Set the quaternion and Transform design

The [rotation design](../m3/quaternion/DEV_HISTORY.md#2026-12-09--confirm-the-quaternion-conventions-and-scope) used the same composition order as column-vector matrix multiplication. The proposed `Transform` would store a unit quaternion for orientation and use Euler angles for input, editing and display. Commit `235bbb2` on 2026-12-10 included the quaternion operations. It did not include `Transform` or Euler conversions.

### 2026-12-10 · Repair Vec/Mat call paths and package the module interfaces

Scalar compound multiplication of a matrix began using vector multiplication for each column, including the handling of narrow integers. Vector and matrix constructors rejected arrays of unknown bound. See the [regression cases](../tests/DEV_HISTORY.md#2026-12-10--add-constructor-arithmetic-and-rotation-regressions).

mcpp limited the reference header paths to development and benchmark dependencies. Its binary packer placed all interfaces in one directory. The math partitions used distinct filenames to avoid collisions with the type modules. Their names on disk were `vector_math.cppm`, `matrix_math.cppm` and `quaternion_math.cppm`. The module names stayed unchanged.

A Windows MSVC application linked the package, imported `m3` and compared a quaternion rotation with its own GLM 1.0.1 headers. The M3Lib tests used GLM 1.1.0.

### 2026-12-10 · Consider a public release after Transform

The proposal put a public 1.0 release after `Transform`, with feedback from application developers informing later work. No release date was set.

### 2026-12-10 · Follow up on formatting around C++ module imports

In the three-library benchmark, clang-format 23.1.5 moved a header that indirectly imported `std` ahead of the DirectXMath header. The [formatting configuration](../.clang-format) disabled header sorting. Formatting twice preserved the header order in an ordinary translation unit and in the global module fragment of a named module. Clang compiled the module fixture.

The [test adapters](../tests/DEV_HISTORY.md#2026-12-10--prefer-module-imports-in-test-cases) placed the GLM and DirectXMath headers between `module;` and `export module`. Tests and benchmarks imported the adapters. Both Release benchmarks ran on GCC and MSVC. The formatting and module changes were committed on 2026-12-11 as `3ef65cb`.

### 2026-12-10 · Require a manifest-aware mcpp release

The [manifest](../mcpp.toml) raised the minimum mcpp version from 2026.10.31.3 to 2026.11.16.1. The older version rejected `[test].features` during a library-only build with `--strict`. The setting enables the reference modules during test discovery. With 2026.11.16.1 a checkout containing only `m3/` and the manifest built successfully. The default Release package contained all 27 M3Lib module interfaces.

### 2026-12-17 · Clarify the public module boundary

The documented entry point remained `import m3;`. The package included the complete module graph so that consumers could build it. The names of implementation modules remained internal. Type declarations imported their concept and alignment dependencies directly. Examples imported `std` explicitly for standard-library names and structured bindings of arrays.

The build configuration dropped the inactive Contracts flags. Platform-specific CPU affinity code stayed in the benchmark support layer. The [test history](../tests/DEV_HISTORY.md#2026-12-17--cross-toolchain-regressions-and-benchmarks) records the benchmark and MinGW Debug checks.

### 2026-12-18 · Separate matrix inversion paths

For 4×4 `float` matrices at runtime, `inverse` gained a cofactor path with selective residual checks and a fallback to `try_inverse`. Applications needing error details can call `try_inverse` directly. The [math history](../m3/math/DEV_HISTORY.md#2026-12-18--separate-the-optimization-goals-for-matrix-inversion) describes the decision criteria. The [measurements](../tests/DEV_HISTORY.md#2026-12-18--inverse-dispatch) cover throughput, numerical error and cases where the two interfaces disagreed on success.

### 2026-12-18 · Publish a separate build guide

Commit `06ca7f5` added the [build guide](BUILD.md) in English and Chinese. It covered Xmake and mcpp and explained how to match the compiler, ABI, language mode and standard library across module interfaces and consuming code. The Windows GCC example located the installation through `g++.exe` on `PATH`.

### 2026-12-19 · Unify component-wise operations and rename axis-angle construction

Commit `ec2bce5` made vector overloads of common, trigonometric, exponential and logarithmic functions [reuse scalar implementations](../m3/detail/DEV_HISTORY.md#2026-12-18--reuse-scalar-math-functions-for-vector-components). It renamed `try_from_axis_angle` to [`try_quat_from_axis_angle`](../m3/quaternion/DEV_HISTORY.md#2026-12-18--identify-the-quaternion-in-the-axis-angle-function-name) without changing the parameters or error handling. [Regression tests](../tests/DEV_HISTORY.md#2026-12-19--component-wise-operations-and-error-reporting) covered signed zeros, constant evaluation and error precedence.

### 2026-12-19 · Group implementation units by module

The [vector](../m3/vector/vector.cppm) and [matrix](../m3/matrix/matrix.cppm) modules each gained a `:storage` partition and a type partition (`:vec` or `:mat`). The former `m3.vector.vec` and `m3.matrix.mat` modules and their separate storage and base modules were removed. `Vec` and `Mat` now own their storage directly. The shared [arithmetic and component-wise helpers](../m3/detail/detail.cppm) became the `:ops` and `:apply` partitions of `m3.detail`.

Matrix columns still use `Vec`. The matrix type now imports `m3.vector`, so building it also builds the vector operators. Applications can continue to use `import m3;`. The change in module ownership requires rebuilding module artifacts and dependent code.

### 2026-12-21 · Allow a choice of standard library and target architecture

Commit `9542e20` removed the fixed x64 architecture from the [root configuration](../xmake.lua). Xmake now uses the platform default or the architecture specified on the command line. The [library target](../m3/xmake.lua) stopped forcing Clang to link libc++. GCC and MinGW Clang with libstdc++ link `stdc++exp` for `std::println`. A [standalone consumer](../tests/consumer/xmake.lua) inherited the C++26 requirement from the library target and ran the README example. See the [standard library checks](../tests/DEV_HISTORY.md#2026-12-20--numerical-limits-and-standard-library-selection).

### 2026-12-21 · Revise matrix inverse checks and error classification

`inverse` and `try_inverse` began sharing the adjugate calculation and an exact recovery algorithm with bounded workspace. The ordinary function performs additional checks when it detects numerical risk. The checked function also verifies full rank and both orders of multiplication. A zero pivot at working precision alone cannot establish singularity. The [error categories](API.md#inverseerror) distinguish confirmed singularity, result overflow, inconclusive computation and a failed verification. See the [inversion algorithm changes](../m3/math/DEV_HISTORY.md#2026-12-21--inverse-quality-rank-and-failure-classification).

### 2026-12-21 · Switch to the online GLSL specification

Commit `9542e20` removed the bundled GLSL 4.60 PDF. The [API reference](API.md#numerical-domains) links to the online chapter on built-in functions and describes M3Lib's overloads and numerical conventions separately.

### 2026-12-22 · Organize the API reference by purpose

Commit `f21f575` reorganized the English and Chinese [API references](API.md) following the layout of the cppreference mathematics pages. The index groups names by purpose and identifies the exporting modules and namespaces. Topic pages describe declarations, parameters and return values, with notes and examples. Function entries link to the [Errors section](API.md#errors) for error types, meanings, common causes and suggested actions. Internal links now use anchors generated from Markdown headings.

### 2026-12-26 · Standardize C++ formatting

Commit `95733e5` adopted Allman braces with the Microsoft preset in the [formatting configuration](../.clang-format) and removed obsolete, redundant and unrelated language options. The column limit increased from 80 to 100. Blocks, continuations and constructor initializer lists use two spaces. A `requires` clause aligns with its declaration. Wrapped parameter and argument lists use one item per line. Selected matrix initializers retain their row layout. Header and module import order stayed unchanged.

Formatting checks with clang-format 23.1.8 covered 49 C++ files. C++ tokens, preprocessing directives and module imports matched the preceding revision. The same commit updated the default GCC version in the [mcpp manifest](../mcpp.toml) from 16.1.0 to 16.2.0.

### 2026-12-27 · Unify test scripts and reference library updates

Commit `ea3fa84` replaced PowerShell scripts with Python and separated import tests, numerical regressions and benchmarks. The [dependency updater](../tests/scripts/fetch.py) tracks the default branches of GLM and DirectXMath to include upstream fixes and optimizations. The [benchmark runner](../tests/scripts/benchmark.py) records the commits used so that comparisons can be reproduced. See the [test tool changes](../tests/DEV_HISTORY.md#2026-12-27--python-test-tools-and-upstream-references).

### 2026-12-27 · Separate standard library specializations and suspend MSVC compiler support

[Vectors](../m3/vector/DEV_HISTORY.md#2026-12-27--use-standard-range-formatting-for-vectors), [matrices](../m3/matrix/DEV_HISTORY.md#2026-12-27--format-matrices-by-column) and [quaternions](../m3/quaternion/DEV_HISTORY.md#2026-12-27--format-raw-quaternion-coefficients) gained individual `:std_support` interface partitions for standard library specializations. Delegating format parsing to `std::range_formatter` removed the custom parser and explicit exception throwing from the vector formatter.

With only `std` and `m3.matrix` imported, MSVC reported C2027 when the program used the column vector's `std::tuple_size` specialization. An [isolated reproduction](../tests/DEV_HISTORY.md#2026-12-27--msvc-compilation-failure-when-importing-the-matrix-module-alone) showed that `cl.exe` selected the primary template when the specialization was reachable through a non-exported import. The project retained its module boundaries and marked toolchains using `cl.exe` as temporarily unavailable in the [README](../README.md).

### 2026-12-28 · Define responsibilities for ordinary functions, checked functions and applications

The design goal was to provide ordinary functions for routine graphics calculations and add `try_` forms where needed. Ordinary functions produce results directly, preserve the precision and numerical safeguards required in their documented domains, and guard against undefined operations such as division by zero before evaluation. Internal calculations can omit a repeated check when the necessary condition is already established.

Checked functions apply their own success criteria and return a result or a reason for failure in `std::expected`. Both forms can share an algorithm and working precision. Mathematical operations do not explicitly throw exceptions. The application decides whether to skip an object, retry or log a failure. Callers handle exceptions from standard library formatting. See [choosing an interface](API.md#choosing-between-ordinary-and-try_-functions).

### 2026-12-28 · Define ordinary arithmetic results and count pointer inputs

A raw pointer carries no buffer length. [Vectors](../m3/vector/DEV_HISTORY.md#2026-12-28--count-pointer-inputs-and-enable-integer-division) and [matrices](../m3/matrix/DEV_HISTORY.md#2026-12-28--count-input-elements-and-enable-integer-division) switched from pointer-only construction to a pointer and an element count. The caller supplies a valid readable range. The constructor limits the copy to that range and fills any missing components with zeros.

Ordinary integer division now produces a value for each component. The [checked functions](api/division.md#checked-integer-division) report the first error and its location because a substitute value can also be a valid quotient.

[Integer addition, subtraction and multiplication](../m3/detail/DEV_HISTORY.md#2026-12-28--preserve-cancellation-in-integer-arithmetic) retain the low bits so that products and partial sums can cancel even after exceeding the component range. Subsequent [checks of the negation identities](../m3/detail/DEV_HISTORY.md#2026-12-29--verify-integer-negation-identities) established separate boundary behavior for negation and absolute value.

### 2026-12-29 · Document the floating-point environment

The [numerical domains](API.md#numerical-domains) now state the assumptions shared by division, normalization, interpolation and inversion. The caller supplies IEEE 754 arithmetic with round-to-nearest, ties to even, gradual underflow and traps disabled. Treating subnormal inputs as zero can change a divisor or erase a direction. M3Lib leaves the thread's modes unchanged. Operations may set status flags, and some runtime results cannot be computed in constant expressions. See the [regression results](../tests/DEV_HISTORY.md#2026-12-29--verify-integer-and-floating-point-boundaries).
