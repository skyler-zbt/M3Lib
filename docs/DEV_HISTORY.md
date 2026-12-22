# M3Lib development history

[简体中文](DEV_HISTORY.zh-CN.md) · [Home](../README.md) · [API reference](API.md) · [Build guide](BUILD.md)

The dates below refer to design decisions, implementation work or test runs. They can differ from commit dates.

## History index

| Area | Topics |
| --- | --- |
| [Vector](../m3/vector/DEV_HISTORY.md) | Vector types, storage layout, indexing, and direct output |
| [Matrix](../m3/matrix/DEV_HISTORY.md) | Matrix storage, indexing, products, and component-wise operations |
| [Quaternion](../m3/quaternion/DEV_HISTORY.md) | Rotation conventions, API, and proposed Transform orientation |
| [Math](../m3/math/DEV_HISTORY.md) | Geometry, common math, transforms, and matrix inversion |
| [Detail](../m3/detail/DEV_HISTORY.md) | Shared type constraints, alignment, and arithmetic helpers |
| [Tests](../tests/DEV_HISTORY.md) | GLM comparisons, termination cases, regression tests, and benchmarks |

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

### 2026-12-19 · Group implementation units by module

The [vector](../m3/vector/vector.cppm) and [matrix](../m3/matrix/matrix.cppm) modules each gained a `:storage` partition and a type partition (`:vec` or `:mat`). The former `m3.vector.vec` and `m3.matrix.mat` modules and their separate storage and base modules were removed. `Vec` and `Mat` now own their storage directly. The shared [arithmetic and component-wise helpers](../m3/detail/detail.cppm) became the `:ops` and `:apply` partitions of `m3.detail`.

Matrix columns still use `Vec`. The matrix type now imports `m3.vector`, so building it also builds the vector operators. Applications can continue to use `import m3;`. The change in module ownership requires rebuilding module artifacts and dependent code.
