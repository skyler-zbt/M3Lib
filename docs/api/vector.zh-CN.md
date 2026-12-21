# 向量

[API 索引](../API.zh-CN.md) · [English](vector.md)

定义于 `m3.vector`，使用 `import m3;` 导入。下列声明默认位于 `m3` 命名空间，`V` 表示 `Vec<L, T, Q>`。

## Vec

```cpp
template<int L, c_Arithmetic T, Qualifier Q = Qualifier::aligned_none>
  requires c_ValidVecDimension<L>
class Vec;
```

拥有 `L` 个连续分量，下标从零开始。`L` 为 1、2、3 或 4，`T` 是无 cv 限定的算术类型，`Q` 选择[对齐](types.zh-CN.md#qualifier)。

| 名称 | 含义 |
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

(1) 所有分量初始化为零。

(2) 将每个分量设为 `scalar`。

(3)–(5) 按顺序复制实参，实参数量必须等于 `L`。

(6)–(8) 复制同一数组的前 `L` 个元素。允许可写或只读来源，多余元素被忽略。

**参数** `ptr` 是可转换到 `const T*` 的指针。`values` 的长度 `N ≥ L` 须在编译期已知，元素须与 `const T[]` 兼容。不提供跨元素类型或跨维度的向量转换。对于外部未知界数组，只有调用者能确保长度时才可传 `&values[0]`。

**错误处理** 值为空的 `T*` 或 `const T*` 触发 `std::abort`。调用者须保证至少还有 `L` 个可读元素。

**布尔分量** 单个 `bool*` 或 `const bool*` 表示数组的起始位置。标量重载拒绝类型不匹配的裸指针、成员指针和字面量 `nullptr`。重载 (3)–(5) 拒绝直接传入的指针和数组。若要表达真假，请显式传入 `ptr != nullptr`。这些检查不涵盖类类型的自定义转换。

## 分量访问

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

**返回值** 同一行的名称访问同一个对象。左值返回 `T&` 或 `const T&`，右值按值返回 `T`。越界下标触发 `std::abort`。访问不存在的具名分量会导致编译失败。

## value_ptr

```cpp
constexpr T* value_ptr() & noexcept;
constexpr const T* value_ptr() const & noexcept;
```

返回指向首分量的借用指针，可访问 `L` 个标量。使用指针时向量必须仍然存活。不能在临时向量上调用此成员。

## get

```cpp
template<std::size_t I> constexpr T& get(V& v) noexcept;              // (1)
template<std::size_t I> constexpr const T& get(const V& v) noexcept;  // (2)
template<std::size_t I> constexpr T&& get(V&& v) noexcept;            // (3)
template<std::size_t I> constexpr const T&& get(const V&& v) noexcept;// (4)
```

**返回值** 指向分量 `I` 的引用，要求 `I < L`。重载 (3) 和 (4) 即使接收右值也返回引用。用 `get` 保存临时向量的分量引用，完整表达式结束后可能悬空。

`std::tuple_size_v<V>` 为 `L`，`std::tuple_element_t<I, V>` 为 `T`。使用结构化绑定时同时导入 `std` 和 `m3`，尤其是拆解返回的 `std::array` 时。

**注** 对于 `m3::ivec3 v`，`v[1]`、`v.y()`、`v.g()`、`v.t()` 和 `m3::get<1>(v)` 都引用第二个分量。使用 `auto& [x, y, z] = v;` 时，`y` 也引用该分量。`v.value_ptr()[1]` 访问的是同一分量，但会绕过向量的越界检查。按下标访问时直接写 `v[1]`，需要向外部接口传递指针时再用 `value_ptr()`。

## 运算符

| 表达式 | 操作 | 结果 |
| --- | --- | --- |
| `-v` | 各分量取负 | `V` |
| `v + u`、`v - u`、`v * u` | 逐分量运算 | `V` |
| `v + t`、`t + v`、`v - t`、`t - v`、`v * t`、`t * v` | 各分量与 `T` 类型的 `t` 运算 | `V` |
| `v / u`、`v / t` | 浮点除法 | `V` |
| `+=`、`-=`、`*=`、`/=` | 右操作数为向量或标量，写回 `v`。`/=` 仅限浮点 | `V&` |
| `v == u`、`v != u` | 所有分量相等，或对此取反 | `bool` |

**整数范围** 有符号整数分量的和、差、积都须能用 `T` 表示，连续运算的每一步也须满足这一要求。有符号加减溢出可能导致未定义行为，不能依赖回绕结果。对有符号最小值取负触发 `std::abort`。整数除法见[受检除法](division.zh-CN.md#try_divide)，内积见 [dot](geometry.zh-CN.md#dot)。

**布尔分量** 每个算术结果都会转回 `bool`，因此 `+`、`-` 和 `*` 分别等效于或、异或和与。一元 `-` 保持布尔分量不变。

## std::formatter

若满足 `std::formattable<T, char>`，`std::formatter<V, char>` 使用标量默认格式，以方括号包围列表，分量间以逗号和空格分隔。非空格式说明在格式检查时被拒绝，或在运行期解析时抛出 `std::format_error`。

### 示例

```cpp
import std;
import m3;

int main() {
  const m3::ivec3 position{7, 8, 9};
  std::println("position = {}", position);
}
```

可能的输出

```text
position = [7, 8, 9]
```

**参阅** [矩阵乘法](matrix.zh-CN.md#矩阵乘法) · [写回](division.zh-CN.md#add_into-subtract_into-multiply_into-divide_into)
