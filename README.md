# M3Lib

[简体中文](README.zh-CN.md) · [API reference](docs/API.md) · [Build guide](docs/BUILD.md)

M3Lib (Modern · Module · Math) is a CPU graphics math library for game engines and real-time rendering. It provides fixed-size vectors, square matrices, quaternions, geometric functions and homogeneous transforms. The project is in early development and the API may change.

Use a C++26 compiler and standard library with named modules and `import std;`. The library itself requires no GLM or DirectXMath checkout.

> [!WARNING]
> **Toolchains using the MSVC compiler (`cl.exe`) are temporarily unavailable.** When an intermediate module imports a dependency without re-exporting it, MSVC can miss a reachable class template partial specialization and select the primary template. On Windows, use [GCC (MSYS2 UCRT64)](docs/BUILD.md#windows-gcc) for now.

Use `import m3;` for all public types and operations. Matrices store columns and act on column vectors. For operations such as [matrix inversion](docs/api/matrix.md#try_inverse), a checked call returns the result or a specific error in `std::expected`.

## Quick example

Compute the dot product of a vector with itself.

```cpp
import std;
import m3;

int main() {
  const m3::vec3 v{1.f, 2.f, 3.f};
  std::println("{}", m3::dot(v, v));
}
```

Possible output

```text
14
```

## Build

The [`m3` module](m3/m3.cppm) and its interface sources are in [`m3/`](m3/). The repository includes Xmake and mcpp configurations. See the [build guide](docs/BUILD.md) for platform commands and tested configurations.

## Documentation

- [API reference](docs/API.md) · [Current design decisions](docs/CURRENT_DECISIONS.md) · [Development history](docs/DEV_HISTORY.md)
- [Regression tests](tests/README.md) · [Benchmarks](tests/benchmarks/README.md)
- The [GLSL built-in functions chapter](https://docs.vulkan.org/glsl/latest/chapters/builtinfunctions.html) defines the shader functions. See the M3Lib API reference for supported inputs and error behavior.

## License

[Apache License 2.0](LICENSE) · [NOTICE](NOTICE)
