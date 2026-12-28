# 向量

[API 索引](../API.zh-CN.md) · [English](vector.md)

向量按下标顺序存储一至四个连续分量，支持按名称访问和结构化绑定。

## 目录

1. [类型](#类型)
2. [函数](#函数)
   1. [成员函数](#成员函数)
   2. [非成员函数](#非成员函数)
3. [辅助类](#辅助类)
4. [概要](#概要)
5. [示例](#示例)
6. [参阅](#参阅)

## 类型

由模块 `m3.vector` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`Vec`](#vec) | 一至四维向量（类模板） |
| [`vec2`](#类型别名) [`vec3`](#类型别名) [`vec4`](#类型别名) | 单精度浮点向量 |
| [`ivec2`](#类型别名) [`ivec3`](#类型别名) [`ivec4`](#类型别名) | 整数向量 |

## 函数

由模块 `m3.vector` 导出 · 命名空间 `m3`

### 成员函数

| 名称 | 说明 |
| --- | --- |
| [`Vec::Vec`](#vecvec) | 构造向量 |
| [`operator[]`](#分量访问) | 按下标访问分量 |
| [`x, y, z, w`](#分量访问) [`r, g, b, a`](#分量访问) [`s, t, p, q`](#分量访问) | 按位置、颜色或纹理坐标访问分量 |
| [`value_ptr`](#value_ptr) | 返回指向首分量的指针 |

### 非成员函数

| 名称 | 说明 |
| --- | --- |
| [`get`](#get) | 按编译期下标访问分量 |
| [`operator+`](#运算符) [`operator-`](#运算符) [`operator*`](#运算符) [`operator/`](#运算符) | 逐分量运算，除法不适用于 `bool` |
| [`operator+=`](#运算符) [`operator-=`](#运算符) [`operator*=`](#运算符) [`operator/=`](#运算符) | 将运算结果写回左操作数 |
| [`operator==`](#运算符) [`operator!=`](#运算符) | 比较两个向量是否相等 |

## 辅助类

导入 `m3.vector` 后可用 · 命名空间 `std`

| 名称 | 说明 |
| --- | --- |
| [`std::tuple_size`](#stdtuple_size-stdtuple_element) [`std::tuple_element`](#stdtuple_size-stdtuple_element) | 支持向量的结构化绑定 |
| [`std::formatter`](#stdformatter) | 用标准范围格式说明设置整个向量及其分量的输出格式 |

## 概要

`V` 表示 `Vec<L, T, Q>`。

### Vec

```cpp
template <int L, c_Arithmetic T, Qualifier Q = Qualifier::aligned_none>
requires c_ValidVecDimension<L>
class Vec;
```

拥有 `L` 个连续分量，下标从零开始。

#### 模板参数

| 参数 | 说明 |
| --- | --- |
| `L` | 分量数，取值为 1、2、3 或 4。 |
| `T` | 无 cv 限定的算术类型。 |
| `Q` | [向量对齐方式](types.zh-CN.md#qualifier) |

### 类型别名

| 名称 | 含义 |
| --- | --- |
| `vec2`, `vec3`, `vec4` | `Vec<2, float>`, `Vec<3, float>`, `Vec<4, float>` |
| `ivec2`, `ivec3`, `ivec4` | `Vec<2, int>`, `Vec<3, int>`, `Vec<4, int>` |

### 成员类型

| 成员类型 | 定义 |
| --- | --- |
| `value_type` | `T` |
| `qualifier_type` | `m3::Qualifier` |

### 成员常量

| 名称 | 含义 |
| --- | --- |
| `static constexpr int dimension` | `L` |

### Vec::Vec

```cpp
Vec() = default;                                                // (1)
constexpr explicit Vec(T scalar) noexcept;                      // (2)
constexpr Vec(const T& x, const T& y) noexcept;                  // (3)
constexpr Vec(const T& x, const T& y, const T& z) noexcept;      // (4)
constexpr Vec(const T& x, const T& y, const T& z,
              const T& w) noexcept;                             // (5)
template <class P, class Size>
constexpr explicit Vec(P&& ptr, Size count) noexcept;           // (6)
template <std::size_t N>
constexpr explicit Vec(const T (&values)[N]) noexcept;          // (7)
template <class U, std::size_t N>
constexpr explicit Vec(std::span<U, N> values) noexcept;        // (8)
```

(1) 所有分量初始化为零。

(2) 将每个分量设为 `scalar`。

(3)–(5) 按顺序复制实参，实参数量必须等于 `L`。

(6)–(8) 按顺序复制至多 `L` 个分量，忽略多余元素。来源可写或只读。

| 参数 | 说明 |
| --- | --- |
| `scalar` | 所有分量的初值。 |
| `x`, `y`, `z`, `w` | 按顺序给出的分量值。 |
| `ptr` | 可转换到 `const T*` 的指针或 `nullptr`。 |
| `count` | 可用的元素个数，类型为 `bool` 以外的整数。 |
| `values` | 与 `const T[]` 兼容的数组或跨度，静态长度 `N ≥ L`。 |

**前置条件**　对重载 (6)，若 `ptr` 非空且 `count > 0`，从 `ptr` 开始的同一数组中须有至少 `count` 个连续可读的元素。

**效果**　重载 (6) 在指针为空或 `count <= 0` 时构造零向量。长度不足时尾部补零。例如，若 `p` 为非空 `float*`，`m3::vec3{p, 2}` 复制 `p[0]` 和 `p[1]`，末分量为零。

**注解**　指针须配合元素个数使用。对于动态长度的 `span`，请传 `s.data(), s.size()`。定长数组或定长 `span` 可直接传给重载 (7) 或 (8)，长度不足或数组边界未知时编译失败。

不提供跨维度或跨元素类型的向量转换。`bool` 的标量和逐分量重载拒绝直接传入的指针。若要表达真假，请传 `ptr != nullptr`。若要复制布尔元素，请传 `ptr, count`。检查不涵盖用户自定义转换。

### 分量访问

```cpp
constexpr decltype(auto) operator[](this auto&& self, std::size_t i) noexcept;
constexpr decltype(auto) x(this auto&& self) noexcept;  // likewise for the other names
```

| `i` | 位置 | 颜色 | 纹理 | 条件 |
| --- | --- | --- | --- | --- |
| 0 | `x()` | `r()` | `s()` | `L ≥ 1` |
| 1 | `y()` | `g()` | `t()` | `L ≥ 2` |
| 2 | `z()` | `b()` | `p()` | `L ≥ 3` |
| 3 | `w()` | `a()` | `q()` | `L = 4` |

| 参数 | 说明 |
| --- | --- |
| `i` | 分量下标，范围为 `[0, L)`。 |

**返回值**　同一行的名称访问同一个分量。左值返回 `T&` 或 `const T&`，右值按值返回 `T`。

**错误处理**　越界下标触发 `std::abort`。访问不存在的具名分量会导致编译失败。

### value_ptr

```cpp
constexpr T* value_ptr() & noexcept;
constexpr const T* value_ptr() const & noexcept;
```

**返回值**　返回指向首分量的借用指针，可访问 `L` 个标量。使用指针时向量必须仍然存活。不能在临时向量上调用此成员。

### get

```cpp
template <std::size_t I> constexpr T& get(V& v) noexcept;              // (1)
template <std::size_t I> constexpr const T& get(const V& v) noexcept;  // (2)
template <std::size_t I> constexpr T&& get(V&& v) noexcept;            // (3)
template <std::size_t I> constexpr const T&& get(const V&& v) noexcept; // (4)
```

| 参数 | 说明 |
| --- | --- |
| `v` | 要访问的向量。 |

**返回值**　指向分量 `I` 的引用，要求 `I < L`。重载 (3) 和 (4) 即使接收右值也返回引用。用 `get` 保存临时向量的分量引用，完整表达式结束后可能悬空。

**注解**　对于 `m3::ivec3 v`，`v[1]`、`v.y()`、`v.g()`、`v.t()` 和 `m3::get<1>(v)` 都引用第二个分量。使用 `auto& [x, y, z] = v;` 时，`y` 也引用该分量。`v.value_ptr()[1]` 访问的是同一分量，但会绕过向量的越界检查。按下标访问时直接写 `v[1]`，需要向外部接口传递指针时再用 `value_ptr()`。

### 运算符

| 表达式 | 操作 | 结果 |
| --- | --- | --- |
| `-v` | 各分量取负 | `V` |
| `v + u`、`v - u`、`v * u` | 逐分量运算 | `V` |
| `v + t`、`t + v`、`v - t`、`t - v`、`v * t`、`t * v` | 各分量与 `T` 类型的 `t` 运算 | `V` |
| `v / u`、`v / t` | [逐分量除法](division.zh-CN.md#除法运算)，`T` 不能为 `bool` | `V` |
| `+=`、`-=`、`*=`、`/=` | 右操作数为向量或标量，写回 `v`。`/=` 不接受 `bool` | `V&` |
| `v == u`、`v != u` | 所有分量相等，或对此取反 | `bool` |

**注解**　[`bool` 以外的整数](../API.zh-CN.md#数值域)加、减、乘和取负超出范围时回绕。即使某个分量为有符号最小值，`-v` 也等于 `V{} - v`。识别整数除法错误请用 [`try_divide`](division.zh-CN.md#try_divide)，计算内积请用 [`dot`](geometry.zh-CN.md#dot)。

当 `T` 为 `bool` 时，每个算术结果都会转回 `bool`，因此 `+`、`-` 和 `*` 分别等效于或、异或和与。一元 `-` 保持布尔分量不变。

### std::tuple_size, std::tuple_element

`std::tuple_size_v<V>` 为 `L`，`std::tuple_element_t<I, V>` 为 `T`。结构化绑定通过 [`m3::get`](#get) 访问各分量，也适用于[矩阵的列向量](matrix.zh-CN.md#按列导出矩阵)。

### std::formatter

若满足 `std::formattable<T, char>`，`std::formatter<V, char>` 继承自 `std::range_formatter<T, char>`。第一个冒号引入整个向量的格式说明，第二个冒号引入各分量的格式说明。

| 格式字符串 | 效果 |
| --- | --- |
| `"{}"` | 按顺序列出分量，如 `[1, 2, 3]`。`char` 分量默认使用带引号的调试格式，如 `['a', 'b']`。 |
| `"{:>20}"` | 将整个向量右对齐，最小字段宽度为 20。 |
| `"{:n}"` | 省略外层方括号。 |
| `"{::.2f}"` | 每个浮点分量保留两位小数。 |
| `"{::x}"` | 每个整数分量以小写十六进制输出。 |

**错误处理**　无效的格式说明（如对 `ivec3` 使用 `"{:x}"`）无法通过编译期格式检查。运行期格式字符串无效时，标准库抛出 [`std::format_error`](../API.zh-CN.md#错误处理)。

[示例](#示例)

## 示例

```cpp
import std;
import m3.vector;

int main()
{
  const m3::ivec3 position{7, 8, 9};
  const m3::vec3 velocity{1.f, 1.25f, 2.5f};
  std::println("position = {}", position);
  std::println("velocity = {::.2f}", velocity);
}
```

**可能的输出**

```text
position = [7, 8, 9]
velocity = [1.00, 1.25, 2.50]
```

## 参阅

[矩阵乘法](matrix.zh-CN.md#矩阵乘法) · [写回](division.zh-CN.md#add_into-subtract_into-multiply_into-divide_into)
