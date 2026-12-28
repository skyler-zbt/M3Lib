# Type requirements and alignment

[API index](../API.md) · [简体中文](types.zh-CN.md)

`Qualifier` specifies alignment. Concepts constrain element types, dimensions and access.

## Contents

1. [Types](#types)
2. [Concepts](#concepts)
   1. [Scalar types](#scalar-types)
   2. [Dimensions and sizes](#dimensions-and-sizes)
   3. [Vectors and matrices](#vectors-and-matrices)
3. [Synopsis](#synopsis)
4. [Notes](#notes)
5. [Example](#example)
6. [See also](#see-also)

## Types

Exported by module `m3` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`Qualifier`](#qualifier) | Alignment of vectors, matrix columns and quaternions (enumeration) |

## Concepts

Exported by module `m3` · Namespace `m3`

### Scalar types

| Name | Description |
| --- | --- |
| [`c_Arithmetic`](#c_arithmetic-c_floatingpoint-c_divisioninteger) | CV-unqualified arithmetic type |
| [`c_FloatingPoint`](#c_arithmetic-c_floatingpoint-c_divisioninteger) | Floating-point type |
| [`c_DivisionInteger`](#c_arithmetic-c_floatingpoint-c_divisioninteger) | Integer type other than `bool` or cv-qualified `bool` |

### Dimensions and sizes

| Name | Description |
| --- | --- |
| [`c_ValidVecDimension`](#c_validvecdimension-c_validmatrixsize) | Supported vector dimensions |
| [`c_ValidMatrixSize`](#c_validvecdimension-c_validmatrixsize) | Supported matrix sizes |

### Vectors and matrices

| Name | Description |
| --- | --- |
| [`c_VectorLike`](#c_vectorlike-c_matrixlike) | Type requirements for a fixed-size vector |
| [`c_MatrixLike`](#c_vectorlike-c_matrixlike) | Type requirements for a fixed-size matrix |

## Synopsis

### Qualifier

```cpp
enum class Qualifier { aligned_none, aligned_low, aligned_medium, aligned_high };
```

Selects the requested alignment of a [vector](vector.md#vec), each column of a [matrix](matrix.md#mat), or a [quaternion](rotation.md#quat). The qualifier is part of the type. Binary operations normally deduce the same `Q` from both operands.

#### Enumerators

| Enumerator | Alignment in bytes |
| --- | --- |
| `aligned_none` | `alignof(T)` (default) |
| `aligned_low` | `alignof(std::max_align_t)` |
| `aligned_medium` | 16 |
| `aligned_high` | 32 |

### c_Arithmetic, c_FloatingPoint, c_DivisionInteger

```cpp
template <class T> concept c_Arithmetic = /* ... */;
template <class T> concept c_FloatingPoint = std::floating_point<T>;
template <class T> concept c_DivisionInteger = /* ... */;
```

| Concept | Satisfied when |
| --- | --- |
| `c_Arithmetic<T>` | `T` is a cv-unqualified arithmetic type, including `bool`. |
| `c_FloatingPoint<T>` | `T` is a floating-point type, possibly cv-qualified. |
| `c_DivisionInteger<T>` | `T` is an integral type other than possibly cv-qualified `bool`. |

#### Type constraints

Containers also require `c_Arithmetic<T>`. For a read-only vector use `const Vec<3, float>`.

### c_ValidVecDimension, c_ValidMatrixSize

```cpp
template <int L> concept c_ValidVecDimension = (L >= 1 && L <= 4);
template <int C, int R> concept c_ValidMatrixSize = (C == R && C >= 2 && C <= 4);
```

`L` counts components. `C` and `R` count columns and rows respectively. Only square matrices are supported.

### c_VectorLike, c_MatrixLike

```cpp
template <class V> concept c_VectorLike = /* ... */;
template <class M> concept c_MatrixLike = /* ... */;
```

Both require default initialization, an arithmetic `value_type` and a nested `qualifier_type`. Mutable and const subscripts must return corresponding lvalue references.

- `V::dimension` must be a valid constant vector dimension. Subscripts select scalars.
- `M::columns` and `M::rows` must be `const int` constants of a supported shape. Subscripts select `M::column_type`, a vector-like type of length `M::rows` with the same element type.

[Example](#example)

## Notes

Two enumerators can request the same alignment. `aligned_low` depends on the platform ABI. Padding can change the column stride, but a three-component vector still has only three accessible elements. Use [packed export](matrix.md#to_column_major_array) for a contiguous array of coefficients. Check the target buffer layout separately before uploading to a shader.

User-defined types can satisfy `c_VectorLike` or `c_MatrixLike` without inheriting from a library type. An overload with a `Vec` or `Mat` parameter still requires that class template.

## Example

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

**Possible output**

```text
3
```

## See also

[Vectors](vector.md) · [Square matrices and inversion](matrix.md) · [Quaternions and rotations](rotation.md)
