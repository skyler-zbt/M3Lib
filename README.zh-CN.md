# M3Lib

[English](./README.md)

M3Lib（Modern · Module · Math）是一个模块化的 C++ 图形数学库，面向 CPU 侧的图形编程、游戏引擎与实时渲染。

- 向量和方阵类型，提供 GLSL 风格的向量别名
- 矩阵逐分量运算和浮点方阵显式求逆
- 通用、几何、三角和指数函数，以及基础变换函数

M3Lib 处于早期开发阶段，API、模块和行为可能变化。

## 平台与编译器

| 平台 | GCC | Clang | MSVC |
| --- | --- | --- | --- |
| Linux x64 | 曾在 Fedora 上测试（GCC 16） | 待验证 | — |
| Windows x64 | 构建及测试已验证（MSYS2 UCRT64，GCC 16.2.0，Debug/Release） | 构建及测试已验证（MSYS2 CLANG64，Clang 23.1.5 + libc++，Debug） | 构建及测试已验证（MSVC 19.51，Release） |
| macOS | 待验证 | 待验证 | — |

Windows x64 的 clang-cl 22.1.3 + MSVC STL（Debug）也已通过构建及测试。上述 Clang/MSVC 工具链的部分 `<cmath>` 调用仍不支持编译期求值。

## 构建

默认构建使用支持 C++26、C++ Modules 和 `import std` 的 GCC。

### xmake

未指定工具链时，仓库为 Linux x64 配置 GCC，为 Windows x64 配置 MinGW UCRT64。使用 xmake 内置的 `--toolchain` 参数切换编译器。

```sh
xmake f -m debug
xmake build M3Lib
```

如果 xmake 在 Windows 上无法自动找到 MinGW，使用 `xmake f -m debug --mingw=<path-to-ucrt64>` 指定 SDK 路径。

切换工具链时重新配置，然后运行 `xmake build M3Lib`：

```sh
# Windows GCC（MSYS2 UCRT64）
xmake f -c -m debug --toolchain=mingw
# Linux GCC
xmake f -c -m debug --toolchain=gcc
# Linux Clang，使用 libc++
xmake f -c -m debug --toolchain=clang
# Windows MSYS2 CLANG64，使用 libc++（将 <clang64>/bin 放在 PATH 首位）
xmake f -c -p mingw -a x86_64 -m debug --toolchain=clang --mingw=<path-to-clang64>
# Windows Clang，使用 MSVC ABI 和参数风格
xmake f -c -m debug --toolchain=clang-cl
# Windows MSVC
xmake f -c -m debug --toolchain=msvc
```

编译器专用参数在 [库目标配置](./m3/xmake.lua) 的 `on_config` 分支中维护。GCC 添加 `stdc++exp` 链接库，Clang 添加 libc++（链接库名为 `c++`），clang-cl 和 MSVC 分支预留。Linux 的 `-B/usr/bin` 也仅应用于 GCC。临时附加参数可通过 `xmake f --cxxflags=... --cxflags=... --ldflags=...` 传入。

### mcpp

使用 mcpp 2026.11.16.1 或更新版本，在仓库根目录构建库。这个版本支持项目清单中声明的测试特性。 [mcpp 配置](./mcpp.toml)

```sh
mcpp build
```

默认工具链为 `gcc@16.1.0`，离线构建需要 mcpp 已缓存该工具链。使用已有的 GCC 安装时，传入 `--toolchain path:<gcc-install-dir>`，并确保 `PATH` 中可以找到 Ninja。

在 Windows 上，mcpp 2026.11.18.1 使用系统 MSVC 构建 Release 源文件时会传入 `/utf-8 /DNDEBUG`。默认的 `std.ifc` 构建缺少这两个选项，导入时会出现 C5050 警告。在 PowerShell 7 中执行以下命令，可让本次 Release 构建中的标准库模块和项目源文件使用一致的选项。

```powershell
pwsh -NoProfile -Command {
    $env:CL += ' /utf-8 /DNDEBUG'
    mcpp build --toolchain msvc@system --release
    exit $LASTEXITCODE
}
```

构建 Release 二进制包时，在同一代码块内执行 `mcpp pack M3Lib --toolchain msvc@system --release`。使用该 mcpp/MSVC 组合的调用方也可在相同环境中构建 Release 应用。

## 最小示例

在独立的 xmake 工程中，将本仓库放到 `vendor/M3Lib`，在应用的 `xmake.lua` 中引入库目录。应用目标会继承库的语言版本和链接选项。只有测试和基准目标需要下载用于对照的第三方库。

```lua
add_rules("mode.debug", "mode.release")
includes("vendor/M3Lib/m3")

target("example")
    set_kind("binary")
    add_deps("M3Lib")
    add_files("main.cpp")
```

将下面的程序保存为 `main.cpp`，用上文对应的工具链配置应用工程，再执行 `xmake build example` 和 `xmake run example`。向量 (1, 2, 3) 与自身的点积为 14，程序应返回 0。

```cpp
import m3;

int main() {
    const m3::vec3 v{1.0f, 2.0f, 3.0f};
    return m3::dot(v, v) == 14.0f ? 0 : 1;
}
```

## 文档

- [接口说明](./docs/API.md)
- [测试与性能基准](./tests/README.md)
- [开发总记录](./docs/DEV_HISTORY.md)
- [GLSL 4.60 规范](./docs/GLSLangSpec.4.60.pdf)

## 许可证

[Apache License 2.0](./LICENSE)
