# Type requirements and alignment

[API index](../API.md) · [简体中文](types.zh-CN.md)

Import `m3` to use these names in namespace `m3`. User-defined types can satisfy `c_VectorLike` or `c_MatrixLike` without inheriting from a library type. An overload declared with a `Vec` or `Mat` parameter still requires that class template.

## Qualifier

```cpp
enum class Qualifier { aligned_none, aligned_low, aligned_medium, aligned_high };
```

Selects the requested alignment of a [vector](vector.md#vec), each column of a [matrix](matrix.md#mat), or a [quaternion](rotation.md#quat). The qualifier is part of the type. Binary operations normally deduce the same `Q` from both operands.

| Enumerator | Alignment in bytes |
| --- | --- |
| `aligned_none` | `alignof(T)` (default) |
| `aligned_low` | `alignof(std::max_align_t)` |
| `aligned_medium` | 16 |
| `aligned_high` | 32 |

**Notes** Two enumerators can request the same alignment. `aligned_low` depends on the platform ABI. Padding can change the column stride, but a three-component vector still has only three accessible elements. Use [packed export](matrix.md#to_column_major_array) for a contiguous array of coefficients. Check the target buffer layout separately before uploading to a shader.

## c_Arithmetic, c_FloatingPoint, c_DivisionInteger

```cpp
template<class T> concept c_Arithmetic = /* ... */;
template<class T> concept c_FloatingPoint = std::floating_point<T>;
template<class T> concept c_DivisionInteger = /* ... */;
```

| Concept | Satisfied when |
| --- | --- |
| `c_Arithmetic<T>` | `T` is a cv-unqualified arithmetic type, including `bool`. |
| `c_FloatingPoint<T>` | `T` is a floating-point type, possibly cv-qualified. |
| `c_DivisionInteger<T>` | `T` is an integral type other than possibly cv-qualified `bool`. |

Containers also require `c_Arithmetic<T>`. For a read-only vector use `const Vec<3, float>`.

## c_ValidVecDimension, c_ValidMatrixSize

```cpp
template<int L> concept c_ValidVecDimension = (L >= 1 && L <= 4);
template<int C, int R> concept c_ValidMatrixSize = (C == R && C >= 2 && C <= 4);
```

`L` counts components. `C` and `R` count columns and rows respectively. Only square matrices are supported.

## c_VectorLike, c_MatrixLike

```cpp
template<class V> concept c_VectorLike = /* ... */;
template<class M> concept c_MatrixLike = /* ... */;
```

Both require default initialization, an arithmetic `value_type` and a nested `qualifier_type`. Mutable and const subscripts must return corresponding lvalue references.

- `V::dimension` must be a valid constant vector dimension. Subscripts select scalars.
- `M::columns` and `M::rows` must be `const int` constants of a supported shape. Subscripts select `M::column_type`, a vector-like type of length `M::rows` with the same element type.

### Example

```cpp
import std;
import m3;

template<m3::c_VectorLike V>
constexpr auto first_component(const V& v) {
  return v[0];
}

int main() {
  const m3::vec3 position{3.f, 4.f, 5.f};
  std::println("{}", first_component(position));
}
```

Possible output

```text
3
```
