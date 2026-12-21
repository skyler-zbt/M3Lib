# 构建 M3Lib

[首页](../README.zh-CN.md) · [English](BUILD.md) · [测试指南](../tests/README.md)

以下命令在仓库根目录运行。使用其他构建系统时，模块接口源文件为 `m3/**/*.cppm`，公开入口为 [`m3/m3.cppm`](../m3/m3.cppm)。模块接口和使用方应使用相同的编译器、ABI、语言模式和标准库。更改后重新配置。

## Xmake

未指定工具链时，[根配置](../xmake.lua)在 Linux 默认选择 GCC，在 Windows 默认选择 MinGW UCRT64。Xmake 采用平台默认架构，也可用 `-a` 指定架构。[库目标](../m3/xmake.lua)向依赖方传递 C++26 和链接要求。选择与环境对应的配置命令，再运行 `xmake build M3Lib`。

### Windows GCC

将 MSYS2 UCRT64 的 `bin` 目录放在 `PATH` 前部。在 PowerShell 中，可以从 `g++.exe` 的位置取得安装目录。

```powershell
$gccRoot = (Get-Item (Get-Command g++.exe).Source).Directory.Parent.FullName
xmake f -c -m debug --toolchain=mingw --mingw="$gccRoot"
```

如果 Xmake 能自动识别工具链，可省略 `--mingw`。手动指定时，传入包含 `bin` 的目录。

### 其他工具链

将对应运行库的 `bin` 目录放在 `PATH` 前部，选择以下一条配置命令。

```sh
# Windows / MSYS2 CLANG64
xmake f -c -p mingw -a x86_64 -m debug --toolchain=clang
# Windows / Visual Studio
xmake f -c -m release --toolchain=msvc
xmake f -c -m debug --toolchain=clang-cl
# Linux / GCC
xmake f -c -m debug --toolchain=gcc
# Linux / Clang + libstdc++
xmake f -c -m release --toolchain=clang --runtimes=stdc++_shared
# Linux / Clang + libc++
xmake f -c -m release --toolchain=clang --runtimes=c++_shared
```

Clang 使用工具链选定的标准库。请安装相应的头文件、模块源文件和链接库。Fedora 的 libc++ 配置需要 `libcxx-devel` 和 `libcxxabi-devel`。不同运行库可使用独立构建目录，也可在切换时用 `-c` 重新配置。

M3Lib 为 GCC 保留 `stdc++exp` 链接项。MinGW Clang 显式选择 `stdc++_shared` 或 `stdc++_static` 时也会获得该项。Windows libstdc++ 16 实现 README 示例中的 `std::println` 时需要此库。即使请求静态链接，也应检查最终程序的导入表。CLANG64 23.1.8 搭配 UCRT64 和 Xmake 3.1.3 实测时，使用 `stdc++_static` 的示例仍依赖 `libstdc++-6.dll`。

### Windows Clang 搭配 UCRT64 libstdc++

MSYS2 CLANG64 默认使用 libc++。只指定 `--runtimes=stdc++_shared` 时，Clang 仍可能找不到 libstdc++ 的标准库模块。请安装 CLANG64 的 Clang 和依赖扫描器，以及包含 C++ 模块源文件的 UCRT64 GCC。在新开的 PowerShell 7 会话中，把 `$msys` 改成实际安装目录。以下示例仅配置工具副本，保留 MSYS2 原有设置。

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

清单路径应位于 `ucrt64/lib` 下，构建日志应显示正在编译 UCRT64 的 `bits/std.cc`。在同一会话中执行下文的独立项目验证，配置命令加上 `-p mingw -a x86_64`。回到仓库根目录后，运行 `llvm-readobj --coff-imports tests/consumer/build/mingw/x86_64/release/m3_consumer.exe`。导入表应包含 `libstdc++-6.dll`，不应包含 `libc++.dll`。切回 CLANG64 自带的 libc++ 前请关闭此会话。

### 验证使用方程序

[独立项目](../tests/consumer/xmake.lua)仅引入 `m3/`，构建 [README 示例](../tests/consumer/main.cpp)并检查输出是否为 `14`，无需对照库。先进入示例目录，使 Xmake 的配置缓存与仓库根目录的构建相互独立。以下命令使用 Linux 上的 Clang 和 libstdc++，可按上面的配置替换平台、架构、编译器和运行库选项。

