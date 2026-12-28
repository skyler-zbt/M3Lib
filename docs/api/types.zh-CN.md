# 类型要求与对齐

[API 索引](../API.zh-CN.md) · [English](types.md)

`Qualifier` 指定对齐方式。概念约束元素类型、尺寸和访问方式。

## 目录

1. [类型](#类型)
2. [概念](#概念)
   1. [标量类型](#标量类型)
   2. [维数与尺寸](#维数与尺寸)
   3. [向量与矩阵](#向量与矩阵)
3. [概要](#概要)
4. [注解](#注解)
5. [示例](#示例)
6. [参阅](#参阅)

## 类型

由模块 `m3` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`Qualifier`](#qualifier) | 向量、矩阵列和四元数的对齐方式（枚举） |

## 概念

由模块 `m3` 导出 · 命名空间 `m3`

### 标量类型

| 名称 | 说明 |
| --- | --- |
| [`c_Arithmetic`](#c_arithmetic-c_floatingpoint-c_divisioninteger) | 无 cv 限定的算术类型 |
| [`c_FloatingPoint`](#c_arithmetic-c_floatingpoint-c_divisioninteger) | 浮点类型 |
| [`c_DivisionInteger`](#c_arithmetic-c_floatingpoint-c_divisioninteger) | 除 `bool` 及其 cv 限定形式以外的整数类型 |

### 维数与尺寸

| 名称 | 说明 |
| --- | --- |
| [`c_ValidVecDimension`](#c_validvecdimension-c_validmatrixsize) | 支持的向量维数 |
| [`c_ValidMatrixSize`](#c_validvecdimension-c_validmatrixsize) | 支持的矩阵尺寸 |

### 向量与矩阵

| 名称 | 说明 |
| --- | --- |
| [`c_VectorLike`](#c_vectorlike-c_matrixlike) | 固定维数向量的类型要求 |
| [`c_MatrixLike`](#c_vectorlike-c_matrixlike) | 固定尺寸矩阵的类型要求 |

## 概要

### Qualifier

```cpp
enum class Qualifier { aligned_none, aligned_low, aligned_medium, aligned_high };
```

指定[向量](vector.zh-CN.md#vec)、[矩阵](matrix.zh-CN.md#mat)各列或[四元数](rotation.zh-CN.md#quat)的对齐要求。限定符是类型的一部分。二元运算通常要求两个操作数推导出相同的 `Q`。

#### 枚举常量

| 枚举值 | 对齐字节数 |
| --- | --- |
| `aligned_none` | `alignof(T)`，默认值 |
| `aligned_low` | `alignof(std::max_align_t)` |
| `aligned_medium` | 16 |
| `aligned_high` | 32 |

### c_Arithmetic, c_FloatingPoint, c_DivisionInteger

```cpp
template <class T> concept c_Arithmetic = /* ... */;
template <class T> concept c_FloatingPoint = std::floating_point<T>;
template <class T> concept c_DivisionInteger = /* ... */;
```

| 概念 | 满足条件 |
| --- | --- |
| `c_Arithmetic<T>` | `T` 是不带 const 或 volatile 的算术类型，包括 `bool`。 |
| `c_FloatingPoint<T>` | `T` 是浮点类型，可以带 const 或 volatile 限定。 |
| `c_DivisionInteger<T>` | `T` 是整数类型，排除 `bool` 及其 cv 限定形式。 |

#### 类型约束

容器还要求 `c_Arithmetic<T>`。只读向量写成 `const Vec<3, float>`。

### c_ValidVecDimension, c_ValidMatrixSize

```cpp
template <int L> concept c_ValidVecDimension = (L >= 1 && L <= 4);
template <int C, int R> concept c_ValidMatrixSize = (C == R && C >= 2 && C <= 4);
```

`L` 为分量数，`C` 和 `R` 分别为列数和行数。当前仅支持方阵。

### c_VectorLike, c_MatrixLike

```cpp
template <class V> concept c_VectorLike = /* ... */;
template <class M> concept c_MatrixLike = /* ... */;
```

两者均要求可默认初始化，具有满足 `c_Arithmetic` 的 `value_type` 及嵌套类型 `qualifier_type`。可变和只读对象的下标访问分别返回对应的左值引用。

- `V::dimension` 必须是有效的编译期向量维数。下标选择标量。
- `M::columns` 和 `M::rows` 必须是符合尺寸要求的 `const int` 常量。下标选择 `M::column_type` 类型的列，该类型满足 `c_VectorLike`，长度为 `M::rows`，元素类型与矩阵相同。

[示例](#示例)

## 注解

不同枚举值的实际对齐可能相同。`aligned_low` 取决于平台 ABI。列尾填充可能改变列步长，三维向量仍只有三个可访问的元素。连续系数数组应使用[紧凑导出](matrix.zh-CN.md#to_column_major_array)。上传到着色器前还须单独核对目标缓冲区的布局。

自定义类型无需继承库中的类型即可满足 `c_VectorLike` 或 `c_MatrixLike`。形参明确写为 `Vec` 或 `Mat` 的重载仍要求对应的类模板。

## 示例

```cpp
import std;
import m3;

template <m3::c_VectorLike V>
constexpr auto first_component(const V &v)
{
  return v[0];
}

int main()
{
  const m3::vec3 position{3.f, 4.f, 5.f};
  std::println("{}", first_component(position));
}
```

**可能的输出**

```text
3
```

## 参阅

[向量](vector.zh-CN.md) · [方阵与求逆](matrix.zh-CN.md) · [四元数与旋转](rotation.zh-CN.md)
