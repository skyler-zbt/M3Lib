# Performance comparisons

Run these throughput benchmarks in Release on Windows or Linux. Both PowerShell
7 scripts run the regression suite, so [prepare GLM and DirectXMath](README.md)
before either comparison. Run one script at a time from the repository root.

Both scripts reuse the Xmake toolchain unless you specify `-Mingw`. The
two-library script runs Debug guards, which can open an
[MSVC abort dialog](README.md#xmake). For Windows GCC, select [MinGW](../docs/BUILD.md#windows-gcc)
first and pass `-Mingw $gccRoot` to either script. To measure only Release
throughput, [run the executable directly](#running-an-executable-directly).

```powershell
./tests/run_glm_comparison.ps1
./tests/run_threeway_comparison.ps1
```

| Script | Workload | Regressions | Default output parent |
| --- | --- | --- | --- |
| [M3 and GLM](run_glm_comparison.ps1) | 74 cases, including 2×2 and 3×3 matrices and transcendental functions | Debug and Release | `build/glm-comparison/` |
| [M3, GLM and DirectXMath](run_threeway_comparison.ps1) | 45 cases, comprising 27 basic vector operations, 6 other vector functions and 12 operations on 4×4 matrices | Release | `build/threeway-comparison/` |

The [shared script](support/benchmark_comparison.ps1) rebuilds the Release
targets with Xmake and saves the verbose build log. Each run creates a new
subdirectory under `-OutputDirectory`.

## Parameters

| Script | Executable | Meaning |
| --- | --- | --- |
| `-Count` | `--count` | Objects per batch, 64 through 1,048,576. Default 4,096. |
| `-Samples` | `--samples` | Samples per case. Two libraries use an odd number from 3 to 15, default 7. Three libraries use a multiple of 6 from 6 to 60, default 12. |
| `-MinSampleMs` | `--min-ms` | Calibration target in milliseconds, finite and between 1 and 200 inclusive. Default 12. |
| `-Cpu` | `--cpu` | Preferred logical CPU, a nonnegative integer. Default 2. If unavailable, the first allowed CPU is selected. Failure to set thread affinity stops the run. |
| `-First` | `--first` | Two libraries only. Start each case with `m3` (default) or `glm`, then alternate. |
| Chosen by the script | `--raw-output` | Optional new CSV path in an existing directory. Existing files are rejected. |

With seven samples the starting library runs first four times. To check the
effect of order, repeat the same configuration with `-First glm` and compare
the two sets of raw samples. Three-library runs cycle through `012`, `120`,
`201`, `210`, `102` and `021`, where 0 denotes M3, 1 GLM and 2 DirectXMath.

## Running an executable directly

The [Xmake targets](xmake.lua) are explicit. Building only `benchmark_glm`
requires GLM. The three-library target and the [mcpp benchmark
feature](../mcpp.toml) use both references. For example, these commands run a
short check without collecting a report directory.

```sh
xmake f -m release
xmake build benchmark_glm
xmake run benchmark_glm --count 64 --samples 3 --min-ms 1
```

```sh
mcpp build --features benchmark --release --strict
mcpp run --features benchmark --release benchmark_threeway -- --count 64 --samples 6 --min-ms 1
```

The executables write results to standard output and configuration and
diagnostics to standard error. Each option takes one value and may occur once.
The [shared runner](support/benchmark_run.hpp) checks the full numeric arguments
before setting affinity. It buffers raw samples in memory and exclusively creates
the output file after all cases succeed. Use the exit code to distinguish a
complete run from partial output.

## Reading a report

Start with `summary.md`. The scripts publish it after validating the case list,
sample counts, execution order, finite values and timing statistics against the
raw rows. A failed run can leave diagnostics in its own directory.

- `samples.csv` records each sample's order and nanoseconds per object.
  `results.csv` records batch size, repetitions, sample count, median, minimum,
  maximum, ratios of medians, checksums and maximum scaled errors. A ratio
  `M3/GLM` above 1 means M3 took longer than GLM on this workload.
- `benchmark-environment.txt` records the selected CPU, library versions,
  backends, sizes and alignments. `environment.json` includes the arguments,
  machine, executable and source hashes, reference revisions and compiler
  information. A header tree without its own Git checkout has revision
  `unknown`. Compare its header hashes when reproducing a run.
- `benchmark-build.log` contains the Release compilation and link commands.
  `target.json` and `compile_commands.json` are Xmake exports. The program's
  compiler field defaults to `unknown` without `M3_BENCH_COMPILER`. The scripts
  query the compiler in the exported command separately. Configuration,
  regression and compilation database logs are kept alongside the report.

## What the timings include

For each case, the runner doubles the batch repetitions until the fastest
library reaches the calibration target. The sample uses the same repetition
count for every library. It divides elapsed time by repetitions and objects
per batch. Each repetition includes loading a volatile function pointer and
calling the batch kernel. Allocation, conversion, verification, checksum
reduction and file I/O occur outside the timed loop.

The [shared kernels](support/benchmark_common.hpp) use deterministic, mostly
positive `float` inputs. Refraction uses normalized vectors and ratio 0.5.
`inverse` and `try_inverse` time the two M3 entry points separately on the
same strictly diagonally dominant matrices. `try_inverse` includes checking
success and storing the matrix. A failure stops the run. GLM and DirectXMath
time ordinary inversion in both rows.
For `multiply_precomputed_inverse_right` and `multiply_precomputed_inverse_left`,
GLM prepares the inverse once and every library receives the same coefficients.
These cases time multiplication alone. Component division uses GLM vector
division by column. Component multiplication uses `glm::matrixCompMult`.

M3 and GLM use packed vectors of 8, 12 or 16 bytes. The
[DirectXMath kernels](benchmark_threeway.cpp) use four-lane vectors even for
two- and three-component inputs. Matrix inputs are transposed and multiplication
order adjusted for the DirectXMath row-vector convention. The row-vector case
uses the original matrix. GLM and DirectXMath select scalar backends. Compiler
vectorization and differences in memory traffic can affect the measured
throughput.

Before calibration and after sampling, each meaningful component must be finite
and satisfy `abs(actual - GLM) / (1 + abs(GLM)) <= 64 * epsilon(float)`.
Near zero this behaves like an absolute error test. The report separates
`m3_max_scaled_error` and, where applicable, `directxmath_max_scaled_error`.
Agreement on these inputs gives no guarantee for other layouts, extreme values,
failure paths or application-level performance.

Refraction uses normalized inputs with the incident direction facing the surface
and an index ratio of 0.5. Older measurements used the other orientation.
Reports omit URL credentials, query strings and local origin paths. Review build
logs and paths before sharing the output directory.
