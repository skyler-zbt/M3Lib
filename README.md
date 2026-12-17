# M3Lib

[简体中文](README.zh-CN.md) · [API reference](docs/API.md) · [Build guide](docs/BUILD.md)

M3Lib (Modern · Module · Math) is a CPU graphics math library for game engines and real-time rendering. It provides fixed-size vectors, square matrices, quaternions, geometric functions and homogeneous transforms. The project is in early development and the API may change.

Use a C++26 compiler and standard library with named modules and `import std;`. The library itself requires no GLM or DirectXMath checkout.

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

- [API reference](docs/API.md) · [Development history](docs/DEV_HISTORY.md)
- [Regression tests](tests/README.md) · [Benchmarks](tests/BENCHMARKS.md)
- [GLSL 4.60.8, chapter 8](docs/GLSLangSpec.4.60.pdf) defines the built-in functions. See the M3Lib API reference for supported inputs and error behavior.

## License

[Apache License 2.0](LICENSE) · [NOTICE](NOTICE)
