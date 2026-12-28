# Test development history

[简体中文](DEV_HISTORY.zh-CN.md) · [Testing guide](README.md) · [Benchmarks](benchmarks/README.md) · [Project history](../docs/DEV_HISTORY.md)

Entries describe the work and measurements on the dates shown. Commits may be later. One test program can perform thousands of checks across types, alignment modes and individual components. Counts reflect the tests and toolchains available at the time.

## Key changes

### 2026-06-01 · Split tests by module

The original vector test file was split into tests for vectors, mathematical functions and C++ language features.

### 2026-06-06 to 2026-07-07 · Early termination tests

Early tests used `fork` and `waitpid` to check whether out-of-bounds access and division by zero terminated a child process. The dependency on POSIX process APIs led to the removal of those tests. Dedicated Contracts cases and CI builds then covered contract violations.

### 2026-10-10 · Remove old tests and introduce GLM

The old test sources were removed and their targets disabled. A [setup script](scripts/fetch.py) fetched GLM into `tests/third_party/glm` for reference calculations.

### 2026-10-31 · Validate matrix operations and inversion

The history recorded in `4b9303f` attributes these figures to the README and testing guide of 31 October. The repository does not include the original report or logs.

- Debug and Release each completed 320,957 numerical checks with zero failures. All 35 Xmake cases behaved as expected in each mode.
- mcpp 2026.10.31.3 with GCC 16.2.0 on Windows passed seven numerical cases in each of `dev` and `release`. An external script also verified 28 termination cases in each configuration.
- The local run completed 71 performance comparisons against GLM. On that workload, the initial `inverse` implementation took longer than GLM.

### 2026-11-09 · Rebuild numerical comparisons and regression tests

