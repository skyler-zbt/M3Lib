# GLM and DirectXMath reference tests

The tests cover vector and matrix arithmetic, mathematical functions, output-parameter operations, and their edge cases. Numerical comparisons use the GLM checkout at `tests/third_party/glm` and the DirectXMath checkout at `tests/third_party/DirectXMath`. See the [test development history](DEV_HISTORY.md) for past test and benchmark results.

Test cases import `std`, the public `m3` API they exercise, and the reference module they need. Both reference modules share the assertions and diagnostics in [m3.test.checks](support/reference_checks.cppm). [m3.test.glm](support/glm_reference.cppm) and [m3.test.directx](support/directxmath_reference.cppm) configure their scalar backends and include vendor headers in their global module fragments. They expose the library operations, type conversions and comparisons used by the suites. The quaternion suite imports both. The benchmark kernels call the same native library operations. Test and benchmark output uses `std::println`.

## Running the tests

From a clean checkout, prepare both reference libraries before running the tests. The scripts fetch the official repositories with Git. On a fresh checkout they default to GLM's `master` and DirectXMath's `main`.

```bash
python tests/clone_glm.py
python tests/clone_directxmath.py
```

To reproduce a run, pass the full `glm_git_head` and `directxmath_git_head` from its `environment.json` to the corresponding script with `--ref`. Git must still serve those commits. Each script verifies the resulting HEAD. With an existing checkout, an explicit revision mismatch or a missing local ref produces an error. Omitting `--ref` reuses the existing revision and prints its ID. A run with recorded local changes also needs those changes to reproduce it.

The [GLM script](clone_glm.py) and [DirectXMath script](clone_directxmath.py) also accept a branch or tag. Use `--destination` for a separate checkout. The test build uses the paths under `tests/third_party`, so adjust the include paths when testing from a different destination.

For a single suite, prepare only the reference libraries it imports. The arithmetic suite needs GLM, the DirectXMath suite needs DirectXMath, and the quaternion suite needs both. The comparison controls in `test_reference_checks` run on their own.

On non-Windows platforms, DirectXMath also requires a `sal.h` header on the include
path; follow the upstream README's compiler-support instructions.

`test_directxmath.cpp` is an independent numerical reference test for `float`
vectors of dimension 2–4 and 4×4 matrices, across all four M3 alignment qualifiers.
It checks arithmetic, interpolation, dot products, lengths, normalization, 3D
cross/reflection, both matrix multiplication orders, compound multiplication,
inverse, both matrix-vector products, and point/direction transforms. Inputs are
deterministic, finite and bounded; inverse fixtures are strictly diagonally
dominant. This test does not cover the libraries' differing invalid-input policies.

Conversions copy individual coefficients: M3 `(column, row)` maps to DirectXMath
`[row][column]`. DirectXMath transforms row vectors, so references for M3's
column-vector transforms explicitly transpose the reference matrix. No raw
layout casts or assumptions about aligned padding are used. All compilers use
DirectXMath's scalar backend (`_XM_NO_INTRINSICS_`). GLM reference tests and
benchmarks also select its scalar backend (`GLM_FORCE_PURE`) while M3 has no
explicit SIMD backend. Compiler auto-vectorization remains enabled under the
normal build optimization settings. The DirectXMath test prints its backend.
`benchmark_glm` compares M3 with GLM, and `benchmark_threeway` measures the common
operations of all three libraries.

Run just this reference suite with `xmake test -v test_directxmath/*` (quote the
pattern in shells that expand wildcards), or `mcpp test test_directxmath --strict`.

### xmake regression tests

`xmake test` builds the registered test programs and runs the numerical checks and nine guard cases. The guard fixtures handle `SIGABRT` in a subprocess. A guard case returns 0 on the expected signal, 1 if the operation returns normally, and 2 for unknown arguments. See the [test configuration](xmake.lua).

```bash
xmake f -m debug
xmake test -v
xmake f -m release
xmake test -v
```

Benchmarks are explicit Release targets. The comparison scripts prepare their module scans and export a fresh compilation database with `xmake project -k compile_commands -t <benchmark-target> <output-directory>`. A library-only build and a Release regression run can each be invoked independently.

