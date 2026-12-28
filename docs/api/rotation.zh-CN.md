# 四元数、旋转与齐次变换

[API 索引](../API.zh-CN.md) · [English](rotation.md)

四元数按 `(x, y, z, w)` 顺序存取系数。单位四元数表示三维旋转。

## 目录

1. [类型](#类型)
2. [函数](#函数)
   1. [成员函数](#成员函数)
   2. [非成员函数](#非成员函数)
   3. [旋转](#旋转)
   4. [齐次变换](#齐次变换)
3. [辅助类](#辅助类)
4. [旋转约定](#旋转约定)
5. [概要](#概要)
6. [错误类型](#错误类型)
7. [示例](#示例)
8. [参阅](#参阅)

## 类型

由模块 `m3.quaternion` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`Quat`](#quat) [`quat`](#quat) | 四元数类模板及其单精度别名 |

## 函数

由模块 `m3.quaternion` 导出 · 命名空间 `m3`

### 成员函数

| 名称 | 说明 |
| --- | --- |
| [`Quat::Quat`](#quatquat) | 构造单位四元数 |
| [`Quat::from_xyzw`](#from_xyzw) | 用原始系数构造 |
| [`Quat::to_xyzw`](#to_xyzw) | 将系数复制到数组 |
| [`Quat::x, y, z, w`](#x-y-z-w) | 读取单个系数 |

### 非成员函数

| 名称 | 说明 |
| --- | --- |
| [`operator*`](#operator) | 哈密顿积与旋转复合 |
| [`conjugate`](#conjugate) | 四元数共轭 |

### 旋转

由模块 `m3.math` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`try_normalize`](#try_normalize) | 检查并归一化四元数 |
| [`try_quat_from_axis_angle`](#try_quat_from_axis_angle) | 用转轴和角度构造单位四元数 |
| [`rotate`](#rotate) | 旋转三维向量 |
| [`to_mat3`](#to_mat3) | 将旋转转换成 3×3 矩阵 |
| [`to_mat4`](#to_mat4) | 将旋转嵌入 4×4 矩阵 |

### 齐次变换

由模块 `m3.math` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`transform_point`](#transform_point) | 变换点，在齐次分量非零时执行透视除法 |
| [`transform_direction`](#transform_direction) | 变换方向并忽略平移 |

## 辅助类

导入 `m3.quaternion` 后可用 · 命名空间 `std`

| 名称 | 说明 |
| --- | --- |
| [`std::formatter`](#stdformatter) | 格式化四元数的原始系数，默认带 `xyzw` 前缀 |

## 旋转约定

M3Lib 采用右手系、主动旋转和列向量。绕 +Z 轴正向旋转四分之一圈会将 +X 转到 +Y。角度以弧度表示。四元数系数按 `(x, y, z, w)` 排列，标量部分在最后。单位四元数的四个系数同时取反，表示的旋转不变。

同一函数的操作数使用相同的浮点元素类型 `T` 和限定符 `Q`。请使用有限输入，并确保中间乘积、和及最终结果均在表示范围内。两个 `try_` 函数会检查输入并返回 `std::expected`。`rotate`、`to_mat3` 和 `to_mat4` 要求传入有限的单位四元数，允许舍入误差。

## 概要

以下声明省略了 `[[nodiscard]]` 和类的对齐说明符。

### Quat

```cpp
template <c_FloatingPoint T, Qualifier Q = Qualifier::aligned_none>
requires c_Arithmetic<T>
class Quat;

using quat = Quat<float>;
```

`Quat<T, Q>` 存储四个类型为 `T` 的系数，`T` 须为无 cv 限定的浮点类型。`Q` 指定[对齐策略](types.zh-CN.md#qualifier)。使用 [`from_xyzw`](#from_xyzw) 和 [`to_xyzw`](#to_xyzw) 可按约定顺序交换系数。

#### 模板参数

| 参数 | 说明 |
| --- | --- |
| `T` | 无 cv 限定的浮点类型。 |
| `Q` | [四元数对齐方式](types.zh-CN.md#qualifier) |

### 成员类型

| 成员 | 含义 |
| --- | --- |
| `value_type` | `T` |
| `qualifier_type` | `Qualifier` |

### Quat::Quat

```cpp
constexpr Quat() noexcept;
```

构造单位四元数 `(0, 0, 0, 1)`，表示恒等旋转。

### from_xyzw

```cpp
static constexpr Quat from_xyzw(T x, T y, T z, T w) noexcept;
```

| 参数 | 说明 |
| --- | --- |
| `x`, `y`, `z` | 向量部分的系数。 |
| `w` | 标量部分。 |

**返回值**　向量部分为 `(x, y, z)`、标量部分为 `w` 的四元数。该静态成员原样复制系数，不检查也不归一化。若要将任意输入用于旋转，请先调用 [`try_normalize`](#try_normalize)。

### to_xyzw

```cpp
constexpr std::array<T, 4> to_xyzw() const noexcept;
```

**返回值**　独立的 `std::array<T, 4>`，依次存放 `(x, y, z, w)`。导入 `m3.quaternion` 或 `m3` 后即可按下标访问数组。若要对该数组使用结构化绑定，请同时导入 `std`。

### x, y, z, w

```cpp
constexpr T x() const noexcept;
constexpr T y() const noexcept;
constexpr T z() const noexcept;
constexpr T w() const noexcept;
```

**返回值**　按值返回相应系数。前三个访问器读取向量部分的分量，`w()` 读取标量部分。

[示例 · 系数顺序](#系数顺序)

### operator*

```cpp
template <c_FloatingPoint T, Qualifier Q>
constexpr Quat<T, Q> operator*(const Quat<T, Q>& a,
                               const Quat<T, Q>& b) noexcept;
```

| 参数 | 说明 |
| --- | --- |
| `a`, `b` | 左右两个四元数。作为旋转复合时，先应用 `b`。 |

**返回值**　哈密顿积 `a * b`。设 `a = (u, s)`、`b = (v, t)`，其中 `u`、`v` 是向量部分，`s`、`t` 是标量部分。积的向量部分为 `s * v + t * u + cross(u, v)`，标量部分为 `s * t - dot(u, v)`。

**注解**　用单位四元数复合旋转时，右操作数先作用。在舍入误差范围内，`rotate(a * b, p)` 与 `rotate(a, rotate(b, p))` 一致。乘法保留计算得到的系数。反复复合可能使模长偏离 1，可用 [`try_normalize`](#try_normalize) 校正。

### conjugate

```cpp
template <c_FloatingPoint T, Qualifier Q>
constexpr Quat<T, Q> conjugate(const Quat<T, Q>& q) noexcept;
```

| 参数 | 说明 |
| --- | --- |
| `q` | 要求共轭的四元数。 |

**返回值**　若 `q = (x, y, z, w)`，返回 `(-x, -y, -z, w)`。对于单位四元数，结果表示逆旋转。对一般四元数，在精确运算下，`q * conjugate(q)` 的向量部分为零，标量部分等于模长的平方。

### try_normalize

```cpp
template <c_FloatingPoint T, Qualifier Q>
constexpr std::expected<Quat<T, Q>, RotationError>
try_normalize(const Quat<T, Q>& q) noexcept;
```

| 参数 | 说明 |
| --- | --- |
| `q` | 要归一化的四元数。 |

**返回值**　与 `q` 成正比的单位四元数。输入保持不变。

**错误处理**　返回 [`RotationError`](../API.zh-CN.md#rotationerror) 中的 `zero_norm` 或 `non_finite_input`。

**注解**　两个受检操作均可处理极大的有限系数。在支持渐进下溢的环境中也可处理非零次正规输入。

### try_quat_from_axis_angle

```cpp
template <c_FloatingPoint T, Qualifier Q>
constexpr std::expected<Quat<T, Q>, RotationError>
try_quat_from_axis_angle(const Vec<3, T, Q>& axis, T radians) noexcept;
```

| 参数 | 说明 |
| --- | --- |
| `axis` | 有限非零转轴。函数会将其归一化，即使角度为零也须提供非零轴。 |
| `radians` | 以弧度表示的有限有向角。可用 [`m3::radians`](transcendental.zh-CN.md#radians) 将度转换为弧度。 |

**返回值**　设归一化后的转轴为 `u`，半角 `h = radians / 2`。所得旋转的向量部分为 `u * sin(h)`，标量部分为 `cos(h)`。

**错误处理**　返回 [`RotationError`](../API.zh-CN.md#rotationerror) 中的 `zero_axis` 或 `non_finite_input`。角度非有限且转轴为零时，返回 `non_finite_input`。

**注解**　函数检查转轴和角度的有效性。极大角度的旋转精度取决于标准库对半角正弦和余弦的计算，函数不另行验证角度误差。

### rotate

```cpp
template <c_FloatingPoint T, Qualifier Q>
constexpr Vec<3, T, Q> rotate(const Quat<T, Q>& q,
                              const Vec<3, T, Q>& v) noexcept;
```

| 参数 | 说明 |
| --- | --- |
| `q` | 表示旋转的单位四元数。 |
| `v` | 要旋转的向量。 |

**返回值**　将单位四元数 `q` 所表示的旋转作用于 `v` 后得到的向量。若 `q` 的向量部分为 `u`，标量部分为 `s`，数学结果为 `v + 2 * (s * cross(u, v) + cross(u, cross(u, v)))`。

[示例 · 旋转顺序](#旋转顺序)

### to_mat3

```cpp
template <c_FloatingPoint T, Qualifier Q>
constexpr Mat3<T, Q> to_mat3(const Quat<T, Q>& q) noexcept;
```

| 参数 | 说明 |
| --- | --- |
| `q` | 表示旋转的单位四元数。 |

**返回值**　以旋转后的三个坐标轴正向单位向量为列的 3×3 矩阵。对单位四元数 `q`，`to_mat3(q) * v` 与 [`rotate(q, v)`](#rotate) 的结果在舍入误差范围内一致。

### to_mat4

```cpp
template <c_FloatingPoint T, Qualifier Q>
constexpr Mat4<T, Q> to_mat4(const Quat<T, Q>& q) noexcept;
```

| 参数 | 说明 |
| --- | --- |
| `q` | 表示旋转的单位四元数。 |

**返回值**　左上角为 [`to_mat3(q)`](#to_mat3) 的 4×4 齐次矩阵。最后一行与最后一列均为 `(0, 0, 0, 1)`，平移量为零。

### transform_point

```cpp
template <c_FloatingPoint T, Qualifier Q>
constexpr Vec<3, T, Q> transform_point(const Mat<4, 4, T, Q>& m,
                                       const Vec<3, T, Q>& p) noexcept;
```

| 参数 | 说明 |
| --- | --- |
| `m` | 4×4 变换矩阵。 |
| `p` | 三维点。 |

**返回值**　记齐次坐标乘积为 `(x, y, z, w) = m * (p.x, p.y, p.z, 1)`。若 `w != 0`，返回 `(x/w, y/w, z/w)`。若 `w == 0`，直接返回 `(x, y, z)`。这里使用精确的零比较。

**注解**　当 `w == 0` 时，整体缩放矩阵也会按相同比例缩放返回的分量。矩阵乘积在除法前以 `T` 计算。即使投影后的坐标在范围内，整体缩放也可能使乘积溢出。

乘积含有非有限分量且 `w != 0` 时，函数可能在运行期用更宽的浮点类型重新计算。能否恢复有限结果取决于平台和输入范围。

若需识别无穷远点或检查过小的 `w`，请直接乘以四分量列向量并检查结果的第四分量。

### transform_direction

```cpp
template <c_FloatingPoint T, Qualifier Q>
constexpr Vec<3, T, Q> transform_direction(const Mat<4, 4, T, Q>& m,
                                           const Vec<3, T, Q>& d) noexcept;
```

| 参数 | 说明 |
| --- | --- |
| `m` | 4×4 变换矩阵。 |
| `d` | 三维方向向量。 |

**返回值**　齐次坐标乘积 `m * (d.x, d.y, d.z, 0)` 的前三个分量。平移列不起作用。函数省略透视除法和归一化，矩阵 `m` 中的缩放可能改变结果的长度。

[示例 · 沿 X 轴平移](#沿-x-轴平移)

### std::formatter

若满足 `std::formattable<T, char>`，`std::formatter<Quat<T, Q>, char>` 继承自 `std::range_formatter<T, char>`。格式化时按 [`to_xyzw()`](#to_xyzw) 的顺序输出原始系数，不会归一化四元数。第二个冒号引入各系数的格式说明。

| 格式字符串 | 效果 |
| --- | --- |
| `"{}"` | 输出带 `xyzw` 前缀的系数，如单位四元数的 `xyzw[0, 0, 0, 1]`。 |
| `"{:n}"` | 省略前缀和方括号，得到 `0, 0, 0, 1`。 |
| `"{::.2f}"` | 每个系数保留两位小数。 |

**错误处理**　无效的格式说明（如 `"{:.2f}"`）无法通过编译期格式检查。运行期格式字符串无效时，标准库抛出 [`std::format_error`](../API.zh-CN.md#错误处理)。

[示例 · 系数顺序](#系数顺序)

## 错误类型

由模块 `m3.math` 导出 · 命名空间 `m3`

### RotationError

```cpp
enum class RotationError
{
  zero_axis,
  zero_norm,
  non_finite_input
};
```

[错误含义、常见原因及处理建议](../API.zh-CN.md#rotationerror)

## 示例

### 系数顺序

```cpp
import std;
import m3.quaternion;

int main()
{
  constexpr auto q = m3::quat::from_xyzw(1.f, 2.f, 3.f, 4.f);
  const auto [x, y, z, w] = q.to_xyzw();
  std::println("{} {} {} {}", x, y, z, w);
  std::println("{::.2f}", q);
}
```

**可能的输出**

```text
1 2 3 4
xyzw[1.00, 2.00, 3.00, 4.00]
```

### 旋转顺序

从 +Y 出发，先绕 X 轴再绕 Y 轴各正向旋转四分之一圈，结果为 +X。交换旋转顺序则得到 +Z。示例分别输出这两个方向上的分量。

```cpp
import std;
import m3;

int main()
{
  const float angle = m3::radians(90.f);
  const auto x = m3::try_quat_from_axis_angle(m3::vec3{1.f, 0.f, 0.f}, angle);
  const auto y = m3::try_quat_from_axis_angle(m3::vec3{0.f, 1.f, 0.f}, angle);
  if (!x || !y)
    return 1;
  const m3::vec3 v{0.f, 1.f, 0.f};
  const auto a = m3::rotate(*y * *x, v);
  const auto b = m3::rotate(*x * *y, v);
  std::println("{:.1f} {:.1f}", a.x(), b.z());
}
```

**可能的输出**

```text
1.0 1.0
```

### 沿 X 轴平移

```cpp
import std;
import m3;

int main()
{
  m3::Mat4<float> m{1.f};
  m(3, 0) = 5.f;
  const m3::vec3 v{2.f, 0.f, 0.f};
  const auto p = m3::transform_point(m, v);
  const auto d = m3::transform_direction(m, v);
  std::println("{} {}", p.x(), d.x());
}
```

**可能的输出**

```text
7 2
```

## 参阅

[向量](vector.zh-CN.md) · [方阵与求逆](matrix.zh-CN.md) · [向量几何](geometry.zh-CN.md)
