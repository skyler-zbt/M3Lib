# Performance comparisons

Run one comparison at a time from the repository root on Windows or Linux.
[Prepare both libraries](../README.md#prepare-references) first. The
[Python runner](../scripts/benchmark.py) uses both for regression tests.
It keeps the local checkouts fixed during a run.

```sh
python tests/scripts/benchmark.py glm
python tests/scripts/benchmark.py threeway
```

| Mode | Workload | Regressions | Default output parent |
| --- | --- | --- | --- |
| `glm` | 74 cases including 2×2 and 3×3 matrices and transcendental functions | Debug and Release | `build/glm-comparison/` |
| `threeway` | 45 cases covering vectors and 4×4 matrices with GLM and DirectXMath | Release | `build/threeway-comparison/` |

The runner uses the configured [Xmake toolchain](../../docs/BUILD.md#xmake),
rebuilds the Release targets and saves a verbose log. Each comparison creates
a new directory under `--output-directory`. Use `--mingw <root>` to select
MinGW explicitly or `--jobs N` to limit Xmake's parallel jobs.

Use `--skip-guards` to run the 14 regular programs without the three termination
checks when [MSVC Debug](../README.md#xmake) might show interactive dialogs.
The report records this choice. To time a program without running tests,
[run the executable directly](#running-an-executable-directly).

## Parameters

| Script | Executable | Meaning |
| --- | --- | --- |
| `--count` | `--count` | Objects per batch, 64 through 1,048,576. Default 4,096. |
| `--samples` | `--samples` | An odd number from 3 to 15 for `glm` (default 7) or a multiple of 6 from 6 to 60 for `threeway` (default 12). |
| `--min-sample-ms` | `--min-ms` | Calibration target in milliseconds, finite and between 1 and 200 inclusive. Default 12. |
| `--cpu` | `--cpu` | Preferred logical CPU, a nonnegative integer. Default 2. If unavailable, the first allowed CPU is selected. Failure to set thread affinity stops the run. |
| `--first` | `--first` | Two libraries only. Start each case with `m3` (default) or `glm`, then alternate. |
| Chosen by the script | `--raw-output` | Optional new CSV path in an existing directory. Existing files are rejected. |

With seven samples the starting library runs first four times. To check the
effect of order, repeat the same configuration with `--first glm` and compare
the two sets of raw samples. Three-library runs cycle through `012`, `120`,
`201`, `210`, `102` and `021`, where 0 denotes M3, 1 GLM and 2 DirectXMath.

## Running an executable directly

The [Xmake targets](../xmake.lua) are explicit. Building only `benchmark_glm`
requires GLM. The three-library target and the [mcpp benchmark
feature](../../mcpp.toml) use both references. For example, these commands run a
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
The [shared runner](benchmark_run.hpp) checks the full numeric arguments
before setting affinity. It buffers raw samples in memory and exclusively creates
the output file after all cases succeed. Use the exit code to distinguish a
complete run from partial output.

## Reading a report

Start with `summary.md`. The runner publishes it after validating the case list,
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
  compiler field defaults to `unknown` without `M3_BENCH_COMPILER`. The runner
  queries the compiler in the exported command separately. Configuration,
  regression and compilation database logs are kept alongside the report.

## What the timings include

For each case, the runner doubles the batch repetitions until the fastest
library reaches the calibration target. The sample uses the same repetition
count for every library. It divides elapsed time by repetitions and objects
per batch. Each repetition includes loading a volatile function pointer and
calling the batch kernel. Allocation, conversion, verification, checksum
reduction and file I/O occur outside the timed loop.

The [shared kernels](benchmark_common.hpp) use deterministic, mostly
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