If xmake cannot find MinGW on Windows, add `--mingw=<path-to-ucrt64>` to both configuration commands. See the [build requirements](../README.md#build).

### mcpp numerical and termination checks

`mcpp test` discovers and runs each test program with its default arguments. The PowerShell 7 guard script obtains the executable paths and runtime environment from mcpp's launch documents. It checks that all three dispatchers reject an unknown argument with status 2, then runs the same nine guard cases as xmake. See the [project configuration](../mcpp.toml) and [guard script](run_mcpp_guards.ps1).

```powershell
mcpp test --profile dev --strict
mcpp test --profile release --strict
./tests/run_mcpp_guards.ps1 -Profile dev
./tests/run_mcpp_guards.ps1 -Profile release
```

mcpp enables the `test-support` feature automatically for `mcpp test`. It adds the three test modules and the [local reference header paths](reference_headers/mcpp.toml). The `benchmark` feature also enables `test-support`. Build both benchmark executables with `mcpp build --features benchmark --release --strict`. A default library build needs only `mcpp.toml` and the `m3/` source tree.

If you add a reference checkout after mcpp has already built the test modules, run `mcpp clean` once before rerunning the tests. mcpp can reuse a compiled adapter that saw no headers for that library.

### Benchmarks

Run the [three-library comparison script](run_threeway_comparison.ps1) with
PowerShell 7 from the repository root. It configures Release, builds all
targets, runs the Release regression tests, then runs
`benchmark_threeway` serially. On Windows, pass `-Mingw` if you need to specify
the MinGW root directory; supplying it also selects the MinGW toolchain.

```powershell
./tests/run_threeway_comparison.ps1
# Example on Windows:
# ./tests/run_threeway_comparison.ps1 -Mingw G:/msys2/ucrt64
```

The three-library benchmark has 44 common cases: nine operations on each of
vec2/vec3/vec4, six selected vector functions, and eleven mat4 operations. Its
parameters are `-Count`, `-Samples`, `-MinSampleMs`, `-Cpu`, `-Mingw`, and
`-OutputDirectory`. Defaults are 4,096 objects and 12 samples per case. Samples
must be a multiple of six between 6 and 60 so that each library occupies each
position equally often in the six execution orders. Calibration targets about
12 ms for the fastest library; all three then use the same repetition count.
The benchmark tries to pin execution to logical CPU 2, falls back to an allowed
CPU when necessary, and stops if affinity cannot be set.

The [two-library comparison script](run_glm_comparison.ps1) retains the broader
71-case M3/GLM benchmark, including mat2/mat3 and additional mathematical
functions. It also runs Debug and Release regression tests.

```powershell
./tests/run_glm_comparison.ps1
```

Its defaults remain seven alternating-order samples, a batch of 4,096 objects,
and a 12 ms calibration target for the faster implementation. Both benchmarks
reuse the M3/GLM kernels in [benchmark_common.hpp](support/benchmark_common.hpp).

## Reference results

| Test file | GLM reference |
| --- | --- |
| `test_arithmetic.cpp` | Vector and matrix construction, arithmetic, and compound assignment |
| `test_matrix.cpp` | `A * B`, `B * A`, matrix-vector multiplication, and homogeneous transforms |
| `test_inverse.cpp` | `glm::inverse` for well-conditioned inputs, residuals on both sides, noncommuting multiplication orders, and failure results |
| `test_common_math.cpp` | `mix`, `clamp`, `abs`, `sign`, `mod`, `smoothstep`, and other functions. M3's `lerp` corresponds to GLM's `mix`. |
| `test_geometry.cpp` | Dot and cross products, norms, distance, normalization, reflection, and refraction |
| `test_transcendental.cpp` | Trigonometric functions, angle conversions, exponential functions, logarithms, and square roots. M3's `atan2(y, x)` corresponds to GLM's `atan(y, x)`. |
| `test_division_output.cpp` | Arithmetic references for division, output parameters, in-place updates, and special floating-point values, with separate checks for aliasing |
| `test_reference_checks.cpp` | Known positive and negative controls for signed-zero and NaN comparisons |

Ordinary floating-point inputs are checked against GLM at the same precision. Comparisons use floating-point tolerances. Tests check the sign of zero separately in cases where it matters, including division and `atan2`.

Tests for very large and very small norms and functions evaluated over wide intervals use GLM with `long double` as a wider reference type. This avoids mistaking intermediate overflow in a same-precision GLM calculation for a defect in M3. Very small nonzero lengths use relative error so that a zero result fails the check. Extended integer geometry cases also use wider GLM calculations for reference values. If the platform's `long double` lacks sufficient exponent range or precision, the affected extreme-value cases print `SKIP`.

The local GLM checkout uses double-precision literals for angle conversion constants. Tests compare `long double` angle conversions at the precision GLM can provide, while M3 retains its own precision.

## M3-specific checks

| M3 behavior | Check |
| --- | --- |
| Floating-point division follows scalar division in each component | Check signed infinities, NaNs and unaffected components for zero divisors |
| Integral division uses `try_divide`, `try_divide_into` or matrix `try_component_divide` | Check zero divisors and signed minimum divided by −1, the first failing component in storage order, and preservation of the output on failure |
| Matrix scalar `/` and `/=` and matrix inversion require floating-point elements | Check the accepted and rejected interfaces at compile time |
| On inversion failure, `inverse` fills every element with quiet NaN and `try_inverse` returns a reason | Check singular matrices, non-finite inputs and out-of-range calculations |
| Out-of-bounds access terminates in Release builds as well | Run separate process checks for vector indices, matrix column indices, and matrix row indices |
| Negating the minimum signed value terminates the process | Run separate process checks for vector and matrix negation |
| Taking the absolute value of the minimum signed integer or clamping with a reversed bound raises the guard | Exercise scalar and vector inputs for each operation |
| Normalizing a zero vector returns zero | Compare against an explicitly constructed GLM zero vector to check M3's policy |
| A transformed homogeneous point with `w == 0` returns its `xyz` components | Compare with the `xyz` components of the GLM homogeneous product before the perspective divide |
| Default-constructed vectors and matrices contain zeros | Compare against GLM values explicitly initialized to zero |
| `*_into` returns a reference to the output and allows the output to alias either input exactly | Compare values with GLM and check reference identity and aliasing separately |
| Packed layout by default and restrictions on dimension conversions | Check `sizeof`, construction constraints, and other static properties |

The matrix operators `*` and `*=` are checked against GLM matrix multiplication. `component_multiply` is checked against `glm::matrixCompMult`. GLM's matrix `/` multiplies by an inverse, so the reference for `component_divide` is built by dividing GLM column vectors individually.

Inversion tests use `glm::inverse` at the same precision for well-conditioned inputs. Extreme scales and nearly singular inputs also require checks of reference precision and product residuals. Compile-time cases check constant evaluation and the interface constraints for integer matrices. See the [inversion tests](test_inverse.cpp) and the [math development history](../m3/math/DEV_HISTORY.md#2026-11-09--floating-point-square-matrix-inversion).

The tests compute `invB = inverse(B)`, then compare `A * invB` and `invB * A` with the corresponding GLM results. Noncommuting inputs distinguish the two paths and expose ordering errors that identity or diagonal matrices can hide.

Tests judge results according to M3's defined behavior. Some cases involving integer overflow, invalid bounds for `smoothstep`, and NaN operand ordering remain outside that specification. Where NaN or signed-zero bit patterns are unspecified, as in some `min` and `max` cases, comparisons follow the function's defined semantics.

## Benchmark results

The three-library script writes to `build/threeway-comparison/` by default; the
two-library script writes to `build/glm-comparison/`.

- `release-tests.log` captures Release test output; the two-library script also produces `debug-tests.log`. Separate configuration and benchmark build logs retain the build commands and failures.
- `results.csv` records the median, minimum, and maximum for each implementation, the M3/reference time ratios, checksums, and the result error for each benchmark.
- `samples.csv` records raw samples and execution order.
- `compile_commands.json` and `compile-commands.log` capture the compilation database exported for the Release benchmark and the export log. Look up `glm_reference.cppm` or `directxmath_reference.cppm` in the database for the reference module compilation commands.
- `environment.json` records the CPU, the thread affinity actually used, both reference repository revisions, source hashes, and the actual compiler command lines.
- `summary.md` contains the full benchmark table.

Results are checked component by component against GLM before timing. Only the operations under test and common batch-dispatch overhead are timed. Allocation, input conversion, verification, and checksum calculation take place outside the timed region. Implementations receive the same meaningful input components, iteration counts, and optimization options at the call site. The two-library order alternates; the three-library order cycles through all six permutations.

The three-library benchmark uses each library's native storage: packed M3 and
GLM float vectors occupy 8/12/16 bytes for 2/3/4 components, while DirectXMath's
four-lane vector occupies 16 bytes even for 2D/3D operations. Size and alignment
are recorded in `benchmark-environment.txt`. Thus small-vector results include
the different memory footprint and handling of unused lanes; they are not a
same-layout arithmetic-only comparison. Library SIMD paths are disabled, while
the compiler may still auto-vectorize these scalar kernels.

For three-library matrix benchmarks, DirectXMath coefficients are transposed
outside timing to express M3's column-vector convention. Matrix product order
is adjusted in its kernel; the row-vector case prepares the corresponding
untransposed input instead. Verification interprets the resulting storage in
the same mathematical convention. The three-library matrix cases are 4×4 only.

Benchmarks cover the default packed `float` types for vectors with two to four elements and square matrices of order two to four, plus selected common, trigonometric, exponential, and transform functions. Matrix component-wise multiplication and division use the GLM references described above.

The `inverse` benchmark uses the same well-conditioned inputs for every implementation and times the entire inversion. The `multiply_precomputed_inverse_right/left` benchmarks use GLM to generate a shared inverse before timing. All implementations receive identical meaningful `float` bit patterns in their respective layouts and time `A * invB` and `invB * A` separately; these cases do not include inverse calculation.

Results report batch throughput in ns per object. `M3/GLM > 1` or `M3/DirectXMath > 1` means M3 took longer than that reference. Comparisons apply to the recorded CPU, compiler, data size, and workload.
