# Vectors

[API index](../API.md) · [简体中文](vector.zh-CN.md)

Defined in `m3.vector`. Use `import m3;`. Unless qualified otherwise, the declarations below belong to `m3`. `V` denotes `Vec<L, T, Q>`.

## Vec

```cpp
template<int L, c_Arithmetic T, Qualifier Q = Qualifier::aligned_none>
  requires c_ValidVecDimension<L>
class Vec;
```

Owns `L` contiguous components, numbered from zero. `L` is 1, 2, 3 or 4. `T` is an unqualified arithmetic type. `Q` selects [alignment](types.md#qualifier).

| Name | Meaning |
| --- | --- |
| `value_type`, `qualifier_type` | `T`, `m3::Qualifier` |
| `static constexpr int dimension` | `L` |
| `vec2`, `vec3`, `vec4` | `Vec<2, float>`, `Vec<3, float>`, `Vec<4, float>` |
| `ivec2`, `ivec3`, `ivec4` | `Vec<2, int>`, `Vec<3, int>`, `Vec<4, int>` |

## Vec::Vec

```cpp
Vec() = default;                                                // (1)
constexpr explicit Vec(T scalar) noexcept;                      // (2)
constexpr Vec(const T& x, const T& y) noexcept;                  // (3)
constexpr Vec(const T& x, const T& y, const T& z) noexcept;      // (4)
constexpr Vec(const T& x, const T& y, const T& z,
              const T& w) noexcept;                             // (5)
template<class P> constexpr explicit Vec(P&& ptr) noexcept;      // (6)
template<std::size_t N>
constexpr explicit Vec(const T (&values)[N]) noexcept;          // (7)
template<class U, std::size_t N>
constexpr explicit Vec(std::span<U, N> values) noexcept;        // (8)
```

(1) Initializes all components to zero.

(2) Copies `scalar` into every component.

(3)–(5) copy the arguments in order. The argument count must equal `L`.

(6)–(8) copy the first `L` elements of one array. The source may be mutable or const. Extra elements are ignored.

**Parameters** `ptr` is a pointer convertible to `const T*`. `values` has a known extent `N ≥ L` and an element type compatible with `const T[]`. No conversion between element types or vector dimensions is provided. For an unbounded external array, pass `&values[0]` only if the length is known to the caller.

**Error handling** A null `T*` or `const T*` calls `std::abort`. The caller must ensure at least `L` readable elements remain.

**Boolean components** A single `bool*` or `const bool*` denotes the start of a buffer. The scalar overload rejects mismatched raw pointers, member pointers and the literal `nullptr`. Overloads (3)–(5) reject direct pointer and array arguments. For a truth value, pass `ptr != nullptr` explicitly. These checks do not cover user-defined conversions from class types.

## Element access

```cpp
constexpr decltype(auto) operator[](this auto&& self, std::size_t i) noexcept;
constexpr decltype(auto) x(this auto&& self) noexcept;  // likewise for the other names
```

| `i` | Position | Color | Texture | Requirement |
| --- | --- | --- | --- | --- |
| 0 | `x()` | `r()` | `s()` | `L ≥ 1` |
| 1 | `y()` | `g()` | `t()` | `L ≥ 2` |
| 2 | `z()` | `b()` | `p()` | `L ≥ 3` |
| 3 | `w()` | `a()` | `q()` | `L = 4` |

**Return value** All names in one row select the same object. An lvalue returns `T&` or `const T&`. An rvalue returns `T` by value. An invalid index calls `std::abort`. A missing named component is rejected at compile time.

## value_ptr

```cpp
constexpr T* value_ptr() & noexcept;
constexpr const T* value_ptr() const & noexcept;
```

Returns a borrowed pointer to the first of `L` scalars. The vector must outlive the use of the pointer. Calling this member on a temporary is ill-formed.

## get

```cpp
template<std::size_t I> constexpr T& get(V& v) noexcept;              // (1)
template<std::size_t I> constexpr const T& get(const V& v) noexcept;  // (2)
template<std::size_t I> constexpr T&& get(V&& v) noexcept;            // (3)
template<std::size_t I> constexpr const T&& get(const V&& v) noexcept;// (4)
```

**Return value** A reference to component `I`, with `I < L`. Overloads (3) and (4) borrow even from rvalues. Saving a reference to a component of a temporary through `get` can leave it dangling at the end of the full expression.

`std::tuple_size_v<V>` is `L` and `std::tuple_element_t<I, V>` is `T`. Use `import std;` as well as `import m3;` for structured bindings, particularly when decomposing a returned `std::array`.

**Note** For `m3::ivec3 v`, `v[1]`, `v.y()`, `v.g()`, `v.t()` and `m3::get<1>(v)` refer to the second component. With `auto& [x, y, z] = v;`, `y` also refers to that component. The expression `v.value_ptr()[1]` accesses the same component but bypasses the vector’s bounds check. Use `v[1]` for indexed access and `value_ptr()` when an interface needs a pointer.

## Operators

| Expression | Effect | Result |
| --- | --- | --- |
| `-v` | Negates each component | `V` |
| `v + u`, `v - u`, `v * u` | Component-wise arithmetic | `V` |
| `v + t`, `t + v`, `v - t`, `t - v`, `v * t`, `t * v` | Broadcast `t` of type `T` | `V` |
| `v / u`, `v / t` | Floating-point division | `V` |
| `+=`, `-=`, `*=`, `/=` | Update `v` with a vector or scalar right operand. `/=` requires floating point. | `V&` |
| `v == u`, `v != u` | All components equal, or its negation | `bool` |

**Integer range** Keep each signed component sum, difference and product representable in `T`, including each step of a chained expression. Signed overflow in addition or subtraction can cause undefined behavior. Do not rely on wraparound. Negating the signed minimum calls `std::abort`. Use [checked division](division.md#try_divide) for integers and [dot](geometry.md#dot) for the inner product.

**Boolean components** Converting each arithmetic result back to `bool` makes `+`, `-` and `*` behave like OR, XOR and AND respectively. Unary `-` leaves a Boolean component unchanged.

## std::formatter

If `std::formattable<T, char>` holds, `std::formatter<V, char>` writes a bracketed, comma-separated list using the default scalar format. A nonempty format specification is rejected during format checking or throws `std::format_error` during runtime parsing.

### Example

```cpp
import std;
import m3;

int main() {
  const m3::ivec3 position{7, 8, 9};
  std::println("position = {}", position);
}
```

Possible output

```text
position = [7, 8, 9]
```

**See also** [Matrix products](matrix.md#products) · [Write-back](division.md#add_into-subtract_into-multiply_into-divide_into)
