# 向量几何

[API 索引](../API.zh-CN.md) · [English](geometry.md)

向量几何函数用于计算内积、距离、方向以及光线在界面处的反射与折射。

## 目录

1. [函数](#函数)
   1. [点积与叉积](#点积与叉积)
   2. [长度与方向](#长度与方向)
   3. [反射与折射](#反射与折射)
2. [重载与定义域](#重载与定义域)
3. [概要](#概要)
4. [示例](#示例)
5. [参阅](#参阅)

## 函数

由模块 `m3.math` 导出 · 命名空间 `m3`

### 点积与叉积

| 名称 | 说明 |
| --- | --- |
| [`dot`](#dot) | 点积 |
| [`cross`](#cross) | 三维叉积 |

### 长度与方向

| 名称 | 说明 |
| --- | --- |
| [`length`](#length) | 欧几里得范数 |
| [`distance`](#distance) | 两点间的欧几里得距离 |
| [`normalize`](#normalize) | 方向相同的单位向量 |

### 反射与折射

| 名称 | 说明 |
| --- | --- |
| [`reflect`](#reflect) | 表面反射 |
| [`refract`](#refract) | 折射与全反射判定 |

## 重载与定义域

同一次调用中的向量须具有相同的维数 `L`（`1 ≤ L ≤ 4`）、元素类型 `T` 和限定符 `Q`。`cross` 仅用于三维向量。计算量与 `L` 成正比，存储空间大小在编译期确定。

`c_Arithmetic` 接受无 cv 限定的算术类型，包括 `bool`。需要负分量时，请选用有符号整数或浮点类型。`c_FloatingPoint` 要求浮点分量。以下几何解释假定输入有限且结果可表示。除另有说明外，浮点中间值也须在其类型的表示范围内。

## 概要

以下声明省略了 `[[nodiscard]]`。

### dot

```cpp
template <int L, c_Arithmetic T, Qualifier Q>
constexpr T dot(const Vec<L, T, Q>& a, const Vec<L, T, Q>& b) noexcept;
```

所有分量的 `a[i] * b[i]` 之和，结果为 `T` 类型的标量。对于 `bool` 分量，结果表示是否至少有一个位置在两个参数中均为 `true`。

**注解**　`bool` 以外的整数遵循[整数运算规则](../API.zh-CN.md#数值域)。乘积和部分和可超出 `T` 的范围并在后续运算中抵消。例如，令 `M` 为 `int` 的最大值，`(M, 2, M)` 与 `(1, 1, -1)` 的点积为 `2`。

### cross

```cpp
template <c_Arithmetic T, Qualifier Q>
constexpr Vec<3, T, Q> cross(const Vec<3, T, Q>& a,
                             const Vec<3, T, Q>& b) noexcept;
```

按右手定则得到的叉积 `a × b`。x 分量为 `a[1] * b[2] - a[2] * b[1]`。将下标按 `0 → 1 → 2 → 0` 循环置换，依次得到 y 和 z 分量。交换实参会反转方向。

**注解**　`bool` 以外的整数分量遵循与 [`dot`](#dot) 相同的规则。对浮点数，若两个乘积在 `T` 精度下比较相等，则对应分量为零。乘积在表示范围内时，两个相同向量的叉积为零。向量接近平行时，微小的差值可能舍入为零。

[示例 · 面的朝向](#面的朝向)

### length

```cpp
template <int L, c_Arithmetic T, Qualifier Q>
constexpr auto length(const Vec<L, T, Q>& v) noexcept
    -> decltype(std::sqrt(dot(v, v)));
```

`v` 各分量平方和的平方根。若分量为浮点数，结果类型为 `T`。若分量为整数，结果类型为 `double`。零向量的长度为零。

**注解**　整数分量在平方前转换为 `double`。浮点向量即使分量的平方溢出或下溢，仍可能得到有限的非零长度。最终长度须能用 `T` 表示。

常量求值与运行期的舍入可能使 `length`、[`distance`](#distance) 和 [`normalize`](#normalize) 的结果末位不同。

### distance

```cpp
template <int L, c_Arithmetic T, Qualifier Q>
constexpr auto distance(const Vec<L, T, Q>& a, const Vec<L, T, Q>& b) noexcept
    -> decltype(length(a - b));
```

点 `a` 和点 `b` 之间的欧几里得距离，结果类型与 [`length(a)`](#length) 相同。

**注解**　对浮点坐标，计算 `length(a - b)`。对整数坐标，先求每对坐标之差的绝对值，再转换为 `double`，因此相邻大整数之间的单位距离得以保留。对 `bool` 坐标，距离为不同位置个数的平方根。

### normalize

```cpp
template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> normalize(const Vec<L, T, Q>& v) noexcept;
```

在舍入误差范围内与 `v` 同向的单位向量。零向量得到零向量。任一分量为 NaN 或无穷时，结果的所有分量均为 NaN。原向量保持不变。

**注解**　即使长度超过 `T` 的表示范围，有限非零向量仍可归一化。保留次正规输入分量需要浮点环境支持[渐进下溢](../API.zh-CN.md#数值域)。

[示例 · 位移方向](#位移方向)

### reflect

```cpp
template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> reflect(const Vec<L, T, Q>& I,
                               const Vec<L, T, Q>& N) noexcept;
```

| 参数 | 说明 |
| --- | --- |
| `I` | 指向表面的入射向量。 |
| `N` | 表面的单位法线。反转法线不改变反射方向。 |

**返回值**　反射向量 `I - 2 * dot(N, I) * N`。

**注解**　浮点结果与直接计算公式的末位可能不同。`bool` 以外的整数分量遵循[整数运算规则](../API.zh-CN.md#数值域)。`bool` 无法表示系数 `2`，计算反射方向宜使用浮点分量。

### refract

```cpp
template <int L, c_FloatingPoint T, Qualifier Q>
constexpr Vec<L, T, Q> refract(const Vec<L, T, Q>& I,
                               const Vec<L, T, Q>& N, T eta) noexcept;
```

| 参数 | 说明 |
| --- | --- |
| `I` | 指向界面的单位入射方向 |
| `N` | 指向入射介质的单位法线，满足 `dot(N, I) <= 0` |
| `eta` | 入射介质折射率除以透射介质折射率，须为有限正数 |

**返回值**　设 `d = dot(N, I)`，`k = 1 - eta² (1 - d²)`。

- 正入射（`I == -N`）时，函数直接返回 `I`，避免点积因舍入而稍微偏离 `-1` 所产生的误差。
- 当 `eta == 1` 且方向约定如上时，原样返回入射方向。
- 当 `k < 0` 时发生全反射，返回零向量。可调用 [`reflect`](#reflect) 求反射方向。
- 其余情况下，透射方向为 `eta * (I - d * N) - sqrt(k) * N`。当 `k == 0` 时，该方向与界面相切。

**注解**　函数不会将输入向量自动归一化。在临界角附近，舍入可能改变 `k` 的符号，从而影响全反射的判定。

[示例 · 全反射](#全反射)

## 示例

### 面的朝向

```cpp
import std;
import m3;

int main()
{
  constexpr m3::ivec3 u{2, 0, 0}, v{0, 3, 0};
  constexpr auto normal = m3::cross(u, v);
  std::println("{}", normal);
}
```

**可能的输出**

```text
[0, 0, 6]
```

### 位移方向

```cpp
import std;
import m3;

int main()
{
  const m3::vec2 a{1.f, 1.f}, b{4.f, 5.f};
  const auto u = m3::normalize(b - a);
  std::println("{:.1f} {:.1f}", m3::distance(a, b), m3::length(u));
  std::println("({:.1f}, {:.1f})", u[0], u[1]);
}
```

**可能的输出**

```text
5.0 1.0
(0.6, 0.8)
```

### 全反射

```cpp
import std;
import m3;

int main()
{
  const m3::vec2 incident{0.8f, -0.6f}, normal{0.f, 1.f};
  const auto t = m3::refract(incident, normal, 1.5f);
  const auto r = m3::reflect(incident, normal);
  std::println("({:.1f}, {:.1f})", t[0], t[1]);
  std::println("({:.1f}, {:.1f})", r[0], r[1]);
}
```

**可能的输出**

```text
(0.0, 0.0)
(0.8, 0.6)
```

## 参阅

[向量](vector.zh-CN.md) · [四元数与旋转](rotation.zh-CN.md)
