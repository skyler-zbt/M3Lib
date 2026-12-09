# Test development history

See the [testing guide](README.md) for how to run the tests, their coverage, and the comparison rules. See the [project development history](../docs/DEV_HISTORY.md) for project-wide changes.

## Key changes

### 2026-06-01 · Split tests by module

Split the original vector test file into cases for vectors, mathematical functions, and C++ language features.

### 2026-06-06 to 2026-07-07 · Early termination tests

Added edge-case tests using `fork` and `waitpid` to check out-of-bounds access and division by zero in child processes. Later removed these tests because they depended on POSIX process APIs. Dedicated Contracts cases and CI builds then covered contract verification.

### 2026-10-10 · Remove old tests and introduce GLM

Removed the old test sources and disabled their targets. Added a script to fetch the GLM reference library into `tests/third_party/glm`. See the [current GLM setup script](clone_glm.py).

### 2026-10-31 · Validate matrix operations and inversion

The README and testing guide from that date reported the following results. The original report and logs are unavailable in the current checkout. These figures describe that run.

- xmake reported zero failures across 320,957 numerical checks in each of Debug and Release. All 35 xmake tests behaved as expected.
- mcpp 2026.10.31.3 with GCC 16.2.0 on Windows passed seven numerical cases in each of `dev` and `release`. An external script also verified 28 termination cases in each configuration.
- The local run completed 71 performance comparisons against GLM. The initial `inverse` implementation took substantially longer than GLM on that workload.

### 2026-11-09 · Rebuild numerical comparisons and regression tests

- Organized cases around arithmetic, matrices, inversion, geometry, common math, transcendental functions, and division with output parameters. GLM's matrix `/` multiplies by an inverse, so the component-wise division reference is assembled one column at a time using GLM vector division. Inversion tests compare against GLM and check the residuals when multiplying by the inverse on either side. See the [matrix tests](test_matrix.cpp), the [inversion tests](test_inverse.cpp), and the [matrix interface history](../m3/matrix/DEV_HISTORY.md#2026-11-09--separate-linear-algebra-and-component-wise-operations).
- Restored termination checks in separate processes. xmake registers these cases as expected failures. With mcpp, a helper script launches the test executable, first using invalid arguments to verify startup and argument forwarding. It then checks the exit code expected from each termination case. See the [xmake test configuration](xmake.lua) and the [mcpp termination check script](run_mcpp_guards.ps1).
- Separated the GLM benchmarks from correctness tests to keep concurrent test execution from affecting timings. xmake provides a separate Release target named `benchmark_glm`. mcpp enables that target through the `benchmark` feature. See the [comparison script](run_glm_comparison.ps1) and the [mcpp configuration](../mcpp.toml).

### 2026-11-09 · Check Windows Clang compatibility

- Used Clang 23.1.4 with the `x86_64-w64-windows-gnu` target and libstdc++ from MSYS2 UCRT64 GCC 16.2.0. Built the standard library and M3Lib modules manually, archived the static library, then linked and ran the README example. The example exited with code 0.
- In the same configuration, the arithmetic, division and output, inversion, matrix, and transcendental tests passed. The common math and geometry tests failed to compile because the required calls to functions such as `floor`, `fmod`, `sqrt`, and `hypot` could not be evaluated at compile time. See the [common math tests](test_common_math.cpp) and the [geometry tests](test_geometry.cpp).
- With xmake and `clang-cl` targeting the MSVC ABI, the static library and example source compiled. The first link inherited `stdc++exp` from the library target's public dependencies, and the MSVC linker reported `LNK1104` because it could not find `stdc++exp.lib`.
- Limited public linking of `stdc++exp` to GCC. Built and ran the README example with `clang-cl` 23.1.4 and UCRT64 GCC 16.2.0. Both runs exited with code 0, and the link command confirmed that GCC still received `-lstdc++exp`. See the [library target configuration](../m3/xmake.lua).
- A later build with MSYS2 MINGW64 Clang 23.1.5 and `-stdlib=libc++` produced the static library and ran the README example successfully. The test executable linked against `libc++.dll`. Four of seven numerical tests passed. The common math, geometry, and inversion tests failed to compile because the required `<cmath>` calls could not be evaluated at compile time.

### 2026-11-15 · Validate constructors and numerical tests across toolchains

Changed seven local result declarations from `constexpr` to `const` in the [common math](test_common_math.cpp), [geometry](test_geometry.cpp), and [inversion](test_inverse.cpp) tests. Those declarations required constant evaluation through `<cmath>` calls that the tested Clang and MSVC toolchains could not provide. Library functions retain their `constexpr` declarations; passing these numerical tests establishes runtime behavior, not constant-evaluation support for those calls.

