# 方阵与求逆

[API 索引](../API.zh-CN.md) · [English](matrix.md)

矩阵类型及乘法定义于 `m3.matrix`，求逆定义于 `m3.math`。用 `import m3;` 导入两者。若按需分别导入模块，直接写出 `m3::Vec` 时还需导入 `m3.vector`。`M` 表示 `m3::Mat<C, R, T, Q>`。

## Mat

```cpp
template<int C, int R, c_Arithmetic T, Qualifier Q = Qualifier::aligned_none>
  requires c_ValidMatrixSize<C, R>
class Mat;
```

拥有 `C` 个列向量，每列含 `R` 个元素。要求 `C == R`，阶数为 2、3 或 4。`Q` 指定[列对齐](types.zh-CN.md#qualifier)。

| 名称 | 含义 |
| --- | --- |
| `value_type`, `column_type`, `qualifier_type` | `T`, `Vec<R, T, Q>`, `m3::Qualifier` |
| `static constexpr int columns`, `static constexpr int rows` | `C`, `R` |
| `Mat2<T, Q>`、`Mat3<T, Q>`、`Mat4<T, Q>` | 分别为 `N = 2, 3, 4` 的 `Mat<N, N, T, Q>`。`Q` 默认为 `aligned_none`。 |

## Mat::Mat

```cpp
Mat() = default;                                               // (1)
constexpr explicit Mat(T scalar) noexcept;                     // (2)
template<class P> constexpr explicit Mat(P&& ptr) noexcept;     // (3)
template<std::size_t N>
constexpr explicit Mat(const T (&values)[N]) noexcept;         // (4)
template<class U, std::size_t N>
constexpr explicit Mat(std::span<U, N> values) noexcept;       // (5)
```

(1) 构造零矩阵。(2) 对角线元素设为 `scalar`，其余元素为零。(3)–(5) 从同一数组按列优先顺序复制 `C * R` 个标量，多余元素被忽略。

**参数** `ptr` 须可转换到 `const T*`，且所指数组的剩余可读元素足够。数组或跨度要求元素类型兼容，静态长度 `N ≥ C * R`。

**错误处理** 值为空的 `T*` 或 `const T*` 触发 `std::abort`。指针重载无法检查剩余长度。布尔矩阵的对角线构造函数拒绝类型不匹配的裸指针、成员指针和字面量 `nullptr`。

## operator[], operator()

```cpp
constexpr decltype(auto) operator[](this auto&& self, std::size_t c) noexcept;
constexpr decltype(auto) operator()(this auto&& self, std::size_t c,
                                    std::size_t r) noexcept;
```

**返回值** `m[c]` 选取第 `c` 列，`m(c, r)` 选取该列第 `r` 行，与 `m[c][r]` 的值相同。左值返回相应的可写或只读引用，右值返回副本。`m[1] = m[0]` 复制整列。

**错误处理** 下标从零开始。`c ≥ C` 或 `r ≥ R` 时调用 `std::abort`。

## column_span

```cpp
constexpr std::span<T, R> column_span(std::size_t c) & noexcept;
constexpr std::span<const T, R> column_span(std::size_t c) const & noexcept;
```

返回第 `c` 列的借用视图。修改可通过视图和矩阵双向观察。要求矩阵是仍然存活的左值。列下标越界触发 `std::abort`。

## to_column_major_array

```cpp
constexpr std::array<T, C * R> to_column_major_array() const noexcept;
```

返回独立的紧凑副本，元素 `c * R + r` 等于 `m(c, r)`。矩阵分列存储，列尾可能有填充。不能从首列指针跨列遍历整个矩阵。着色器缓冲区可能要求其他步长或显式偏移。

### 示例

```cpp
import std;
import m3;

int main() {
  const int data[]{1, 2, 3, 4};
  m3::Mat2<int> m{data};
  const auto packed = m.to_column_major_array();
  m(1, 0) = 8;
  std::println("{} {}", packed[2], m(1, 0));
}
```

可能的输出

```text
3 8
```

**注** `packed[2]` 保存的是导出时第二列的第一个元素。后续修改矩阵不会改变这份副本。

## 矩阵乘法

```cpp
constexpr M operator*(const M& a, const M& b) noexcept;                   // (1)
constexpr Vec<R,T,Q> operator*(const M& m, const Vec<C,T,Q>& v) noexcept; // (2)
constexpr Vec<C,T,Q> operator*(const Vec<R,T,Q>& v, const M& m) noexcept; // (3)
constexpr M& operator*=(M& a, const M& b) noexcept;                       // (4)
```

**返回值** (1) 结果的 `(c,r)` 元素是 `a(k,r) * b(c,k)` 对 `k` 求和。(2) 右乘列向量。(3) 左乘行向量。(4) 将乘积赋给 `a` 并返回其引用，允许自乘。

**整数范围** 对有符号整数，各输出元素的精确最终值须能用 `T` 表示。允许超出范围的中间乘积或部分和相互抵消。

**浮点零** 即使与单位矩阵相乘，求和也可能改变零的符号。

**注意** `(a * b) * v` 先应用 `b`。矩阵乘法的运算量与阶数的三次方成正比，矩阵与向量相乘为平方量级。

## component_multiply, component_divide

```cpp
constexpr M component_multiply(const M& a, const M& b) noexcept;
constexpr M component_divide(const M& a, const M& b) noexcept; // floating T
```

返回由对应元素的积或商构成的矩阵。整数商见 [try_component_divide](division.zh-CN.md#try_component_divide)。

| 其他表达式 | 含义 |
| --- | --- |
| `-a`、`a + b`、`a - b` | 逐元素取负、加、减 |
| `a + t`、`t + a`、`a - t`、`a * t`、`t * a`、`a / t` | 每个元素与 `T` 类型的 `t` 运算。除法仅限浮点 |
| `+=`、`-=`、`*=`、`/=` | 写回对应运算结果，返回 `M&`。除法仅接受浮点标量 |
| `a == b`、`a != b` | 比较所有元素是否相等，或对此取反 |

与[向量运算](vector.zh-CN.md#运算符)一样，逐元素运算和标量运算中，有符号整数的每项和、差、积都须能用元素类型表示。有符号加减溢出可能导致未定义行为。对有符号整数最小值取负触发 `std::abort`。

## try_inverse

```cpp
enum class InverseError { non_finite_input, singular, result_overflow, numerical_failure, unreliable_result };

template<int N, c_FloatingPoint T, Qualifier Q>
constexpr std::expected<Mat<N, N, T, Q>, InverseError>
try_inverse(const Mat<N, N, T, Q>& matrix) noexcept;
```

**参数** `matrix` 为二至四阶方阵，元素类型为 `float`、`double` 或 `long double`。函数不修改输入。

如果求逆失败时需要跳过当前对象、保留原值或报告错误，使用 `try_inverse`。例如，编辑器拾取时可以跳过缩放为零的对象，继续处理其他对象。

**返回值** 成功时返回有限、满秩的近似逆矩阵。失败时返回 [`InverseError`](../API.zh-CN.md#inverseerror)。只有 `singular` 表示已确认输入矩阵奇异。

**验证** 对输入 `A` 和返回值 `X`，按每个元素的乘积项大小衡量 `I - A * X` 与 `I - X * A`，并考虑最终舍入造成的下溢。即使验证通过，病态矩阵或接近零的齐次分母仍可能造成较大的位置误差。

**浮点环境** 两个求逆接口均要求最近偶数舍入、渐进下溢和保留 NaN 与无穷语义。避免允许任意重排运算的优化。函数不切换线程的浮点模式。将次正规输入或结果视为零（DAZ、FTZ）可能改变数值、成败和错误分类。

### 示例

```cpp
import std;
import m3;

int main() {
  const m3::Mat2<float> scale{2.f};
  const m3::vec2 screen{8.f, 6.f};
  if (const auto inv = m3::try_inverse(scale)) {
    const auto local = *inv * screen;
    std::println("{}", local);
  } else {
    std::println("Cannot invert the transform");
  }
}
```

可能的输出

```text
[4, 3]
```

**注** 成功时，`*inv` 已经是逆矩阵，可以直接使用。若允许失败时得到 NaN，可将整个 `if` 语句替换为 `std::println("{}", m3::inverse(scale) * screen);`。

## inverse

```cpp
template<int N, c_FloatingPoint T, Qualifier Q>
constexpr Mat<N, N, T, Q> inverse(const Mat<N, N, T, Q>& matrix) noexcept;
```

**返回值** 成功时返回近似逆矩阵，失败时每个元素均为安静 NaN。后续计算允许 NaN 传播时，可直接在表达式中使用结果。例如，给定模型矩阵 `model` 和世界空间中的点 `world`，可用 `m3::transform_point(m3::inverse(model), world)` 求局部坐标。

**注** 函数不修改输入。常规矩阵可直接使用经过误差估计的结果。遇到数值风险时，函数会进一步验证或重新计算。两种接口的舍入和成败可能不同。需要处理错误时，请直接使用 [`try_inverse`](#try_inverse)。

**参阅** [点变换](rotation.zh-CN.md#transform_point) · [方向变换](rotation.zh-CN.md#transform_direction)
