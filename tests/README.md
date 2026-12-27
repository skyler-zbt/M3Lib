# Testing M3Lib

Run commands from the repository root. Use Python 3.10 or later and Git.
The [scripts](scripts/) use the Python standard library on Windows and Linux.
Substitute `python3` for `python` if needed.

| Directory | Contents |
| --- | --- |
| [imports](imports/) | Four programs that import individual M3 modules |
| [regression](regression/) | Numerical tests, comparator checks and guard cases |
| [support](support/) | Shared test modules and the mcpp header dependency |
| [benchmarks](benchmarks/README.md) | Timing programs, shared kernels and report guide |
| [consumer](consumer/xmake.lua) | Standalone project using only the library |
| [scripts](scripts/) | Dependency updates, guards, benchmarks and offline script tests |

See the [build guide](../docs/BUILD.md) for toolchain options and the [test history](DEV_HISTORY.md) for dated results.

## Running the tests

### Prepare references

Run the [fetch script](scripts/fetch.py) before a full test run and whenever you want a new comparison against upstream.

```sh
python tests/scripts/fetch.py
```

| Library | Update just this library | Checkout |
| --- | --- | --- |
| [GLM](https://github.com/g-truc/glm) | `python tests/scripts/fetch.py glm` | `tests/third_party/glm` |
| [DirectXMath](https://github.com/microsoft/DirectXMath) | `python tests/scripts/fetch.py directxmath` | `tests/third_party/DirectXMath` |

Each invocation follows the remote's current default branch, including unreleased changes. The script clones into an empty or missing directory and fast-forwards existing clean checkouts. It checks the origin and headers and prints the actual commit IDs. Local edits, untracked files, divergent history and unexpected origins stop the update. A network failure returns a nonzero status. Builds, tests and benchmarks use the local copies without fetching again.

For a single library, `--repository` selects a Git mirror or local repository and `--destination` overrides its checkout path. The adapters always read from the paths in the table. On non-Windows systems, provide `sal.h` as described by [DirectXMath](https://github.com/microsoft/DirectXMath#compiler-support).

To test the Python tools offline, run `python -m unittest discover -s tests/scripts -v`. These tests use temporary Git repositories, benign child processes and simulated build commands.

### Xmake

Select a [toolchain](../docs/BUILD.md#xmake) first. Run the full suite in Debug and Release or choose a group.

```sh
xmake test -v
xmake f -m release
xmake test -v
```

| Command | Selection |
| --- | --- |
| `xmake test -v --group=regular` | Four independent imports and ten regression programs |
| `xmake test -v --group=guards` | Eleven isolated termination checks |
| `xmake test -v "test_import_*/*"` | [Vector](imports/test_import_vector.cpp), [matrix](imports/test_import_matrix.cpp), [quaternion](imports/test_import_quaternion.cpp) and [math](imports/test_import_math.cpp), without reference headers |
| `xmake test -v "test_directxmath/*"` | DirectXMath tests only |

The vector, matrix and quaternion import tests each use `std` and a single M3Lib module to check formatting. The [matrix test](imports/test_import_matrix.cpp) also checks the tuple traits of `M::column_type`, modifies a column through a structured binding and formats it independently. Keep `m3.vector` and `m3` out of that test so a direct import cannot mask a missing specialization.

**MSVC Debug** can show an abort dialog before a guard handles the signal. Use `--group=regular` with the debug runtime. To run the guards unattended with the release runtime, configure with `xmake f -c -m debug --toolchain=msvc --runtimes=MD` first.

The [Xmake targets](xmake.lua) build only the selected adapters. On Windows, GCC Debug builds use `-O1` for test support modules to avoid duplicate standard-library format symbols. The library and test sources retain their Debug settings.

### mcpp

Use the same profile, toolchain and native target for the numerical tests and the [guard script](scripts/guards.py). Run the guards after the regular tests pass.

```sh
mcpp test --profile release --strict
python tests/scripts/guards.py --profile release
```

Use `dev` in both commands for a development build. Both accept `--offline`, `--target` and `--toolchain`, including `--toolchain "path:<GCC root>"` for [local GCC](../docs/BUILD.md#mcpp). The script also accepts `MCPP_TOOLCHAIN`. Run `python tests/scripts/guards.py --help` for executable, timeout and output options.

Run `mcpp test --list` to inspect discovery or `mcpp test test_geometry --strict` to select one program. The [manifest](../mcpp.toml) limits discovery to imports and regressions. The `test-support` feature builds all three adapter modules even for a single test. A completely absent optional reference is allowed if the selected suite does not need it. After adding a missing checkout, use `mcpp clean` to rebuild previously cached adapters.

### Interpreting guard results

Each guard runs in its own process. The [fixture](support/reference_checks.cppm) handles `SIGABRT` and exits with status 0. Returning normally or failing to install the handler gives 1, an unknown option gives 2, and `std::terminate` gives 3. A failure to launch, a timeout or an unrelated crash fails verification.

| Program | Guard cases |
| --- | --- |
| `test_arithmetic` | Negating a matrix containing the signed minimum |
| `test_common_math` | Reversed clamp bounds and absolute value of the signed minimum, each scalar and vector |
| `test_division_output` | Vector and matrix typed null pointers, vector bounds, column bounds, row bounds, negating a vector containing the signed minimum |

The mcpp script first runs three invalid-argument controls. It requires status 2 from each dispatcher before running the eleven guards. Inspect `build/mcpp-validation/guards/<profile>/summary.json` for the selected options, executable paths, target configurations and process results. The launch logs record mcpp's reported compiler and target.

## Checking Clang's standard library

Use the [build guide](../docs/BUILD.md#other-toolchains) to select the standard library. Follow the [consumer instructions](../docs/BUILD.md#check-a-consuming-application) to test the [standalone example](consumer/xmake.lua) in its own directory. Its only project dependency is M3Lib, and the README example must print `14`.

In a verbose build, check the include search paths, the source of the `std` module and the link command together. Inspect direct dependencies of the executable as well. A successful link can still pull in both libc++ and libstdc++. After changing runtimes, reconfigure and repeat these checks, then test an incremental build. Keep clang-cl with MSVC STL separate from both GNU-style Clang configurations.

## Reference results

| Program | Required reference | Main coverage |
| --- | --- | --- |
| [test_reference_checks](regression/test_reference_checks.cpp) | None | Comparator limits, NaNs, infinities, signed zeros, exact integers and nested context |
| [test_arithmetic](regression/test_arithmetic.cpp) | GLM | Construction, borrowed views, alignment, formatting, arithmetic, structured bindings |
| [test_common_math](regression/test_common_math.cpp) | GLM | Interpolation, bounds, sign, thresholds and remainder rounding |
| [test_geometry](regression/test_geometry.cpp) | GLM | Norms, signed spans, cancellation, critical angles and homogeneous projection |
| [test_transcendental](regression/test_transcendental.cpp) | GLM | Powers, logarithms, trigonometry, unequal arguments, axes, endpoints and angles |
| [test_matrix](regression/test_matrix.cpp) | GLM | Both vector product orders, matrix products, narrow scalar multiplication, transforms, column formatting |
| [test_division_output](regression/test_division_output.cpp) | GLM | Aliasing, floating division, error order and write-back guarantees |
| [test_inverse](regression/test_inverse.cpp) | GLM | Pivoting, scaling, dependent inputs, residuals, errors and all-NaN fallback |
| [test_directxmath](regression/test_directxmath.cpp) | DirectXMath | Float vectors of length 2–4, order-4 matrices, inverse and transforms |
| [test_quaternion](regression/test_quaternion.cpp) | Both | Hand-computed rotations, composition order, matrices, normalization, errors and coefficient formatting |

The numerical suites import `m3`. [GLM](support/glm_reference.cppm) uses `GLM_FORCE_PURE` and [DirectXMath](support/directxmath_reference.cppm) uses `_XM_NO_INTRINSICS_`. Auto-vectorization can still occur. M3 entry `(column, row)` maps to DirectXMath `[row][column]`. Its row-vector transforms require transposing M3's matrix. The adapters copy coefficients individually so padding stays outside comparisons.

The [comparator](support/reference_checks.cppm) checks integer pairs exactly. The default floating tolerance is `64 × epsilon(Actual) × max(1, abs(expected))`. Relative checks replace the last factor with `abs(expected)`. Tiny results, signed zeros, non-finite values and exact regression inputs have separate checks. A reported check count includes repeated configurations and individual components.

`SKIP` identifies unavailable reference precision, exponent range or constant evaluation. GLM's scalar `long double` angle comparisons use double precision. The vector half-turn checks use an independent hexadecimal literal rounded to component precision. The rotation suite instantiates float and double. Only compile-time assertions establish constant evaluation.

The geometry suite probes `sqrt`, `abs` and `isfinite` for ten norm assertions per type (`float`, `double`). Common math probes `fmod`, `floor` and `abs` for two remainder assertions per type (also `long double`). Each skip reports the individual probe results. Runtime tests still exercise those ranges. Near zero, separate tests require exact powers of two and check sine and arctangent at ±epsilon against the adjacent representable values.

## M3-specific checks

- [Division](../docs/api/division.md) distinguishes reference-returning writes from `try_divide_into`. The latter returns `std::expected<void, DivideError>` and preserves the entire destination on failure, even when it aliases a divisor.
- [Inversion](../docs/api/matrix.md#try_inverse) checks both entry points against reference values, including both multiplication orders, affine and projective transforms, and point recovery near singularity. The tests cover signed permutations, both translation residuals, subnormal rounding, the overflow midpoint and loss of rank after rounding. They check [error categories](../docs/API.md#inverseerror) for `try_inverse` and quiet NaNs on `inverse` failure.
- For floating-point changes, compare builds with contraction enabled and disabled on a capable target. Keep the source, compiler, standard library, optimization level and test inputs fixed. Record the actual flags and any skipped checks.

## Benchmarks

For timing commands, parameters, sample validation and report interpretation see the [benchmark guide](benchmarks/README.md) and [report columns](benchmarks/README.md#reading-a-report). Benchmarks are separate from the default regression suite.
