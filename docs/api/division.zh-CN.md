# 除法与输出参数

[API 索引](../API.zh-CN.md) · [English](division.md)

使用 `import m3;`。以下声明以 `V` 表示 `Vec<L, T, Q>`，以 `M` 表示 `Mat<C, R, T, Q>`。同一次调用的容器参数类型须相同。标量除数的类型为元素类型 `T`。

| 操作 | 浮点数 | 非 `bool` 整数 |
| --- | --- | --- |
| 向量除以向量 | `a / b` | [`try_divide(a, b)`](#try_divide) |
| 向量或矩阵除以标量 | `a / t` | [`try_divide(a, t)`](#try_divide) |
| 矩阵逐元素相除 | [`component_divide(a, b)`](matrix.zh-CN.md#component_multiply-component_divide) | [`try_component_divide(a, b)`](#try_component_divide) |
| 写回向量商 | `divide_into(out, a, b)` | [`try_divide_into(out, a, b)`](#try_divide_into) |

浮点除法逐分量执行标量除法。在屏蔽浮点异常且未启用快速数学优化的 IEEE 环境中，运行期 `1 / -0.0` 得到负无穷，`0.0 / 0.0` 得到 NaN。这些表达式未必能常量求值。

## DivideError, DivideReason

```cpp
enum class DivideReason { zero_divisor, quotient_out_of_range };
struct DivideError {
  DivideReason reason;
  std::size_t component;
};
```

受检除法报告遍历顺序中的首个错误。向量使用从零开始的分量下标。矩阵使用 `列号 * R + 行号`。将下标除以 `R` 得列号，取余得行号。

| 原因 | 条件 |
| --- | --- |
| `zero_divisor` | 除数为零。 |
| `quotient_out_of_range` | 有符号类型最小值除以 −1，也包括窄整数类型。 |

## try_divide

```cpp
constexpr std::expected<V, DivideError> try_divide(const V& a, const V& b) noexcept; // (1)
constexpr std::expected<V, DivideError> try_divide(const V& a, T divisor) noexcept; // (2)
constexpr std::expected<M, DivideError> try_divide(const M& a, T divisor) noexcept; // (3)
```

**参数** `T` 满足 `c_DivisionInteger`。(1) 以 `b` 的对应分量为除数。(2) 和 (3) 对所有分量使用同一个 `divisor`。

**返回值** 向零截断的商或[除法错误](#divideerror-dividereason)。输入保持不变。

## try_component_divide

```cpp
constexpr std::expected<M, DivideError>
try_component_divide(const M& a, const M& b) noexcept;
```

返回由 `a(c,r) / b(c,r)` 向零截断后的整数商组成的矩阵，或列优先顺序中的首个错误。`T` 满足 `c_DivisionInteger`。

## try_divide_into

```cpp
constexpr std::expected<void, DivideError>
try_divide_into(V& out, const V& a, const V& b) noexcept;
```

**参数** `T` 须满足 `c_DivisionInteger`。`out` 可以与 `a` 或 `b` 指向同一个向量，三个参数也可以是同一个向量。

**返回值** 全部分量求商成功后，函数将商写入 `out`，返回的 `std::expected` 处于成功状态。失败时可用 `error()` 读取首个[除法错误](#divideerror-dividereason)，**整个输出保持原值**。

### 示例

```cpp
import std;
import m3;

int main() {
  m3::ivec3 values{8, 6, 9};
  const m3::ivec3 divisors{2, 2, 3};
  if (auto result = m3::try_divide_into(values, values, divisors)) {
    std::println("{}", values);
  } else {
    std::println("Division failed at component {}", result.error().component);
  }
}
```

可能的输出

```text
[4, 3, 3]
```

## add_into, subtract_into, multiply_into, divide_into

```cpp
constexpr V& add_into(V& out, const V& a, const V& b) noexcept;       // (1)
constexpr V& subtract_into(V& out, const V& a, const V& b) noexcept;  // (2)
constexpr V& multiply_into(V& out, const V& a, const V& b) noexcept;  // (3)
constexpr V& divide_into(V& out, const V& a, const V& b) noexcept;    // (4)
```

**效果** 将各分量的和、差、积或浮点商写入 `out`。(1)–(3) 接受算术元素，(4) 仅限浮点。允许任一输入与 `out` 为同一个对象。

**返回值** 对 `out` 的引用。本页运算的最坏时间复杂度均与元素数量成正比。
