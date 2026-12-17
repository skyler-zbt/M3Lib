# Building M3Lib

[Home](../README.md) · [简体中文](BUILD.zh-CN.md) · [Tests](../tests/README.md)

Run the commands from the repository root. For other build systems, the module interface sources are `m3/**/*.cppm` and the public entry point is [`m3/m3.cppm`](../m3/m3.cppm). Build the interfaces and their consumers with the same compiler, ABI, C++ mode and standard library. Reconfigure after changing any of these.

## Xmake

When no toolchain is specified, the [root configuration](../xmake.lua) selects GCC on Linux and MinGW UCRT64 on Windows. The [library target](../m3/xmake.lua) propagates C++26 and link requirements to its dependents. Choose the configuration for your environment, then run `xmake build M3Lib`.

### Windows GCC

Put the MSYS2 UCRT64 `bin` directory first on `PATH`. In PowerShell, derive the installation directory from the location of `g++.exe`.

```powershell
$gccRoot = (Get-Item (Get-Command g++.exe).Source).Directory.Parent.FullName
xmake f -c -m debug --toolchain=mingw --mingw="$gccRoot"
```

Omit `--mingw` if Xmake detects the toolchain automatically. If you set it manually, pass the directory containing `bin`.

### Other toolchains

Put the matching runtime’s `bin` directory first on `PATH` and choose one of the following commands.

```sh
# Windows / MSYS2 CLANG64
xmake f -c -p mingw -a x86_64 -m debug --toolchain=clang
# Windows / Visual Studio
xmake f -c -m release --toolchain=msvc
xmake f -c -m debug --toolchain=clang-cl
# Linux / GCC
xmake f -c -m debug --toolchain=gcc
```

GCC links `stdc++exp`. For the GNU-style Clang driver, the library target adds `c++` to the link. On Linux, selecting the driver alone does not ensure that the libc++ headers, the `std` module and the linked runtime match. This combination is unverified. Compare the compiler options from `xmake build -v M3Lib` with the application’s link log.

## mcpp

The [manifest](../mcpp.toml) requires mcpp 2026.11.16.1 or later for test feature selection. The default toolchain is `gcc@16.1.0`.

```sh
mcpp build --release --strict
```

For local GCC, put Ninja on `PATH` and select the same toolchain for the library, numerical tests and termination tests. In PowerShell, use `$gccRoot` from the [Windows GCC example](#windows-gcc) and append `--toolchain "path:$gccRoot"`. Add `--offline` if the toolchain and dependencies are already available.

A library-only source checkout needs `mcpp.toml` and `m3/`. The test adapters and benchmark platform layer are opt-in. See [test features](../tests/README.md#running-the-tests).

### MSVC C5050 and packaging

With mcpp 2026.11.18.1 and system MSVC, `std.ifc` could omit the Release flags `/utf-8 /DNDEBUG` applied to the importing sources. If C5050 reports that mismatch, apply matching flags in a separate PowerShell process.

```powershell
pwsh -NoProfile -Command {
    $env:CL += ' /utf-8 /DNDEBUG'
    mcpp build --toolchain msvc@system --release
    exit $LASTEXITCODE
}
```

To build a Release binary package, use `mcpp pack M3Lib --toolchain msvc@system --release` in the same environment. Consumers need compatible settings. [Packaging history](DEV_HISTORY.md#2026-12-10--repair-vecmat-call-paths-and-package-the-module-interfaces)

## Verification scope

| Environment | Evidence |
| --- | --- |
| Windows x64 · GCC 16.2.0 | [Regression tests on 2026-12-17](../tests/DEV_HISTORY.md#2026-12-17--cross-toolchain-regressions-and-benchmarks) covered Xmake 3.1.3, mcpp 2026.12.13.2 and direct module builds. |
| Windows x64 · Clang 23.1.5 | Direct libc++ builds with and without floating-point contraction. |
| Windows x64 · MSVC 19.52 | [Regression tests on 2026-12-17](../tests/DEV_HISTORY.md#2026-12-17--cross-toolchain-regressions-and-benchmarks) covered the full Release suite, regular Debug programs and a separate Debug guard run using `/MD`. |
| Windows x64 · clang-cl | [Module tests on 2026-12-10](../tests/DEV_HISTORY.md#2026-12-10--prefer-module-imports-in-test-cases) covered the quaternion target in Debug mode. |
| Linux x64 | The available records cover development and use of earlier versions on Fedora with GCC 16. |
| macOS | No verification results are recorded. |

A [manual Windows build on 2026-11-09](../tests/DEV_HISTORY.md#2026-11-09--check-windows-clang-compatibility) passed five of seven numerical suites with Clang and libstdc++. A [full regression run](../tests/README.md#planned-toolchain-check) is planned for this combination. It will verify that the headers, the `std` module and the final link all use libstdc++.

Some `<cmath>` calls remain dependent on the toolchain's constant-evaluation support. Runtime test results alone cannot establish that a call is a valid constant expression.

## Offline reference

Chapter 8 of the local [GLSL 4.60.8 specification](GLSLangSpec.4.60.pdf) describes the related built-in functions. See the [Khronos OpenGL registry](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.4.60.pdf) for the specification series. The local copy has SHA-256 `b22b0c0967a1254c8a3487394d8a3bf72cd8a35a872a43c8a01e03bab3eeb468`.
