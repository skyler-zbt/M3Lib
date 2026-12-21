# Regression tests

Run commands from the M3Lib repository root. See [build options](../docs/BUILD.md) for toolchains, [performance comparisons](BENCHMARKS.md) for timing, and the [test history](DEV_HISTORY.md) for dated validation results.

## Running the tests

### Prepare references

Use Python 3.10 or newer and Git. For a full run, prepare both dependencies before building any test modules.

```sh
python tests/clone_glm.py
python tests/clone_directxmath.py
```

| Reference | Default checkout | Pinned commit |
| --- | --- | --- |
| [GLM](clone_glm.py) | `tests/third_party/glm` | `6f14f4792a0cde5d0cf2c910506724d61cb95834` |
| [DirectXMath](clone_directxmath.py) | `tests/third_party/DirectXMath` | `d9639569f69b0c3557ccfeeccca0c84f251555ab` |

The [helper](reference_checkout.py) clones into a new or empty directory. Git must serve the requested revision. An existing checkout is checked locally for the repository root, origin, revision, required headers and changes. A mismatch stops the command and leaves the checkout alone. An older checkout may point to a different revision.

- To test a different revision, pass `--ref` with a full commit, branch or tag. For an existing checkout the name must resolve locally to its current HEAD. To try upstream changes separately use `--ref master --destination build/glm-next` for GLM or `--ref main --destination build/directx-next` for DirectXMath. These separate checkouts do not change the test inputs.
- For a mirror, specify `--repository` with its URL or absolute local path. To test local work, pass `--allow-dirty` and preserve your patch with the results. The helper reports the actual HEAD. Builds alone do not enforce these checks.
- The adapters include the headers under the paths above. For a non-Windows DirectXMath installation, provide `sal.h` as described by [DirectXMath](https://github.com/microsoft/DirectXMath#compiler-support). A partial installation can pass initial header detection and fail on a transitive include.
- Run `python tests/test_reference_checkout.py` for offline controls using temporary local Git repositories.

### Xmake

For MSVC Debug, the debug runtime can display an abort dialog before the guard's signal handler runs. Run the regular programs without arguments. For unattended guards, configure with `xmake f -c -m debug --toolchain=msvc --runtimes=MD` and run `xmake test -v "test_arithmetic/*" "test_common_math/*" "test_division_output/*"`. This retains `/Od` and uses the release runtime for those three programs.

For GCC, first select the Debug configuration for [Windows](../docs/BUILD.md#windows-gcc) or [Linux](../docs/BUILD.md#other-toolchains). Changing only `-m` can reuse another compiler from the Xmake cache. Run the Debug suite, then switch to Release.

```sh
xmake test -v
xmake f -m release
xmake test -v
```

The [test configuration](xmake.lua) registers four independent import tests, ten regression programs and eleven isolated guards. To select one suite, run for example `xmake test -v "test_directxmath/*"`. Only the adapters selected by that target are built. In Windows GCC Debug builds, test support modules use `-O1` to avoid duplicate standard-library format symbols. The tested library and test sources retain their Debug settings.

Run `xmake test -v "test_import_*/*"` to check the [vector](test_import_vector.cpp), [matrix](test_import_matrix.cpp), [quaternion](test_import_quaternion.cpp) and [math](test_import_math.cpp) entry points. Each program imports just one module and needs no reference headers.

### mcpp

In PowerShell 7, run the numerical tests and the [guard script](run_mcpp_guards.ps1) with the same toolchain and profile. These commands use the [manifest](../mcpp.toml) defaults. For a development build, replace `release` with `dev` in both commands.

```powershell
mcpp test --profile release --strict
if ($LASTEXITCODE -ne 0) { throw 'Numerical tests failed' }
./tests/run_mcpp_guards.ps1 -Profile release
```

For [local GCC](../docs/BUILD.md#mcpp), pass the same `path:<GCC root>` value to `mcpp test --toolchain` and to the script’s `-Toolchain` option. For offline use, add `--offline` and `-Offline` respectively.

To select one default program, use `mcpp test test_geometry --strict` with your usual options. The `test-support` feature builds all three adapter modules even for a single test. A completely absent optional reference is allowed if the selected suite does not need it. After adding a missing checkout, use `mcpp clean` to rebuild previously cached adapters.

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
| [test_reference_checks](test_reference_checks.cpp) | None | Comparator limits, NaNs, infinities, signed zeros, exact integers and nested context |
| [test_arithmetic](test_arithmetic.cpp) | GLM | Construction, borrowed views, alignment, formatting, arithmetic, structured bindings |
| [test_common_math](test_common_math.cpp) | GLM | Interpolation, bounds, sign, thresholds and remainder rounding |
| [test_geometry](test_geometry.cpp) | GLM | Norms, signed spans, cancellation, critical angles and homogeneous projection |
| [test_transcendental](test_transcendental.cpp) | GLM | Powers, logarithms, trigonometry, unequal arguments, axes, endpoints and angles |
| [test_matrix](test_matrix.cpp) | GLM | Both vector product orders, matrix products, narrow scalar multiplication, transforms |
| [test_division_output](test_division_output.cpp) | GLM | Aliasing, floating division, error order and write-back guarantees |
| [test_inverse](test_inverse.cpp) | GLM | Pivoting, scaling, dependent inputs, residuals, errors and all-NaN fallback |
| [test_directxmath](test_directxmath.cpp) | DirectXMath | Float vectors of length 2–4, order-4 matrices, inverse and transforms |
| [test_quaternion](test_quaternion.cpp) | Both | Hand-computed rotations, composition order, matrices, normalization and errors |

The numerical suites import `m3`. [GLM](support/glm_reference.cppm) uses `GLM_FORCE_PURE` and [DirectXMath](support/directxmath_reference.cppm) uses `_XM_NO_INTRINSICS_`. Auto-vectorization can still occur. M3 entry `(column, row)` maps to DirectXMath `[row][column]`. Its row-vector transforms require transposing M3's matrix. The adapters copy coefficients individually so padding stays outside comparisons.

The [comparator](support/reference_checks.cppm) checks integer pairs exactly. The default floating tolerance is `64 × epsilon(Actual) × max(1, abs(expected))`. Relative checks replace the last factor with `abs(expected)`. Tiny results, signed zeros, non-finite values and exact regression inputs have separate checks. A reported check count includes repeated configurations and individual components.

`SKIP` identifies unavailable reference precision, exponent range or constant evaluation. GLM's scalar `long double` angle comparisons use double precision. The vector half-turn checks use an independent hexadecimal literal rounded to component precision. The rotation suite instantiates float and double. Only compile-time assertions establish constant evaluation.

The geometry suite probes `sqrt`, `abs` and `isfinite` for seven norm assertions per type (`float`, `double`). Common math probes `fmod`, `floor` and `abs` for two remainder assertions per type (also `long double`). Each skip reports the individual probe results. Runtime tests still exercise those ranges. Near zero, separate tests require exact powers of two and check sine and arctangent at ±epsilon against the adjacent representable values.

## M3-specific checks

- [Division](../docs/api/division.md) distinguishes reference-returning writes from `try_divide_into`. The latter returns `std::expected<void, DivideError>` and preserves the entire destination on failure, even when it aliases a divisor.
- [Inversion](../docs/api/matrix.md#try_inverse) checks both entry points against reference values, including both multiplication orders, affine and projective transforms, and point recovery near singularity. The tests cover signed permutations, both translation residuals, subnormal rounding, the overflow midpoint and loss of rank after rounding. They check [error categories](../docs/API.md#inverseerror) for `try_inverse` and quiet NaNs on `inverse` failure.
- For floating-point changes, compare builds with contraction enabled and disabled on a capable target. Keep the source, compiler, standard library, optimization level and test inputs fixed. Record the actual flags and any skipped checks.

## Benchmarks

For timing commands, parameters, sample validation and report interpretation see the [benchmark guide](BENCHMARKS.md) and [report columns](BENCHMARKS.md#reading-a-report). Benchmarks are separate from the default regression suite.
