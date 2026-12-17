# 构建 M3Lib

[首页](../README.zh-CN.md) · [English](BUILD.md) · [测试指南](../tests/README.md)

以下命令在仓库根目录运行。使用其他构建系统时，模块接口源文件为 `m3/**/*.cppm`，公开入口为 [`m3/m3.cppm`](../m3/m3.cppm)。模块接口和使用方应使用相同的编译器、ABI、语言模式和标准库。更改后重新配置。

## Xmake

未指定工具链时，[根配置](../xmake.lua)在 Linux 默认选择 GCC，在 Windows 默认选择 MinGW UCRT64。[库目标](../m3/xmake.lua)向依赖方传递 C++26 和链接要求。选择与环境对应的配置命令，再运行 `xmake build M3Lib`。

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
```

GCC 链接 `stdc++exp`。使用 GNU 风格的 Clang 驱动时，库目标会添加 `c++` 链接项。在 Linux 上，仅选择驱动无法保证 libc++ 头文件、`std` 模块与最终运行库匹配。该组合尚未验证，可用 `xmake build -v M3Lib` 查看编译选项，并对照应用的链接日志。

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
| Linux x64 | 仅有早期版本在 Fedora 上使用 GCC 16 开发和运行的记录。 |
| macOS | 暂无验证记录。 |

[2026-11-09 的 Windows 手动构建](../tests/DEV_HISTORY.zh-CN.md#2026-11-09--检查-windows-上的-clang-兼容性)使用 Clang 搭配 libstdc++，通过了 7 组数值测试中的 5 组。计划为该组合增加[完整回归测试](../tests/README.md#planned-toolchain-check)，确认头文件、`std` 模块和最终链接均使用 libstdc++。

部分 `<cmath>` 调用的常量求值能力取决于工具链。运行期测试通过不能证明对应调用可常量求值。

## 离线参考资料

仓库中的 [GLSL 4.60.8](GLSLangSpec.4.60.pdf) 第 8 章用于对照内置函数。可从 [Khronos OpenGL 规范库](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.4.60.pdf) 查阅该系列规范。本地副本的 SHA-256 为 `b22b0c0967a1254c8a3487394d8a3bf72cd8a35a872a43c8a01e03bab3eeb468`。
