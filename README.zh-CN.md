# M3Lib

[English](README.md) · [API 参考](docs/API.zh-CN.md) · [构建指南](docs/BUILD.zh-CN.md)

M3Lib（Modern · Module · Math）面向游戏引擎和实时渲染中的 CPU 图形计算，提供固定维度向量、方阵、四元数、几何函数和齐次变换。项目处于早期开发阶段，接口可能变动。

需要支持 C++26、具名模块和 `import std;` 的编译器及标准库。构建库本身无需 GLM 或 DirectXMath。

> [!WARNING]
> **使用 MSVC 编译器（`cl.exe`）的工具链暂不可用。** 当中间模块导入依赖但未重新导出时，MSVC 可能忽略可达的类模板偏特化，误选主模板。Windows 用户可暂用 [GCC（MSYS2 UCRT64）](docs/BUILD.zh-CN.md#windows-gcc)。

通过 `import m3;` 即可使用全部公开类型和运算。矩阵按列存储，变换作用于列向量。对于[矩阵求逆](docs/api/matrix.zh-CN.md#try_inverse)等可能失败的操作，可以选择受检接口，通过 `std::expected` 取得结果或具体的错误原因。

## 最小示例

计算向量与自身的点积。

```cpp
import std;
import m3;

int main() {
  const m3::vec3 v{1.f, 2.f, 3.f};
  std::println("{}", m3::dot(v, v));
}
```

可能的输出

```text
14
```

## 构建

模块接口源文件位于 [`m3/`](m3/)，公开入口为 [`m3/m3.cppm`](m3/m3.cppm)。仓库提供 Xmake 和 mcpp 配置。各平台命令与验证记录见[构建指南](docs/BUILD.zh-CN.md)。

## 文档

- [API 参考](docs/API.zh-CN.md) · [现行设计决策](docs/CURRENT_DECISIONS.zh-CN.md) · [开发历史](docs/DEV_HISTORY.zh-CN.md)
- [回归测试](tests/README.md) · [性能基准](tests/benchmarks/README.md)
- [GLSL 规范的内置函数章节](https://docs.vulkan.org/glsl/latest/chapters/builtinfunctions.html)列出内置函数的定义。M3Lib 支持的输入范围和错误行为见 API 参考。

## 许可

[Apache License 2.0](LICENSE) · [NOTICE](NOTICE)
