# M3Lib development history

This record covers project-wide changes to structure, builds, and validation. The individual histories describe API, implementation, and testing decisions in more detail.

## History index

| Area | Topics |
| --- | --- |
| [Vector](../m3/vector/DEV_HISTORY.md) | Vector types, storage layout, indexing, and direct output |
| [Matrix](../m3/matrix/DEV_HISTORY.md) | Matrix storage, indexing, products, and component-wise operations |
| [Quaternion](../m3/quaternion/DEV_HISTORY.md) | Rotation conventions, API, and Transform orientation |
| [Math](../m3/math/DEV_HISTORY.md) | Geometry, common math, transforms, and matrix inversion |
| [Detail](../m3/detail/DEV_HISTORY.md) | Shared type constraints, alignment, and arithmetic helpers |
| [Tests](../tests/DEV_HISTORY.md) | GLM comparisons, termination cases, regression tests, and benchmarks |

## Naming conventions

- Use `PascalCase` for types and `snake_case` for functions, parameters, and local variables.
- Prefix non-static data members with `m_` and use `snake_case`, as in `m_storage`, `m_columns`, and `m_data`.
- Public static metadata keeps its established names, including `dimension`, `columns`, and `rows`.
- Use `c_` followed by a PascalCase name for project-defined C++ concepts, such as `c_VectorLike`. The prefix identifies a compile-time constraint. Standard library concepts keep their standard names.

## Project changes

### 2026-05-27 · Add a single module entry point

Added `m3/m3.cppm` as the entry point for `import m3;` and added an optional mcpp build configuration. See the [module entry point](../m3/m3.cppm) and [mcpp configuration](../mcpp.toml).

### 2026-06-19 · Export matrices from the main module

