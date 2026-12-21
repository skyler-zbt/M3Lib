# Building M3Lib

[Home](../README.md) · [简体中文](BUILD.zh-CN.md) · [Tests](../tests/README.md)

Run the commands from the repository root. For other build systems, the module interface sources are `m3/**/*.cppm` and the public entry point is [`m3/m3.cppm`](../m3/m3.cppm). Build the interfaces and their consumers with the same compiler, ABI, C++ mode and standard library. Reconfigure after changing any of these.

## Xmake

When no toolchain is specified, the [root configuration](../xmake.lua) selects GCC on Linux and MinGW UCRT64 on Windows. Xmake uses the platform's default architecture unless you specify `-a`. The [library target](../m3/xmake.lua) propagates C++26 and link requirements to its dependents. Choose the configuration for your environment, then run `xmake build M3Lib`.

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
# Linux / Clang with libstdc++
xmake f -c -m release --toolchain=clang --runtimes=stdc++_shared
# Linux / Clang with libc++
xmake f -c -m release --toolchain=clang --runtimes=c++_shared
```

Clang uses the standard library selected by the toolchain. Install its headers, module sources and link libraries. On Fedora the libc++ configuration needs `libcxx-devel` and `libcxxabi-devel`. Use a separate build directory for each runtime or reconfigure with `-c` when switching.

M3Lib keeps `stdc++exp` on the GCC link line and also supplies it for MinGW Clang with an explicit `stdc++_shared` or `stdc++_static` runtime. The Windows libstdc++ 16 implementation of `std::println` in the README example needs this library. Check the executable's imports even if you request static linking. With CLANG64 23.1.8, UCRT64 and Xmake 3.1.3, the `stdc++_static` example still imported `libstdc++-6.dll`.

### Windows Clang with UCRT64 libstdc++

MSYS2 CLANG64 defaults to libc++. Selecting `--runtimes=stdc++_shared` alone can leave Clang unable to find the libstdc++ module. Install CLANG64 Clang and its dependency scanner plus UCRT64 GCC with the C++ module sources. In a fresh PowerShell 7 session, adjust `$msys` to your installation. This example configures local copies of the tools and leaves the MSYS2 installation unchanged.

```powershell
$msys = 'C:/msys64'
$clang = "$msys/clang64/bin"
$driver = New-Item -ItemType Directory -Force -Path build/clang-ucrt64
$resource = & "$clang/clang++.exe" -print-resource-dir
foreach ($exe in 'clang.exe', 'clang++.exe', 'clang-scan-deps.exe') {
    Copy-Item -LiteralPath "$clang/$exe" -Destination $driver
}
@(
    "--sysroot=""$msys/ucrt64"""
    "-resource-dir=""$resource"""
    '-stdlib=libstdc++'
    '--rtlib=libgcc'
    '--unwindlib=libgcc'
) | Set-Content -Encoding utf8NoBOM "$driver/clang++.cfg"
$env:Path = "$driver;$clang;$msys/ucrt64/bin;$env:Path"
$manifest = clang++ "-print-file-name=libstdc++.modules.json"
if (!(Test-Path -LiteralPath $manifest -PathType Leaf)) { throw "Missing $manifest" }
$manifest
xmake f -P . -c -p mingw -a x86_64 -m release --toolchain=clang --runtimes=stdc++_shared
xmake build -P . -v M3Lib
```

The manifest should resolve under `ucrt64/lib` and the build should compile UCRT64's `bits/std.cc`. In the same shell, run the standalone check below with `-p mingw -a x86_64` added to its configuration. From the repository root, inspect the imports with `llvm-readobj --coff-imports tests/consumer/build/mingw/x86_64/release/m3_consumer.exe`. Expect `libstdc++-6.dll` and no `libc++.dll`. Close this shell before switching back to CLANG64 libc++.

### Check a consuming application

The [standalone project](../tests/consumer/xmake.lua) builds the [README example](../tests/consumer/main.cpp) against `m3/` and checks for output `14`. It needs no reference libraries. Enter its directory to keep Xmake's configuration cache separate from the repository build. This example uses Linux Clang with libstdc++. Substitute the platform, architecture, compiler and runtime options from your configuration.

```sh
cd tests/consumer
xmake f -P . -c -m release --toolchain=clang --runtimes=stdc++_shared
xmake test -P . -v
cd ../..
```

Check the `std` module source and final link in the verbose log. For shared libraries, inspect the executable's imports with `readelf -d` on Linux or `llvm-readobj --coff-imports` on Windows. A libstdc++ build should have no libc++ dependency, and vice versa.

If Xmake 3.1.3 compiles the same modules for each target or MSVC reports D9025, check for an extra C++20 flag before the inherited C++26 flag. Set `set_languages("c++26")` explicitly on consuming targets, as in the [test project](../tests/xmake.lua). The standalone check reads the language mode from M3Lib's public settings so it also detects a missing requirement.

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
| Windows x64 · Clang 23.1.8 | Xmake 3.1.3 built the standalone example with CLANG64 libc++ and with a driver configured for UCRT64 libstdc++ 16.2.0. Switching between them changed both the module source and the imported DLL. |
| Linux x86-64 | On Fedora 45, revision `1e6c6ec` passed Debug and Release tests with GCC 16.2.1 and Clang 23.1.6 with explicit libc++. Clang with libstdc++ passed in a separate copy with the extra `-lc++` removed. The current configuration still needs a Linux rerun. |
| macOS | No verification results are recorded. |

Some `<cmath>` calls remain dependent on the toolchain's constant-evaluation support. Runtime test results alone cannot establish that a call is a valid constant expression.

## GLSL reference

See the [GLSL built-in functions chapter](https://docs.vulkan.org/glsl/latest/chapters/builtinfunctions.html) online. For version 4.60.8, see chapter 8 of the [Khronos specification (PDF)](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.4.60.pdf).
