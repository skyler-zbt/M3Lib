# 方阵与求逆

[API 索引](../API.zh-CN.md) · [English](matrix.md)

方阵按列存储，支持二至四阶。使用 `import m3;` 可同时获得矩阵、向量和求逆函数。

## 目录

1. [类型](#类型)
2. [函数](#函数)
   1. [成员函数](#成员函数)
   2. [非成员函数](#非成员函数)
   3. [矩阵求逆](#矩阵求逆)
3. [辅助类](#辅助类)
4. [浮点环境](#浮点环境)
5. [概要](#概要)
6. [错误类型](#错误类型)
7. [示例](#示例)
8. [参阅](#参阅)

## 类型

由模块 `m3.matrix` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`Mat`](#mat) | 按列存储的二至四阶方阵（类模板） |
| [`Mat2`](#类型别名) [`Mat3`](#类型别名) [`Mat4`](#类型别名) | 二至四阶方阵的别名模板 |

## 函数

由模块 `m3.matrix` 导出 · 命名空间 `m3`

### 成员函数

| 名称 | 说明 |
| --- | --- |
| [`Mat::Mat`](#matmat) | 构造方阵 |
| [`operator[]`](#operator-operator) [`operator()`](#operator-operator) | 按列访问，或按列、行下标访问元素 |
| [`column_span`](#column_span) | 返回单列的视图 |
| [`to_column_major_array`](#to_column_major_array) | 按列复制所有元素到紧凑数组 |

### 非成员函数

| 名称 | 说明 |
| --- | --- |
| [`operator*`](#矩阵乘法) | 计算矩阵积或矩阵与向量的乘积 |
| [`operator*=`](#矩阵乘法) | 将矩阵积写回左操作数 |
| [`component_multiply`](#component_multiply-component_divide) [`component_divide`](#component_multiply-component_divide) | 逐元素相乘或相除，除法不适用于 `bool` |
| [`operator+`](#其他运算符) [`operator-`](#其他运算符) [`operator*`](#其他运算符) [`operator/`](#其他运算符) | 逐元素加减、取负及标量运算 |
| [`operator+=`](#其他运算符) [`operator-=`](#其他运算符) [`operator*=`](#其他运算符) [`operator/=`](#其他运算符) | 写回矩阵和、差或标量运算的结果 |
| [`operator==`](#其他运算符) [`operator!=`](#其他运算符) | 比较两个矩阵是否相等 |

### 矩阵求逆

由模块 `m3.math` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`inverse`](#inverse) | 返回近似逆矩阵，失败时每个元素均为 NaN |
| [`try_inverse`](#try_inverse) | 返回经过验证的近似逆矩阵或错误 |

两个函数都接受二至四阶方阵，元素类型为 `float`、`double` 或 `long double`。两者都保留原矩阵。

## 辅助类

导入 `m3.matrix` 后可用 · 命名空间 `std`

| 名称 | 说明 |
| --- | --- |
| [`std::formatter`](#stdformatter) | 按列格式化矩阵，默认带 `cols` 前缀 |

## 浮点环境

`inverse` 和 `try_inverse` 均遵循[公共浮点环境约定](../API.zh-CN.md#数值域)。将次正规输入或结果视为零（DAZ、FTZ）可能改变求逆结果、成败和错误分类。

## 概要

`M` 表示 `Mat<C, R, T, Q>`。

只需 `import std;` 和 `import m3.matrix;` 即可格式化矩阵及其列向量，也可对列向量使用结构化绑定。列类型可写作 `M::column_type`。若要直接使用 `m3::Vec` 或 `m3::vec2` 等名称，还需导入 `m3.vector`。

### Mat

```cpp
template <int C, int R, c_Arithmetic T, Qualifier Q = Qualifier::aligned_none>
requires c_ValidMatrixSize<C, R>
class Mat;
```

按列存储的方阵。每列是一个含 `R` 个元素的向量。

#### 模板参数

| 参数 | 说明 |
| --- | --- |
| `C`, `R` | 列数和行数，须满足 `C == R`，取值为 2、3 或 4。 |
| `T` | 无 cv 限定的算术类型。 |
| `Q` | [列对齐方式](types.zh-CN.md#qualifier) |

### 类型别名

| 名称 | 含义 |
| --- | --- |
| `Mat2<T, Q>`、`Mat3<T, Q>`、`Mat4<T, Q>` | 分别为 `N = 2, 3, 4` 的 `Mat<N, N, T, Q>`。`Q` 默认为 `aligned_none`。 |

### 成员类型

| 成员类型 | 定义 |
| --- | --- |
| `value_type` | `T` |
| `column_type` | `Vec<R, T, Q>` |
| `qualifier_type` | `m3::Qualifier` |

### 成员常量

| 成员常量 | 值 |
| --- | --- |
| `static constexpr int columns` | `C` |
| `static constexpr int rows` | `R` |

### Mat::Mat

```cpp
Mat() = default;                                               // (1)
constexpr explicit Mat(T scalar) noexcept;                     // (2)
template <class P, class Size>
constexpr explicit Mat(P&& ptr, Size count) noexcept;          // (3)
template <std::size_t N>
constexpr explicit Mat(const T (&values)[N]) noexcept;         // (4)
template <class U, std::size_t N>
constexpr explicit Mat(std::span<U, N> values) noexcept;       // (5)
```

(1) 构造零矩阵。

(2) 对角线元素设为 `scalar`，其余元素为零。

(3)–(5) 按列优先顺序复制至多 `C * R` 个标量，忽略多余元素。

| 参数 | 说明 |
| --- | --- |
| `scalar` | 对角线元素的值。 |
| `ptr` | 可转换到 `const T*` 的指针或 `nullptr`。 |
| `count` | 可用的元素个数，类型为 `bool` 以外的整数。 |
| `values` | 元素类型兼容的数组或跨度，静态长度 `N ≥ C * R`。 |

**前置条件**　对重载 (3)，若 `ptr` 非空且 `count > 0`，从 `ptr` 开始的同一数组中须有至少 `count` 个连续可读的元素。

**效果**　重载 (3) 在指针为空或 `count <= 0` 时构造零矩阵。长度不足时剩余元素补零。例如，若 `p` 为非空 `float*`，`m3::Mat2<float>{p, 3}` 的第一列为 `p[0]` 和 `p[1]`，第二列为 `p[2]` 和零。

**注解**　指针须配合元素个数使用。对于动态长度的 `span`，请传 `s.data(), s.size()`。定长数组或定长 `span` 可直接传给重载 (4) 或 (5)，长度不足或数组边界未知时编译失败。布尔矩阵的对角线构造函数不接受指针。

### operator[], operator()

```cpp
constexpr decltype(auto) operator[](this auto&& self, std::size_t c) noexcept;
constexpr decltype(auto) operator()(this auto&& self, std::size_t c,
                                    std::size_t r) noexcept;
```

| 参数 | 说明 |
| --- | --- |
| `c` | 从零开始的列下标。 |
| `r` | 从零开始的行下标。 |

**返回值**　`m[c]` 选取第 `c` 列，`m(c, r)` 选取该列第 `r` 行，与 `m[c][r]` 的值相同。左值返回相应的可写或只读引用，右值返回副本。`m[1] = m[0]` 复制整列。

**错误处理**　`c ≥ C` 或 `r ≥ R` 时调用 `std::abort`。

### column_span

```cpp
constexpr std::span<T, R> column_span(std::size_t c) & noexcept;
constexpr std::span<const T, R> column_span(std::size_t c) const & noexcept;
```

| 参数 | 说明 |
| --- | --- |
| `c` | 从零开始的列下标。 |

**返回值**　第 `c` 列的视图。视图与矩阵共享数据，仅可从左值矩阵取得，使用期间矩阵须保持存活。

**错误处理**　列下标越界时调用 `std::abort`。

### to_column_major_array

```cpp
constexpr std::array<T, C * R> to_column_major_array() const noexcept;
```

**返回值**　按列紧密排列的独立副本，下标 `c * R + r` 处的值为 `m(c, r)`。

**注解**　矩阵各列末尾可能有填充，不能通过首列指针跨列遍历。上传着色器缓冲区时还需核对步长和偏移。

[示例 · 按列导出矩阵](#按列导出矩阵)

### 矩阵乘法

```cpp
constexpr M operator*(const M& a, const M& b) noexcept;                       // (1)
constexpr Vec<R, T, Q> operator*(const M& m, const Vec<C, T, Q>& v) noexcept; // (2)
constexpr Vec<C, T, Q> operator*(const Vec<R, T, Q>& v, const M& m) noexcept; // (3)
constexpr M& operator*=(M& a, const M& b) noexcept;                           // (4)
```

| 参数 | 说明 |
| --- | --- |
| `a`, `b` | 方阵。重载 (4) 将乘积写回 `a`。 |
| `m`, `v` | 矩阵和向量。重载 (2) 右乘列向量，重载 (3) 左乘行向量。 |

**返回值**　(1) 矩阵积。结果的 `(c, r)` 元素为所有 `a(k, r) * b(c, k)` 之和。

(2)–(3) 矩阵与向量的乘积。

(4) 对 `a` 的引用。允许自乘。

**复杂度**　对 `N` 阶方阵，矩阵乘法为 O(N³)，矩阵与向量相乘为 O(N²)。

**注解**　`(a * b) * v` 先应用 `b`。

各整数结果遵循[点积](geometry.zh-CN.md#dot)的规则。允许超出元素范围的中间乘积或部分和相互抵消。

即使与单位矩阵相乘，求和也可能改变零的符号。

### component_multiply, component_divide

```cpp
constexpr M component_multiply(const M& a, const M& b) noexcept;
constexpr M component_divide(const M& a, const M& b) noexcept;
```

| 参数 | 说明 |
| --- | --- |
| `a`, `b` | 同类型的方阵。除法不接受 `bool`。 |

**返回值**　由对应元素的积或[商](division.zh-CN.md#除法运算)构成的矩阵。如需识别整数除法错误，请用 [`try_component_divide`](division.zh-CN.md#try_component_divide)。

### 其他运算符

| 其他表达式 | 含义 |
| --- | --- |
| `-a`、`a + b`、`a - b` | 逐元素取负、加、减 |
| `a + t`、`t + a`、`a - t`、`a * t`、`t * a`、`a / t` | 每个元素与 `T` 类型的 `t` 运算。除法不接受 `bool` |
| `+=`、`-=`、`*=`、`/=` | 写回对应运算结果，返回 `M&`。`/=` 仅接受 `T` 类型的非 `bool` 标量除数 |
| `a == b`、`a != b` | 比较所有元素是否相等，或对此取反 |

**注解**　与[向量](vector.zh-CN.md#运算符)相同，`bool` 以外的整数加、减、乘和取负超出范围时回绕。有符号最小值取负后保持不变。如需识别整数除法错误，请用 [`try_divide`](division.zh-CN.md#try_divide)。

### inverse

```cpp
template <int N, c_FloatingPoint T, Qualifier Q>
constexpr Mat<N, N, T, Q> inverse(const Mat<N, N, T, Q>& matrix) noexcept;
```

| 参数 | 说明 |
| --- | --- |
| `matrix` | 要求逆的方阵。 |

**返回值**　成功时返回近似逆矩阵。失败时返回所有元素均为安静 NaN 的矩阵。

**注解**　遇到数值风险时，函数会进一步验证或重新计算。与 [`try_inverse`](#try_inverse) 的舍入结果和成败可能不同。两者对[浮点环境](#浮点环境)的要求相同。

### try_inverse

```cpp
template <int N, c_FloatingPoint T, Qualifier Q>
constexpr std::expected<Mat<N, N, T, Q>, InverseError>
try_inverse(const Mat<N, N, T, Q>& matrix) noexcept;
```

| 参数 | 说明 |
| --- | --- |
| `matrix` | 要求逆的方阵。 |

**返回值**　成功时，`std::expected` 包含有限、满秩的近似逆矩阵。解引用即可取得该矩阵，无需再调用 [`inverse`](#inverse)。

**错误处理**　失败时返回 [`InverseError`](../API.zh-CN.md#inverseerror)。只有 `singular` 表示已确认输入矩阵奇异。

**注解**　对输入 `A` 和返回值 `X`，按每个元素的乘积项大小衡量 `I - A * X` 与 `I - X * A`，并考虑最终舍入造成的下溢。即使验证通过，病态矩阵或接近零的齐次分母仍可能造成较大的位置误差。

两个入口的要求见[浮点环境](#浮点环境)。

[示例 · 用逆矩阵变换坐标](#用逆矩阵变换坐标)

### std::formatter

若满足 `std::formattable<Vec<R, T, Q>, char>`，`std::formatter<M, char>` 继承自 `std::range_formatter<Vec<R, T, Q>, char>`。每个内层列表表示一个[列向量](vector.zh-CN.md#stdformatter) `m[c]`，按列下标递增的顺序输出。三个冒号依次引入整个矩阵、每一列和每个标量的格式说明。

| 格式字符串 | 效果 |
| --- | --- |
| `"{}"` | 按列输出，带 `cols` 前缀，如 `cols[[1, 2], [3, 4]]`。 |
| `"{:n}"` | 省略前缀和外层方括号，得到 `[1, 2], [3, 4]`。 |
| `"{:::.2f}"` | 每个浮点元素保留两位小数。 |

**错误处理**　`"{::.2f}"` 将精度指定给列向量，无法通过编译期格式检查。运行期格式字符串无效时，标准库抛出 [`std::format_error`](../API.zh-CN.md#错误处理)。

[示例 · 按列导出矩阵](#按列导出矩阵)

## 错误类型

由模块 `m3.math` 导出 · 命名空间 `m3`

### InverseError

```cpp
enum class InverseError
{
  non_finite_input,
  singular,
  result_overflow,
  numerical_failure,
  unreliable_result
};
```

[错误含义、常见原因及处理建议](../API.zh-CN.md#inverseerror)

## 示例

### 按列导出矩阵

`packed[2]` 保存的是导出时第二列的第一个元素。给结构化绑定中的 `x` 赋值会修改该列，导出的副本保持不变。

```cpp
import std;
import m3.matrix;

int main()
{
  const float data[]{1.f, 2.f, 3.f, 4.f};
  m3::Mat2<float> m{data};
  const auto packed = m.to_column_major_array();
  auto &[x, y] = m[1];
  x = 2.f * y;
  std::println("packed = {}", packed);
  std::println("column = {}", m[1]);
  std::println("m = {:::.2f}", m);
}
```

**可能的输出**

```text
packed = [1, 2, 3, 4]
column = [8, 4]
m = cols[[1.00, 2.00], [8.00, 4.00]]
```

### 用逆矩阵变换坐标

```cpp
import std;
import m3;

int main()
{
  const m3::Mat2<float> scale{2.f};
  const m3::vec2 screen{8.f, 6.f};
  if (const auto inv = m3::try_inverse(scale))
  {
    const auto local = *inv * screen;
    std::println("{}", local);
  }
  else
  {
    std::println("Cannot invert the transform");
  }
}
```

**可能的输出**

```text
[4, 3]
```

## 参阅

[点变换](rotation.zh-CN.md#transform_point) · [方向变换](rotation.zh-CN.md#transform_direction) · [向量](vector.zh-CN.md) · [除法与写回](division.zh-CN.md)