Added square matrix types and exported them from `m3`. Vectors and matrices own their storage implementations, with shared alignment rules and type constraints in `detail`. See the [matrix history](../m3/matrix/DEV_HISTORY.md#2026-06-19--introduce-square-matrices) and [storage changes](../m3/detail/DEV_HISTORY.md#2026-06-19--move-storage-to-its-owning-types).

### 2026-07-07 · Split the xmake build configuration

Separated project setup in the root configuration from the library target in `m3/` so downstream projects could include `m3/` on its own. See the [project configuration](../xmake.lua) and [library target](../m3/xmake.lua).

### 2026-08-12 · Remove the old CI workflows

Removed the GitHub Actions fast-lane and lint workflows pending the redesign of the test suite and CI setup.

### 2026-10-08 · Separate repository defaults from library requirements

Moved the repository's default architecture and platform toolchain settings into the root configuration. The `M3Lib` target carries the language, module, and link requirements, allowing downstream projects to select their own architecture and toolchain. See the [project configuration](../xmake.lua) and [library target](../m3/xmake.lua).

### 2026-10-10 · Start reorganizing the test suite

Removed the old test sources, disabled their targets, and added a script to fetch a local GLM checkout. See the [test history](../tests/DEV_HISTORY.md#2026-10-10--remove-old-tests-and-introduce-glm).

### 2026-11-09 · Update APIs, builds, and validation

- Updated the matrix API and vector output paths, and added floating-point square matrix inversion. See [matrix operations](../m3/matrix/DEV_HISTORY.md#2026-11-09--separate-linear-algebra-and-component-wise-operations), [direct vector output](../m3/vector/DEV_HISTORY.md#2026-11-09--direct-output-and-compound-assignment), and [matrix inversion](../m3/math/DEV_HISTORY.md#2026-11-09--floating-point-square-matrix-inversion).
- Registered the regression tests again in xmake and switched mcpp to discovering `tests/test_*.cpp`. The GLM benchmark runs as a separate target. See the [test suite rebuild](../tests/DEV_HISTORY.md#2026-11-09--rebuild-numerical-comparisons-and-regression-tests) and [mcpp configuration](../mcpp.toml).

### 2026-11-09 · Pause Contracts

Commented out the `pre(...)` annotations on vector and matrix indexing, `Div`, `clamp`, and `smoothstep`, along with the corresponding xmake and mcpp flags. The feature's place in the final standard was uncertain. Explicit checks still handle out-of-bounds indexing, zero divisors in `Div`, and reversed bounds in vector `clamp`. Reassess the decision once the final standard settles the inclusion and specification of Contracts. See the [xmake library configuration](../m3/xmake.lua) and [mcpp configuration](../mcpp.toml).

WG21 voted to add Contracts to the C++ working draft in February 2025 through P2900R14. Contracts were included in the C++26 Draft International Standard (DIS) submitted for ballot. In October 2026, the DIS failed the ballot as a whole. German representative Andreas Fertig reported that some national bodies raised concerns about the maturity of Contracts. As of 2026-11-09, the ISO project page recorded voting as closed at stage 40.60. [WG21 minutes N5007](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2025/n5007.pdf) · [WG21 paper P4433R0](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2026/p4433r0.pdf) · [Fertig's ballot account](https://andreasfertig.com/blog/2026/11/cpp26-dis-failed-how-does-cpp-survive/) · [ISO project status](https://www.iso.org/standard/91179.html)

### 2026-11-15 · Honor toolchain selection and improve constructor portability

- Changed the repository defaults to apply only when no toolchain is configured, allowing Xmake's `--toolchain` option to select the compiler. Default selection now follows the target platform, and the Linux `-B/usr/bin` option applies only to GCC. See the [project configuration](../xmake.lua).
- Kept compiler-specific requirements on the library target: GCC retains `stdc++exp`, Clang's GNU-style driver links libc++, and clang-cl and MSVC have separate branches for future settings. See the [library target configuration](../m3/xmake.lua).
- Corrected the vector base class alias, removed the scalar/pointer ambiguity in `{0}` construction, and enabled constant evaluation through the matrix pointer constructor. See the [vector history](../m3/vector/DEV_HISTORY.md#2026-11-15--resolve-scalar-and-pointer-constructor-ambiguity) and [matrix history](../m3/matrix/DEV_HISTORY.md#2026-11-15--enable-constant-evaluation-of-pointer-construction).
- Adjusted numerical tests that required unavailable `<cmath>` constant evaluation, while retaining `constexpr` on library functions and adding constructor compile-time regressions. Validated the resulting code with GCC, CLANG64 Clang, clang-cl, and MSVC on Windows x64. See the [test changes and validation](../tests/DEV_HISTORY.md#2026-11-15--validate-constructors-and-numerical-tests-across-toolchains).

### 2026-11-21 · Prioritize repairs to the CPU math API

The next iteration prioritizes repairs to the existing CPU graphics math operations and measures their performance under the same numerical requirements. A caller processing a batch must be able to handle a bad input and continue with the next object. The design allows early breaking API changes with documented migration paths. The first applications are [checked integer division](../m3/detail/DEV_HISTORY.md#2026-11-21--plan-recoverable-integer-division) and [checked matrix inversion](../m3/math/DEV_HISTORY.md#2026-11-21--plan-a-recoverable-matrix-inverse).

Quaternion implementation will begin after all confirmed issues from this review have been fixed and their regression tests pass. The [quaternion history](../m3/quaternion/DEV_HISTORY.md) records the earlier scope and the proposed first rotation cases.

### 2026-12-09 · Repair the CPU math API and library-only build

- Removed automatic compilation database generation from the repository build. It scanned reference targets even during a library-only build. Developers and benchmark scripts now request the relevant database explicitly. The bilingual README includes the external application configuration and the Windows CLANG64 platform selection.
- Moved `Qualifier` to `m3`, applied the project concept naming convention, and removed the blanket re-export of `m3.detail` and the storage base modules. Type constraints now reject cv-qualified elements and unsupported matrix shapes at template selection.
- Landed the checked division and inverse APIs, made scalar and column access safe on temporaries, and added a packed matrix export. See the [API guide](API.md) for breaking changes and the [test history](../tests/DEV_HISTORY.md) for validation.

### 2026-12-09 · Set the quaternion and Transform design

The first quaternion API follows the library's column-vector multiplication order. A later `Transform` will store its orientation as a unit quaternion. Euler angles will serve as input and as an editing and display representation. The first increment establishes the quaternion operations that both features will use. See the [confirmed conventions and scope](../m3/quaternion/DEV_HISTORY.md#2026-12-09--confirm-the-quaternion-conventions-and-scope).

### 2026-12-10 · Repair Vec/Mat call paths and package the module interfaces

Matrix compound multiplication by a scalar now reuses vector multiplication for each column, including its narrow-integer arithmetic. Vector and matrix constructors reject arrays with an unknown bound. Callers can publish the bound or explicitly pass a pointer after checking the available length. See the [constructor contract](API.md#types-access-and-lifetime) and the [regression cases](../tests/DEV_HISTORY.md#2026-12-10--add-regressions-from-the-baseline-review).

mcpp loads the reference header paths through a development or benchmark dependency. Its binary packer places all interfaces in one directory, so the vector, matrix and quaternion math partition files now use the names `vector_math.cppm`, `matrix_math.cppm` and `quaternion_math.cppm`. The partitions retain their module names. A Windows MSVC project linked the packaged library, imported `m3` and verified a quaternion rotation against its own GLM 1.0.1 headers. M3Lib's tests used GLM 1.1.0.

### 2026-12-10 · Plan the public 1.0 release after Transform

The maintainer plans to release M3Lib 1.0 after `Transform` is implemented. The aim is to let people try the library in their own projects and use their feedback to guide the remaining features.

Before publishing 1.0, set up the GitHub contribution workflow and walk through it with the maintainer from the beginning. Use a small change to practice creating a branch, opening a pull request, reading GitHub Actions build and test results, responding to review, and merging. The release walkthrough should also cover publishing the version and how users can report their experience through issues.

### 2026-12-10 · Follow up on formatting around C++ module imports

In the three-library benchmark, clang-format 23.1.5 moved a header that transitively imported `std` ahead of the DirectXMath header. Header sorting is now disabled so that formatting preserves the order chosen by the author. A two-pass check preserved the original adjacent includes in an ordinary translation unit and the header order in a named module's global module fragment. Clang compiled the module fixture. [Formatting configuration](../.clang-format)

The GLM and DirectXMath test modules configure and include their vendor headers between `module;` and `export module`. Tests and benchmarks import those modules. Both Release benchmarks compiled and ran on GCC and MSVC. [Three-library benchmark](../tests/benchmark_threeway.cpp) · [Test module validation](../tests/DEV_HISTORY.md#2026-12-10--prefer-module-imports-in-test-cases)

mcpp 2026.11.16.1 is now the minimum version for the project manifest. Its `[test].features` setting enables the reference modules during test discovery. The previous minimum, 2026.10.31.3, rejected the new key during a library-only build with `--strict`. With 2026.11.16.1 a checkout containing only `m3/` and the manifest built successfully, and the default Release package contained all 27 M3 module interfaces. [mcpp configuration](../mcpp.toml)