```sh
cd tests/consumer
xmake f -P . -c -m release --toolchain=clang --runtimes=stdc++_shared
xmake test -P . -v
cd ../..
```

在详细日志中核对 `std` 模块来源和最终链接命令。使用动态库时，Linux 可用 `readelf -d`、Windows 可用 `llvm-readobj --coff-imports` 检查可执行文件。选用 libstdc++ 的程序不应同时依赖 libc++，反之亦然。

如果 Xmake 3.1.3 为每个目标重复编译相同模块，或 MSVC 报告 D9025，请检查继承的 C++26 选项前是否多出 C++20 选项。可参照[测试配置](../tests/xmake.lua)，在使用方目标显式设置 `set_languages("c++26")`。独立项目从 M3Lib 的公开设置中读取语言模式，还能检出库遗漏公开语言要求的情况。

## mcpp

[项目清单](../mcpp.toml)的测试特性配置要求 mcpp 2026.11.16.1 或更高版本。默认选择 `gcc@16.1.0`。

```sh
mcpp build --release --strict
```

使用本地 GCC 时，将 Ninja 放入 `PATH`，并为库、数值测试和异常终止测试指定同一工具链。在 PowerShell 中，可用 [Windows GCC 示例](#windows-gcc)中的 `$gccRoot`，在构建命令后追加 `--toolchain "path:$gccRoot"`。工具链和依赖已就绪时可加 `--offline`。

单独构建库只需 `mcpp.toml` 和 `m3/`。测试适配器和基准平台代码按需启用，详见[测试特性](../tests/README.md#running-the-tests)。

### MSVC C5050 与打包

使用 mcpp 2026.11.18.1 和系统 MSVC 时，构建 `std.ifc` 可能缺少使用方的 Release 选项 `/utf-8 /DNDEBUG`。若 C5050 指出这一差异，可在独立 PowerShell 进程内统一选项。

```powershell
pwsh -NoProfile -Command {
    $env:CL += ' /utf-8 /DNDEBUG'
    mcpp build --toolchain msvc@system --release
    exit $LASTEXITCODE
}
```

构建 Release 二进制包时，在同样的环境中使用 `mcpp pack M3Lib --toolchain msvc@system --release`。使用方也需采用兼容的设置。[打包记录](DEV_HISTORY.zh-CN.md#2026-12-10--修复向量和矩阵运算并打包模块接口)

## 验证范围

| 环境 | 验证依据 |
| --- | --- |
| Windows x64 · GCC 16.2.0 | [2026-12-17 的回归测试](../tests/DEV_HISTORY.zh-CN.md#2026-12-17--跨工具链回归测试与性能测量)覆盖 Xmake 3.1.3、mcpp 2026.12.13.2 和独立模块构建。 |
| Windows x64 · Clang 23.1.5 | 使用 libc++ 独立构建，对照开启与关闭浮点运算融合。 |
| Windows x64 · MSVC 19.52 | [2026-12-17 的回归测试](../tests/DEV_HISTORY.zh-CN.md#2026-12-17--跨工具链回归测试与性能测量)覆盖 Release 全套、Debug 常规测试和单独使用 `/MD` 的 Debug 守卫测试。 |
| Windows x64 · clang-cl | [2026-12-10 的模块化测试](../tests/DEV_HISTORY.zh-CN.md#2026-12-10--测试程序改用模块导入)覆盖 Debug 四元数目标。 |
| Windows x64 · Clang 23.1.8 | Xmake 3.1.3 分别使用 CLANG64 自带的 libc++ 和为 UCRT64 libstdc++ 16.2.0 配置的驱动构建了独立示例。切换后，模块来源和导入的 DLL 同步变化。 |
| Linux x86-64 | Fedora 45 上，提交 `1e6c6ec` 在 GCC 16.2.1 以及显式选择 libc++ 的 Clang 23.1.6 下通过 Debug 和 Release 测试。Clang 搭配 libstdc++ 在仅移除多余 `-lc++` 的独立副本中通过。当前配置仍待 Linux 复测。 |
| macOS | 暂无验证记录。 |

部分 `<cmath>` 调用的常量求值能力取决于工具链。运行期测试通过不能证明对应调用可常量求值。

## GLSL 参考资料

可在线查阅 [GLSL 规范的内置函数章节](https://docs.vulkan.org/glsl/latest/chapters/builtinfunctions.html)。如需核对 4.60.8 版，请参阅 [Khronos 发布的规范（PDF）](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.4.60.pdf)第 8 章。