Added 84 combinations of constructor checks in the [arithmetic tests](test_arithmetic.cpp), covering vector dimensions 1–4, square matrices of order 2–4, int/float/double, and all four qualifiers. Each combination is evaluated by `static_assert` and verifies literal `{0}` initialization, arrays, mutable and const pointers, and column-major matrix construction. These regressions exercise the [vector](../m3/vector/DEV_HISTORY.md#2026-11-15--resolve-scalar-and-pointer-constructor-ambiguity) and [matrix](../m3/matrix/DEV_HISTORY.md#2026-11-15--enable-constant-evaluation-of-pointer-construction) constructor fixes.

The library build, all seven numerical test programs, and the constructor assertions passed in the following Windows x64 configurations using Xmake and the project's C++26 setting:

| Toolchain | Standard library | Modes |
| --- | --- | --- |
| MSYS2 UCRT64 GCC 16.2.0 | libstdc++ | Debug, Release |
| MSYS2 CLANG64 Clang 23.1.5 | libc++ | Debug |
| Visual Studio clang-cl 22.1.3 | MSVC STL 14.51 | Debug |
| MSVC 19.51.36260 | MSVC STL 14.51 | Release |

GCC and CLANG64 completed 320,957 numerical checks per configuration. The MSVC STL configurations completed 319,973, with existing tests explicitly skipping reference calculations requiring greater `long double` range or precision. All reported zero numerical failures.

GCC Debug, CLANG64 Debug, clang-cl Debug, and MSVC Release also completed all 35 Xmake cases under the existing `should_fail` rules; the 28 expected terminations were not independently checked for exact CRT exit status. The GCC Release run of the full suite was interrupted after abort dialogs were reported. Its seven ordinary numerical programs were subsequently run without termination-test arguments and all passed; the interrupted full suite is not recorded as a pass.

### 2026-12-09 · Verify the CPU math API repairs

The reference comparator now requires an exact zero and the requested sign in signed-zero cases. The guard programs install a `SIGABRT` handler in the child process. An observed abort returns status 0, ordinary return fails the case, and unknown arguments return 2. Recoverable numeric errors are checked in the numerical programs, including preservation of the destination after failed integer division. The inverse suite tests the full NaN result, error reasons, extreme column scales and rounding at the constant-evaluation range limit.

Windows x64 validation used Xmake 3.1.2 and the C++26 build configuration. Each configuration ran nine numerical or comparison programs and nine guard cases.

| Toolchain | Modes | Xmake cases passed | Runtime assertions per mode |
| --- | --- | ---: | ---: |
| UCRT64 GCC 16.2.0 | Debug, Release | 18/18 | 378,450 |
| CLANG64 Clang 23.1.5 with libc++ | Debug | 18/18 | 378,450 |
| MSVC 19.51.36260 with MSVC STL | Release | 18/18 | 377,474 |

The MSVC STL reference tests skip cases that require wider `long double` range or precision. GCC built the static library in a copy with both reference checkouts absent. Independent applications on GCC, CLANG64 and MSVC compiled, linked and ran through `import m3`. See the [reproduction commands](README.md).

mcpp 2026.11.18.1 with GCC 16.2.0 in offline mode passed all nine programs and 378,450 assertions in both `dev` and `release`. The [guard script](run_mcpp_guards.ps1) separately reported nine expected signals and three status-2 argument controls in each profile.

The reference checkout helpers reproduced GLM `6f14f4792a0cde5d0cf2c910506724d61cb95834` and DirectXMath `6ac6a3c51d4d99237656f22486ae5177c14c565d` from local Git mirrors. They also rejected a mismatched existing checkout and preserved its untracked files.

The comparison scripts completed 71 M3/GLM cases with `-Count 128 -Samples 5 -MinSampleMs 1` and 44 three-library cases with `-Count 128 -Samples 6 -MinSampleMs 1`. Both exported their target compilation databases, build and test logs, per-sample timings and environment summaries. The two-library script rejects even sample counts before configuring Xmake.

The Release three-library benchmark ran all 44 cases twice on the same Windows x64 GCC 16.2 system. It used `-O3`, default packed floats, 4,096 objects per batch, logical CPU 2, the scalar reference backends, and a 12 ms calibration target. The values below are the medians across 24 samples in nanoseconds per object. Inputs and result checks were outside the measured loop.

| Case | M3 | GLM | DirectXMath |
| --- | ---: | ---: | ---: |
| vec4/divide | 0.593 | 0.593 | 0.593 |
| mat4/component_divide | 2.347 | 2.351 | 2.332 |
| mat4/inverse | 93.621 | 5.779 | 13.206 |

The Vec4 division kernels for M3 and GLM generated the same vector loads, packed division and store. Against the previous three-library capture with matching repetition counts, M3 went from 2.166 to 0.593 ns per Vec4 division and from 8.995 to 2.347 ns per Mat4 component division. The inverse timed complete inversion of diagonally dominant inputs. All three Mat4 representations measured 64 bytes with 4-byte alignment. Each inverse run with 512 repetitions per sample gave 65.654 ns per Mat4 for the earlier M3 capture and 93.531 ns for the first repaired capture.

An isolated inverse timing compared commit `79577b3` with the repaired source in a single executable. GCC 16.2 used `-O3 -march=x86-64 -mtune=generic -fno-fast-math -ffp-contract=off` on Windows x64 and an i9-13980HX pinned to logical CPU 2. Each of seven alternating trials processed 96 batches of 512 diagonally dominant float matrices per implementation and consumed every result. The median times were 7.62 to 11.95 ns per Mat2, 28.05 to 50.80 ns per Mat3, and 63.91 to 115.75 ns per Mat4. The checksums matched. Removing only the hot-loop product-underflow check in a temporary variant reduced Mat4 time in that variant's paired run. The exact magnitude varied between runs. The repair retains the check because an underflowed term can affect a later elimination step.