- The numerical suites covered arithmetic, matrices, inversion, geometry, common math, transcendental functions and division with output parameters. GLM's matrix `/` multiplies by an inverse, so the [matrix tests](regression/test_matrix.cpp) constructed the component-wise reference by dividing GLM vectors one column at a time. The [inversion tests](regression/test_inverse.cpp) compared results with GLM and checked how closely both `AX` and `XA` approached the identity for an input `A` and its computed inverse `X`. See the [matrix interface history](../m3/matrix/DEV_HISTORY.md#2026-11-09--separate-linear-algebra-and-component-wise-operations).
- The restored termination tests ran in separate processes. [Xmake](xmake.lua) initially treated them as expected failures, then switched to [signal-based checks](#2026-12-09--verify-the-cpu-math-api-repairs). The [mcpp script](scripts/guards.py) first verified startup and argument forwarding using invalid arguments. It then checked the exit code of each termination case.
- Running [GLM benchmarks](scripts/benchmark.py) separately kept concurrent tests from affecting the timings. Xmake provided a Release target named `benchmark_glm`. [mcpp](../mcpp.toml) enabled it through the `benchmark` feature.

### 2026-11-09 · Check Windows Clang compatibility

- A manual Windows build of the `std` and `m3` modules used Clang 23.1.4 with libstdc++ from UCRT64 GCC 16.2. The example and five of seven numerical suites ran successfully. The common math and geometry suites failed to compile because the toolchain could not evaluate the required `<cmath>` calls at compile time.
- MINGW64 Clang 23.1.5 with libc++ ran four of seven suites. The inversion suite also required unsupported constant evaluation.
- clang-cl inherited the `stdc++exp` dependency and failed to link. Restricting that dependency to GCC in the [library configuration](../m3/xmake.lua) allowed the external example to run with both compilers.

### 2026-11-15 · Validate constructors and numerical tests across toolchains

Seven local result declarations in the [common math](regression/test_common_math.cpp), [geometry](regression/test_geometry.cpp) and [inversion](regression/test_inverse.cpp) tests changed from `constexpr` to `const`. Those declarations required constant evaluation through `<cmath>` calls that the tested Clang and MSVC toolchains could not provide. The library functions kept their `constexpr` declarations. Those tests establish runtime behavior only.

The [arithmetic tests](regression/test_arithmetic.cpp) added constructor checks for 84 combinations covering vector dimensions 1–4, square matrices of order 2–4, `int`, `float`, `double` and all four alignment modes. The `static_assert` checks covered literal `{0}` initialization, arrays, pointers to mutable and const elements, and column-major matrix construction. These regressions exercise the [vector](../m3/vector/DEV_HISTORY.md#2026-11-15--resolve-scalar-and-pointer-constructor-ambiguity) and [matrix](../m3/matrix/DEV_HISTORY.md#2026-11-15--enable-constant-evaluation-of-pointer-construction) constructor fixes.

The library built and all seven numerical programs and constructor assertions passed on Windows x64 with Xmake and the project's C++26 setting.

| Toolchain | Standard library | Modes |
| --- | --- | --- |
| MSYS2 UCRT64 GCC 16.2.0 | libstdc++ | Debug, Release |
| MSYS2 CLANG64 Clang 23.1.5 | libc++ | Debug |
| Visual Studio clang-cl 22.1.3 | MSVC STL 14.51 | Debug |
| MSVC 19.51.36260 | MSVC STL 14.51 | Release |

GCC and CLANG64 completed 320,957 numerical checks per configuration. The MSVC STL configurations completed 319,973, with existing tests explicitly skipping reference calculations requiring greater `long double` range or precision. All reported zero numerical failures.

GCC Debug, CLANG64 Debug, clang-cl Debug and MSVC Release completed all 35 Xmake cases under the `should_fail` rules. The 28 expected terminations were not independently checked for exact CRT exit status.

Abort dialogs interrupted the full GCC Release run. All seven numerical programs passed when run separately without termination-test arguments. The full suite remained unverified in that configuration. A [later signal handler](#2026-12-09--verify-the-cpu-math-api-repairs) exits in the child process.

### 2026-12-09 · Verify the CPU math API repairs

#### Correctness and process controls

Signed-zero comparisons began requiring both exact zero and the expected sign. A child-process handler for `SIGABRT` returned exit status 0 on observing the signal. An ordinary return from the operation under test failed the case. Unknown arguments returned 2. Numerical tests covered recoverable errors, including preservation of the destination after failed integer division. Inversion tests checked the all-NaN result on failure, error reasons, extreme column scales and rounding at the constant-evaluation range limit.

Windows x64 validation used Xmake 3.1.2 and the C++26 build configuration. Each configuration ran nine numerical or comparison programs and nine guard cases.

| Toolchain | Modes | Xmake cases passed | Runtime assertions per mode |
| --- | --- | ---: | ---: |
| UCRT64 GCC 16.2.0 | Debug, Release | 18/18 | 378,450 |
| CLANG64 Clang 23.1.5 with libc++ | Debug | 18/18 | 378,450 |
| MSVC 19.51.36260 with MSVC STL | Release | 18/18 | 377,474 |

The MSVC STL reference tests skipped cases that require wider `long double` range or precision. GCC built the static library in a copy with both reference checkouts absent. Independent applications on GCC, CLANG64 and MSVC compiled, linked and ran through `import m3`. See the [testing guide](README.md).

mcpp 2026.11.18.1 with GCC 16.2.0 in offline mode passed all nine programs and 378,450 assertions in both `dev` and `release`. In each profile, the [guard script](scripts/guards.py) separately verified nine expected signals and confirmed that three invalid argument lists each produced exit code 2.

The reference checkout helpers reproduced GLM `6f14f4792a0cde5d0cf2c910506724d61cb95834` and DirectXMath `6ac6a3c51d4d99237656f22486ae5177c14c565d` from local Git mirrors. They also rejected a mismatched existing checkout and preserved its untracked files.

#### Benchmark runs

The comparison scripts completed 71 M3/GLM cases with `-Count 128 -Samples 5 -MinSampleMs 1` and 44 three-library cases with `-Count 128 -Samples 6 -MinSampleMs 1`. Both exported their target compilation databases, build and test logs, per-sample timings and environment summaries. The two-library script rejected even sample counts before configuring Xmake.

The Release three-library benchmark ran all 44 cases twice on the same Windows x64 GCC 16.2 system. It used `-O3`, default packed floats, 4,096 objects per batch, logical CPU 2, the scalar reference backends, and a 12 ms calibration target. The values below are the medians across 24 samples in nanoseconds per object. Inputs and result checks were outside the measured loop.

| Case | M3 | GLM | DirectXMath |
| --- | ---: | ---: | ---: |
| vec4/divide | 0.593 | 0.593 | 0.593 |
| mat4/component_divide | 2.347 | 2.351 | 2.332 |
| mat4/inverse | 93.621 | 5.779 | 13.206 |

M3 and GLM generated the same vector loads, packed division and store for Vec4 division. Compared with an earlier run at matching repetition counts, M3 took 0.593 ns per Vec4 division (previously 2.166) and 2.347 ns per Mat4 component-wise division (previously 8.995).

The inverse benchmark timed complete inversions of diagonally dominant matrices. All three Mat4 types occupied 64 bytes with 4-byte alignment. Restricting the comparison to runs with 512 repetitions per sample gave 65.654 ns per Mat4 for the earlier M3 implementation and 93.531 ns for the first run after the repair.

#### Isolated inversion experiment

A single executable compared `79577b3` with the repaired source. GCC 16.2 used `-O3 -march=x86-64 -mtune=generic -fno-fast-math -ffp-contract=off` on Windows x64. The process ran on logical CPU 2 of an i9-13980HX. Each of seven alternating trials processed 96 batches of 512 diagonally dominant float matrices per implementation and consumed every result. The checksums matched.

| Matrix | Before repair (ns) | After repair (ns) |
| --- | ---: | ---: |
| Mat2 | 7.62 | 11.95 |
| Mat3 | 28.05 | 50.80 |
| Mat4 | 63.91 | 115.75 |

The table shows median times per matrix. A separate paired comparison found that removing only the product-underflow check from the inner loop reduced Mat4 time. The size of the reduction varied between runs. The repair retained the check because an underflowed term can affect a later elimination step.

### 2026-12-09 · Validate the first quaternion API

The [quaternion suite](regression/test_quaternion.cpp) imported the public API and covered `float` and `double` in all four alignment modes. Hand calculations established the positive rotation direction and multiplication order. GLM supplied an oblique-axis reference. The DirectXMath comparison reversed argument order and transposed its row-vector matrix to match M3 conventions. Other checks covered homogeneous matrix entries, constant evaluation of algebraic operations, and normalization of extreme finite and subnormal values.

On Windows x64, UCRT64 GCC 16.2.0 passed all 19 Xmake cases in both Debug and Release. The quaternion target also passed in CLANG64 Clang Debug and MSVC Release. It evaluated 780 runtime checks per configuration. Separate GCC and MSVC applications built from the library alone and agreed on a quarter-turn about +Z through both vector rotation and matrix multiplication.

An isolated Windows checkout using mcpp 2026.11.18.1 and GCC 16.2.0 discovered and passed `test_quaternion` in both `dev` and `release` with `mcpp --offline test test_quaternion --profile <profile> --strict --cache local`. Each run completed 780 checks with no failures.

### 2026-12-10 · Add constructor, arithmetic and rotation regressions

At `235bbb2` and `3ef65cb`, the [matrix suite](regression/test_matrix.cpp) checked right multiplication and compound scalar multiplication on a `uint16_t` diagonal matrix with each diagonal entry set to 65535. Left multiplication was added [later](#2026-12-17--cross-toolchain-regressions-and-benchmarks). Multiplying by 65535 must yield 1 on the diagonal in both constant evaluation and runtime tests. The [constructor checks](regression/test_arithmetic.cpp) rejected arrays of unknown or insufficient length and verified that the constructor still copied each element when passed an explicit pointer.

The [quaternion suite](regression/test_quaternion.cpp) checked the sign and relative magnitude of rotations by ±2⁻³⁰ radians. It compared the three basis vectors after a quarter-turn about (2, 3, −6) with hand calculations and verified the orientation after 128 successive pose updates and normalization. The [inverse suite](regression/test_inverse.cpp) covered a float elimination step whose nonzero product underflows. A successful result must reproduce the representable inverse exactly for this power-of-two input.

Random arithmetic, matrix, inverse and DirectXMath checks reported the element type, dimension, alignment mode, seed, sample number and operands on failure. Deliberately perturbing one coefficient in an isolated test produced a diagnostic identifying the input and the failing coordinate.

On Windows x64, UCRT64 GCC 16.2 passed all 19 Xmake cases and 379,590 checks in both Debug and Release. The matrix suite passed Clang 23.1.5 signed-overflow sanitization. With mcpp 2026.11.18.1 and MSVC 19.51, all ten Release test programs passed 378,614 checks. The MSVC run skipped cases that need a wider `long double`.

### 2026-12-10 · Prefer module imports in test cases

All ten test programs switched to module imports. The change was committed on 11 December as `3ef65cb`. Numerical suites imported the public `m3` API. The comparator tests imported `m3.test.checks`, which also supplies shared diagnostics and the signal handler for termination tests. The [GLM](support/glm_reference.cppm) and [DirectXMath](support/directxmath_reference.cppm) adapters configured scalar backends in their global module fragments and exposed the reference operations used by tests and benchmarks. Xmake added the required modules to each executable. mcpp enabled them through the `test-support` feature.

With Xmake, each executable compiled its own reference module objects. A separate experiment placing the adapters in three shared static-library targets failed to compile `test_reference_checks` on GCC 16.2 with `import 'std' has CRC mismatch`. When a selected Xmake target lacked a required header, the adapter reported the checkout command during module scanning. Adding GLM after such an error let the arithmetic target build and run on the next invocation.

On Windows x64, Xmake passed all 19 cases with GCC 16.2 Release and Clang 23.1.5/libc++ Debug (379,590 numerical checks each), and with MSVC 19.51 Release (378,614). The [quaternion suite](regression/test_quaternion.cpp) also passed with clang-cl Debug. Each quaternion run reported 1,112 checks in the main suite and 20 in the DirectXMath comparison. GCC and MSVC Release ran all 71 two-library and 44 three-library benchmark cases with 64 objects and 1 ms calibration.

With GCC 16.2 Release, both mcpp 2026.11.16.1 and 2026.12.9.1 discovered all ten programs and passed 379,590 checks. On 2026.12.9.1 the guard script verified exit code 2 for each of its three invalid-argument controls and passed all nine signal cases. See the [module formatting checks](../docs/DEV_HISTORY.md#2026-12-10--follow-up-on-formatting-around-c-module-imports).

mcpp built the test feature's module interfaces even when running a single program. The adapters exposed vendor operations only when the corresponding headers were available. The module tests reproduced the behavior at `235bbb2`. A GLM-only checkout passed all 147,336 arithmetic checks, and the comparator passed ten checks without either reference library. A suite that needed a missing library failed to compile. After GLM was added, `mcpp clean` cleared the stale module and the arithmetic checks passed.

### 2026-12-17 · Cross-toolchain regressions and benchmarks

#### Inputs and configurations

The [reference scripts](README.md#prepare-references) pinned GLM `6f14f4792a0cde5d0cf2c910506724d61cb95834` and DirectXMath `d9639569f69b0c3557ccfeeccca0c84f251555ab`. The adapters included the project checkouts explicitly to prevent system headers from substituting for a missing checkout. Three offline checkout controls used local Git repositories.

On Windows x64 each full GCC or Clang run completed **380,795 runtime checks**. MSVC completed **379,815** in both Debug and Release. On MSVC, the reference calculations for common math, norms and signed 64-bit ranges skipped 980 checks because `long double` has the same range and precision as `double`. Clang and MSVC skipped an additional compile-time norm check because the required constexpr math support was unavailable. GCC evaluated that check.

| Configuration | Result |
| --- | --- |
| Xmake 3.1.3, MSYS2 UCRT64 GCC 16.2.0, Debug and Release | 21/21 in each mode, including 11 child-process guards |
| Xmake 3.1.3, MSVC 19.52.37032, Release (`/O2 /MD`) | 21/21, including all 11 guards |
| Xmake 3.1.3, MSVC 19.52.37032, Debug (`/Od /MDd`) | 10/10 regular programs without arguments. To avoid abort dialogs, the [guard run](README.md#xmake) used `/Od /MD` separately and passed 11 guards and 3 regular programs. |
| mcpp 2026.12.13.2, local GCC 16.2.0, Release, offline | 10/10 default programs, 3/3 invalid-argument controls and 11/11 guards with the same toolchain |
| Direct C++26 module build, GCC 16.2.0, `-O2 -ffp-contract=off` | 10/10 default programs |
| Direct C++26 module build, CLANG64 Clang 23.1.5 with libc++, `-O2` | 10/10 with `-ffp-contract=off` and 10/10 with `-mfma -ffp-contract=on` |

The [README example](../README.md#quick-example) built and ran as a separate Xmake application using only `m3/` from the repository. The English and Chinese READMEs and API guides contained 17 distinct complete examples. Each compiled, linked and ran with GCC, Clang and MSVC. The translations shared the same example code.

MSVC reported D9025 on test and benchmark targets because the generated command lines specified `/std:c++20` followed by `/std:c++latest`. The latter took effect. Both Release benchmarks ran all 71 and 44 cases respectively with 64 objects and 1 ms calibration.

The Windows GCC Debug linker conflict was reproducible at `3ef65cb` and in two unrelated translation units importing `std` and using `std::println`. GCC 16.2 emitted duplicate definitions of a libstdc++ formatting constant at `-O0`. The workaround added `-O1` only to test adapter modules in Windows GCC Debug configurations. Library and test program sources retained their Debug options.

#### Contracts and diagnostics

- Constructor tests rejected incompatible pointers for boolean elements. Other cases checked default vector formatting, invalid format specifications and whether changes through the matrix and a borrowed column were visible through both. Matrix tests covered left, right and compound multiplication by 65535 in a narrow integer type.
- [Child-process tests](README.md#interpreting-guard-results) added typed null pointers and distinguished `std::terminate` from an observed `SIGABRT`. Diagnostic context guards required a live lvalue owner and restored nested descriptions. The integer comparator printed integers directly.
- Inversion and geometry cases pair analytic values with both ordinary and extreme inputs. The [math history](../m3/math/DEV_HISTORY.md) explains the limits of the selective residual check. Separate Clang and MSVC runs each tested 1.6 million small integer matrices of orders three and four, using repeated rows or columns or sums of two rows or columns. MSVC initially accepted eight singular `double` matrices. After compensating products and sums, the tests rejected all sampled singular matrices on both compilers. [Regression cases](regression/test_inverse.cpp) also verify that an exactly invertible translation at the largest finite `double` still succeeds. These samples do not establish a general error bound.

#### Throughput and precision

The benchmark harness uses a `volatile` function pointer once per batch. Inspection of the GCC and Clang optimized loops confirmed that calls remained inside the timed loops. The [comparison scripts](benchmarks/README.md) ran 71 two-library cases with 213 samples and 44 three-library cases with 264 samples using 64 objects and 1 ms calibration. These short runs checked the measurement pipeline only. Invalid parameters and existing raw-output paths were rejected before writing, and the scripts rejected incomplete or inconsistent sample sets.

**Refraction.** In a separate experiment on logical CPU 2, each compiler ran 12 alternating samples of 384 batches of 4,096 normalized float vector pairs (MT19937 seed 11111, incident directions facing the interface). Both versions used `-O2 -ffp-contract=off`. The table reports median nanoseconds per direction for a ratio of 1.5. The comparison is against an intermediate implementation computing every float refraction in double.

| Compiler | Always widened | Selective fallback |
| --- | ---: | ---: |
| Clang 23.1.5 | 6.15 | 4.70 |
| GCC 16.2.0 | 6.97 | 4.84 |

Across ratios 0.5, 2/3, 1.5 and 2, no transmission decision differed in this sample. The largest observed Euclidean difference between returned directions was about 8.4 × 10⁻⁷. The widened implementation also has rounding error. Separate critical-angle tests cover adjacent representable ratios.

**Length and projection.** On logical CPU 6, a Clang `-O2` experiment with 4,096 objects, four rounds and seven samples per round compared two arrangements of identical extreme-value handling. With contraction off, extracting the uncommon paths reduced the median of round medians from 1.62 to 0.93 ns for `vec3` length and from 4.25 to 2.85 ns for projective points. The checksums and errors against GLM were unchanged. Timings depend on the generated code and the workload.

**Cross products.** A separate experiment with `-mfma` compared plain subtraction, six `volatile` products and a check for equal rounded products before subtraction. Each variant processed 4,096 pairs of float vectors. Under `-ffp-contract=fast`, all 4,096 parallel pairs produced a spurious nonzero component with plain subtraction on both compilers. Comparing rounded products kept all these normals zero and avoided the six `volatile` stores. With contraction enabled by `-ffp-contract=on`, the comparison variant took 1.23 ns on Clang versus 1.02 ns for plain subtraction and 1.59 ns with `volatile` products. GCC measured 1.20, 1.27 and 1.66 ns respectively. The figures apply only to the tested kernels.

### 2026-12-18 · Inverse dispatch

[Runtime inversion of 4×4 float matrices](../m3/math/DEV_HISTORY.md#2026-12-18--separate-the-optimization-goals-for-matrix-inversion) gained a fast path for `inverse`. The [inversion tests](regression/test_inverse.cpp) checked `inverse` and `try_inverse` independently in all four alignment modes. They covered constant evaluation, projective and affine bottom rows, small translations and an incorrect translation exposed only by the reverse product.

MSVC 19.52 and GCC 16.2 passed all 21 Release tests on Windows x64. Each ran 86,121 inversion checks. Clang 23.1.5 passed the same 86,121 checks with floating-point contraction both off and on. These checks require no extra precision from `long double`.

#### Cost of the fast path and fallback

A local benchmark compared the previous wrapper around `try_inverse` with the new `inverse` in one executable. The wrapper reproduced the outputs saved before the change for all 21 input sets. The process ran on logical CPU 2 of an i9-13980HX with MSVC `/O2` or GCC `-O2 -ffp-contract=off`. Each case used 4,096 inputs and 24 samples over six rounds with alternating call order. One call through a `volatile` function pointer processed each batch. Timing included output stores and excluded input generation and validation.

Times are median nanoseconds per 4×4 float matrix. A separate run counted two-sided residual checks and fallbacks to the checked algorithm. A candidate that failed a residual check contributed to both counts.

| Input | MSVC before | MSVC after | GCC before | GCC after | Rechecks | Fallbacks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Translation, rotation and scale (TRS) | 130.38 | 32.74 | 118.37 | 40.86 | 0 | 0 |
| TRS with translations up to ±10⁴ | 210.74 | 53.09 | 171.01 | 58.76 | 4,096 | 0 |
| View-projection | 156.78 | 32.39 | 140.58 | 42.56 | 0 | 0 |
| Mixed transforms | 170.65 | 42.60 | 146.22 | 50.49 | 1,323 | 128 |
| Strict diagonal dominance | 136.49 | 32.27 | 120.14 | 32.54 | 0 | 0 |
| Near-singular linear blocks | 116.26 | 130.18 | 104.12 | 117.46 | 0 | 4,096 |
| TRS with translations up to ±10⁶ | 208.41 | 53.00 | 170.14 | 58.94 | 4,096 | 0 |
| TRS with translations up to ±10⁷ | 205.39 | 79.24 | 167.69 | 79.88 | 4,096 | 507 |
| TRS with translations up to ±10⁸ | 152.67 | 192.45 | 134.50 | 174.76 | 4,096 | 4,051 |

The first two TRS sets shared rotations and scale factors in [0.5, 2). Translation components ranged over [−10, 10) and [−10,000, 10,000), respectively. The last three sets increased only the translation. The mixed set contained 1,323 matrices from each of the first two sets, 1,322 view-projection matrices and 128 near-singular matrices. Near-singular inputs combined two rotations with scales (1, 10⁻³, 10⁻⁵).

All 4,096 near-singular inputs fell back and produced bitwise identical results to the old implementation. At ±10⁸, 4,051 of 4,096 inputs fell back and the new implementation took 26–30% longer. Two additional groups of 4,096 singular matrices with dependent columns produced no finite inverses. These samples do not establish a general guarantee of singularity detection.

#### Matrix and point errors

An integer reference computed the relative error `‖X − A⁻¹‖∞ / ‖A⁻¹‖∞` from the stored binary values of `A`. The matrix infinity norm is the largest sum of absolute values in any row. The 99th percentile rose from 1.96 × 10⁻⁷ to 1.98 × 10⁻⁷ for translations up to ±10⁴ and from 1.43 × 10⁻⁷ to 2.62 × 10⁻⁷ for strictly diagonally dominant matrices.

Transforming the eight corners of a cube and applying the inverse gave 32,768 point round trips for translations up to ±10⁴. The 99th percentile of the Euclidean distance to the original point fell from 0.00221 to 0.00200. Large translations can already lose local detail in the forward transform.

At ±10⁷ the number of finite inverses rose from 3,595 to 4,002. At ±10⁸ it rose from 44 to 75. Both residual norms were below one for all 407 and 31 additional results, respectively. For those additional results alone the 99th percentile of point error was 1.5 and 4.36, respectively. Success can differ between the two APIs on extreme inputs.

#### Three-library comparison

The [Release benchmark](benchmarks/benchmark_threeway.cpp) ran 44 cases per compiler on logical CPU 2 with 4,096 objects per batch, 12 samples per case and a 7 ms calibration target. It used the scalar backends of GLM 1.1.0 and DirectXMath 322. The table reports `mat4/inverse` in nanoseconds per strictly diagonally dominant matrix. GCC used the project's Release optimization level of `-O3`. Its timings cannot be compared directly with the `-O2` measurements above.

| Compiler | M3 | GLM | DirectXMath |
| --- | ---: | ---: | ---: |
| MSVC `/O2` | 32.76 | 12.50 | 22.04 |
| GCC `-O3` | 26.35 | 5.78 | 13.01 |

### 2026-12-19 · Component-wise operations and error reporting

Commit `ec2bce5` added constant-evaluation assertions for vector `step`, `smoothstep` and `clamp`. The tests covered signed zeros in `atan2` and `sqrt`, and a negative base with an odd exponent in `pow`. The axis-angle test confirmed that a non-finite angle takes precedence over a zero axis and yields `non_finite_input`. The inversion test also checked that the implementation at the time reported a zero pivot on retry after column scaling.

GCC, Clang and MSVC each passed all 21 Release tests on Windows x64. GCC and Clang each ran 426,130 runtime checks and MSVC ran 425,150.

### 2026-12-19 · Module imports and storage layout

Four standalone programs each import one module, [`m3.vector`](imports/test_import_vector.cpp), [`m3.matrix`](imports/test_import_matrix.cpp), [`m3.quaternion`](imports/test_import_quaternion.cpp) or [`m3.math`](imports/test_import_math.cpp). The [construction and access tests](regression/test_arithmetic.cpp) cover layout, borrowing and the return types of `get<I>`. The [matrix tests](regression/test_matrix.cpp) use custom types to verify that `c_MatrixLike` accepts column references and rejects columns returned by value.

On Windows x64, GCC 16.2.0, Clang 23.1.5 and MSVC 19.52.37032 each checked 168 type combinations against `ec2bce5`. The comparison covered vector lengths 1–4, square matrices of order 2–4, four alignment qualifiers and six scalar types (`bool`, `int`, `unsigned`, `float`, `double` and `long double`). Size, alignment, matrix column stride, standard layout and trivial copyability matched each compiler's baseline.

Each compiler also built, linked and ran 13 isolated programs. All 29 negative cases failed to compile as expected. They covered removed module names, direct partition imports from outside the module, names hidden from importers and access to private storage from derived classes. The structured binding test imports `std` explicitly. With only `m3.vector` imported, GCC and Clang rejected vector decomposition and MSVC accepted it both before and after the change.

All three toolchains passed 25/25 cases in both Debug and Release with Xmake 3.1.3. In each mode GCC and Clang ran 426,206 runtime checks each and MSVC ran 425,226. MSVC skipped checks requiring wider range or precision from `long double`. Clang and MSVC skipped one compile-time norm check that depends on constant evaluation of math functions. MSVC Debug ran the full suite with `/Od /MD` and also passed the 14 regular programs with `/Od /MDd`.

In incremental Release builds, changes to vector storage, matrix storage, shared pointer constraints and vector operators caused Xmake to rebuild 17, 9, 17 and 15 library module units respectively. The rebuilt units matched the import dependencies on all three toolchains. An offline Release build with mcpp 2026.12.13.2 and local GCC 16.2.0 passed all 14 programs, 3 invalid-argument controls and 11 termination tests.

### 2026-12-20 · Numerical limits and standard library selection

New checks cover explicitly const floating template arguments, the two overflow guards in `mod`, signed zeros, extreme interpolation intervals, integer endpoints, small transcendental results and the constant and runtime paths for vector norms. The [inverse tests](regression/test_inverse.cpp) include exact powers of two for projective and affine cofactors and translation cancellation. The [consumer project](consumer/xmake.lua) checks the README example with only the public settings of M3Lib.

On Windows x64, Xmake 3.1.3 passed 25/25 tests and the separate consumer in eight configurations. GCC 16.2.0 and Clang 23.1.8 with libc++ passed Debug and Release. Clang 23.1.8 with UCRT64 libstdc++ passed Release. Each ran 427,180 runtime checks. MSVC 19.52 passed Debug (`/MD`) and Release, and clang-cl 22.1.3 passed Release. Each ran 426,192 checks with MSVC STL. No program directly imported both libc++ and libstdc++. Three invalid argument controls per configuration returned 2.

The Clang and MSVC configurations skipped six `mod` and fourteen norm static assertions that require constant evaluation of math functions. MSVC STL builds also skipped three groups requiring wider `long double` range or precision. In independent Clang builds, both floating-point contraction modes passed the full suite. The 14 regular programs passed with AddressSanitizer and UndefinedBehaviorSanitizer. The offline mcpp Release run with GCC 16.2.0 passed 14 programs, three invalid argument controls and eleven termination tests.

### 2026-12-20 · Cancellation and maximum finite lengths

The inverse tests solve for the image of the origin analytically. They check exact zero and small nonzero divisors, neighboring inputs, axis permutations and constant homogeneous scales. The geometry tests use integer Pythagorean triples to hit the maximum finite length and its two neighboring input cases. The `mod` test checks the constant evaluation requirements of the quotient and product guards separately. The consumer checks that M3Lib exports C++26 and uses that setting locally to avoid an extra language mode in Xmake.

The eight Windows x64 configurations above passed all 25 tests and the separate consumer again. Each run made 427,323 runtime checks or 426,335 with MSVC STL. Clang and MSVC skipped six `mod` and twenty norm static assertions. The three `long double` limitations with MSVC STL were unchanged.

### 2026-12-21 · Inverse rounding boundaries and two-sided checks

[Inversion tests](regression/test_inverse.cpp) now cover rank loss after rounding, the largest finite value and overflow midpoint, subnormal rounding, translation errors in both orders and signed row and column permutations. The [DirectXMath comparison](regression/test_directxmath.cpp) and [benchmarks](benchmarks/README.md) exercise both entry points separately. With contraction disabled, all three toolchains passed the result and raw CSV checks for 74 two-library cases and 45 three-library cases.

On Windows x64, GCC 16.2.0, Clang 23.1.8 with libc++ and MSVC 19.52 each ran Debug and two Release configurations, with contraction off and on in Release. All nine Xmake 3.1.3 configurations passed 25/25 tests. Each GCC and Clang run performed 431,832 runtime checks and each MSVC run performed 430,840. MSVC Debug encountered C1902 with `/Zi` and passed with `/Od /MD /Z7`. A separate set of 64 binary32 inputs matched constant evaluation bit for bit in all six optimized configurations.

Of 3,805 binary32 inputs, ordinary and checked successes rose from 1,953 and 1,941 respectively to 3,032 on GCC with contraction off. For another 160 invertible inputs, the correctly rounded inverse lost rank and both functions rejected it. On the same machine, median ordinary 4×4 binary32 batch times rose from 34.4 to 39.1 ns for routine models, fell from 112.5 to 51.6 ns for combined view and projection matrices and rose from 196.9 to 913.3 ns for difficult inputs. These measurements depend on the input distribution.

### 2026-12-27 · Python test tools and upstream references

The [test tools](scripts/) now use Python on Windows and Linux. [Reference updates](scripts/fetch.py) follow each repository's default branch so new comparisons include upstream fixes and optimizations. The [benchmark runner](scripts/benchmark.py) records the commits used. Imports, numerical regressions and benchmarks have separate source directories. Xmake and mcpp retain the existing program names.

On Windows x64, all 14 regular Xmake tests passed with GCC 16.2.0 (Debug and Release), Clang 23.1.8 with libc++ (Release) and MSVC 19.52 (Release). Clang and MSVC skipped 26 constant-evaluation assertions. MSVC also skipped three checks that require a wider `long double`. The runner verified 74 two-library cases with GCC and 45 three-library cases with Clang. Each run used 64 objects per batch and a 1 ms calibration target.

With GCC, mcpp ran all 14 programs and built both benchmarks. The three invalid-argument controls exited with status 2. The Python tests simulated the eleven guard outcomes to avoid interactive abort dialogs. Linux execution remains unverified.

### 2026-12-27 · Vector formatting

The [arithmetic tests](regression/test_arithmetic.cpp) check default output, bracket removal, hexadecimal components and character quoting. An aligned three-component vector exercises whole-vector alignment and fixed and dynamic precision. Invalid range and component specifications must each reach the caller as `std::format_error` at runtime.

On Windows x64, GCC 16.2.0, Clang 23.1.8 with libc++ and MSVC 19.52 each passed all 14 regular tests and 11 guard tests in Debug and Release. MSVC Debug used `/MD /Z7`. Each run performed 431,838 runtime checks with GCC or Clang and 430,846 with MSVC. Clang and MSVC skipped 26 constant-evaluation assertions. MSVC also skipped three groups requiring a wider `long double`. All three Release builds passed the standalone consumer and reproduced the [vector example](../docs/api/vector.md#example) output.

### 2026-12-27 · Matrix and quaternion formatting

The [matrix tests](regression/test_matrix.cpp) verify column order and dynamic precision on aligned columns. The [quaternion tests](regression/test_quaternion.cpp) cover the identity quaternion and raw non-unit coefficients. Both suites check the default prefix, its removal with `{:n}` and the caller's handling of `std::format_error` for precision specified at the wrong level.

Before the split into `:std_support` partitions, all six Windows x64 configurations above passed the 25 tests then in the suite with the same skips. GCC and Clang each ran 431,846 checks per configuration and MSVC ran 430,854. All three Release builds passed the standalone consumer, formatted each type with its own module and `std`, reproduced both documentation examples and rejected both invalid format literals at compile time.

### 2026-12-27 · Check standard library specializations through individual imports

The [vector](imports/test_import_vector.cpp), [matrix](imports/test_import_matrix.cpp) and [quaternion](imports/test_import_quaternion.cpp) tests now format values using only the corresponding M3Lib module and `std`. The matrix test also checks column tuple traits, binding by reference and formatting a column without importing `m3.vector` directly.

After the split into `:std_support` partitions, GCC 16.2.0 and Clang 23.1.8 with libc++ each passed 14 regular tests and 11 guards in both Debug and Release on Windows x64. Clang skipped the same 26 constant-evaluation assertions. Separate Release checks confirmed that both compilers reject the names `m3::Vec` and `m3::ivec2` with only `m3.matrix` imported and accept them after importing `m3.vector`. Both compilers reproduced the output of all six examples in the vector, matrix and rotation guides.

### 2026-12-27 · MSVC compilation failure when importing the matrix module alone

In Windows x64 Release tests at commit `21a13f8`, MSVC 19.52.37032 (`cl.exe`) built the static library and passed 13 regular tests and 11 guards (24/25 in total). The [matrix import test](imports/test_import_matrix.cpp) imported only `std` and `m3.matrix`. Compilation failed with C2027 when the test queried `std::tuple_size` for the column vector. A separate program importing `m3` successfully formatted vectors, matrices and quaternions.

GCC 16.2.0, Clang 23.1.8 with either libc++ or libstdc++, and clang-cl 22.1.3 with MSVC STL passed all 25 tests. All configurations except GCC skipped 26 constant-evaluation assertions. Both MSVC STL configurations also skipped three groups of checks requiring a wider `long double`.

A four-file example reproduced a difference in template selection without M3Lib or the standard library. When an intermediate module imported the module defining a partial specialization without re-exporting it, MSVC 19.38, 19.44 and 19.52 selected the primary template. All three selected the partial specialization when the consumer imported that module directly or the intermediate module re-exported it.

### 2026-12-27 · Compare returned and stored 8-bit integer quotients

At `21a13f8`, a separate program constructed one-component `signed char` vectors from loop counters. With MSVC 19.52 optimizations enabled and both operands equal to `-128`, `try_divide` and `try_divide_into` both reported success. The returned quotient was `-1`. The stored quotient and the integer reference were both `1`.

A single translation unit without M3Lib or modules reproduced the difference. Disabling optimization or loading the operands from storage at runtime gave `1` in both forms. The exhaustive checks passed on the other four Release configurations.

### 2026-12-27 · Check interpolation between adjacent floating-point values

Each of the five Release configurations at `21a13f8` tested one million pairs of adjacent `float` endpoints. The first endpoint lay in `[1, 2)` and the second was the next larger representable value. Multiplying nonnegative binary fractions below one by `0.3f` produced the weights. In each configuration, 43,202 [`m3::lerp`](../docs/api/common.md#lerp) results fell outside the closed interval between the endpoints. All `std::lerp` results for the same inputs stayed inside the interval.

### 2026-12-28 · Move eight termination cases into value tests

Null pointer construction, negation and absolute value at the signed minimum, and reversed clamp bounds gained defined results. The [test registration](xmake.lua) moved these eight cases into ordinary regression coverage. The three remaining [guards](scripts/guards.py) check vector indices, matrix columns and matrix rows. The [vector](imports/test_import_vector.cpp) and [matrix](imports/test_import_matrix.cpp) import tests also cover counted construction and both forms of integer division.

On Windows x64, GCC 16.2.0 with libstdc++ and Clang 23.1.8 with either libc++ or libstdc++ each passed 14 regular programs and three guards in Debug and Release. The reported count rose from 431,846 to 444,597 runtime checks per configuration.

### 2026-12-28 · Compare cancellation and saturation in integer arithmetic

Each of the three toolchains processed 30,004 pairs of signed 32-bit integer vectors. Python arbitrary-precision integers provided the reference for the four-component dot product and the cross product of the first three components. The experiment compared [retaining low bits](../m3/detail/DEV_HISTORY.md#2026-12-28--preserve-cancellation-in-integer-arithmetic), saturating at each step and saturating only the final result after exact accumulation.

In the cases constructed to exercise cancellation, 10,000 dot products and 9,997 cross product components had exact results within the element range. Saturating at each step changed all 10,000 dot products and 2,505 of those cross product components. Retaining low bits and saturating only the final result both matched the reference for these representable results.

### 2026-12-29 · Verify integer and floating-point boundaries

The [arithmetic](regression/test_arithmetic.cpp), [common math](regression/test_common_math.cpp) and [division](regression/test_division_output.cpp) tests added 309 checks for negation identities, independent saturation of `abs`, subnormal operands and results, and infinity divided by infinity. All six configurations used on December 28 passed 14 regular programs and three guards with 444,906 runtime checks per configuration. Three invalid-argument controls per configuration returned exit code 2.

The numerical regressions on December 28 and 29 did not cover MSVC or clang-cl. GCC skipped no constant-evaluation assertions. Each Clang configuration skipped 26 assertions for `mod` and norms. The corresponding runtime cases passed.

In each configuration, separate probes exhausted 131,072 signed and unsigned 8-bit input pairs and checked 557,056 values or diagnostic fields from 4,096 matrix pairs. Floating-point probes ran 497,019 reference checks, tested 21,168 division cases and verified the [floating-point environment](../docs/DEV_HISTORY.md#2026-12-29--document-the-floating-point-environment). All 15 instrumented Release probe runs matched their uninstrumented outputs.

### 2026-12-29 · Compare division and negation loops

On a Core i9-13980HX, the [three-way benchmark](benchmarks/benchmark_threeway.cpp) measured median `vec4/divide` times of 2.641 → 2.308 ns for GCC, 5.132 → 2.079 ns for Clang with libc++ and 5.094 → 2.078 ns for Clang with libstdc++. The comparison used the December 28 revision as the baseline. Maximum scaled errors matched across all 357 paired benchmark cases.

Clang vectorized loops over independent vectors after the [division changes](../m3/detail/DEV_HISTORY.md#2026-12-29--limit-runtime-division-checks-to-zero-divisors). GCC still reported unsupported control flow for those loops. An extra group check improved some Clang return-by-value cases but slowed direct output. Separate GCC probes found a slower dependent `abs` loop and sensitivity to the output address when negating 4×4 integer matrices.

### 2026-12-29 · Verify API examples

The English and Chinese [API references](../docs/API.md) contained 16 complete examples with matching code and expected output. Each example compiled, linked and ran against Release module artifacts built with GCC and libstdc++, Clang and libc++, and Clang and libstdc++. All 48 runs matched the documented output, including the examples that import the vector, matrix and quaternion modules individually.
