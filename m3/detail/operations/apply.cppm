export module m3.detail:apply;

import std;

import m3.detail.concepts;
import :ops;

namespace m3::detail
{

template <typename Op, typename T>
concept c_BinaryOp = requires(const Op &op, const T &a, const T &b) {
  { op(a, b) } -> std::convertible_to<T>;
};

template <typename Op, typename T>
concept c_UnaryOp = requires(const Op &op, const T &a) {
  { op(a) } -> std::convertible_to<T>;
};

} // namespace m3::detail

export namespace m3::detail
{

// out may be the same vector as either input. Only logical components are
// written.
template <c_VectorLike V, typename Op>
requires c_BinaryOp<Op, typename V::value_type>
constexpr V &apply_binary_into(V &out, const V &a, const V &b, const Op &op)
{
  for (int i = 0; i < V::dimension; ++i)
    out[i] = op(a[i], b[i]);
  return out;
}

template <c_VectorLike V, typename Op>
requires c_BinaryOp<Op, typename V::value_type>
constexpr V &apply_scalar_binary_right_into(
  V &out,
  const V &v,
  const typename V::value_type s,
  const Op &op)
{
  for (int i = 0; i < V::dimension; ++i)
    out[i] = op(v[i], s);
  return out;
}

template <c_VectorLike V, typename Op>
requires c_BinaryOp<Op, typename V::value_type>
[[nodiscard]]
constexpr V apply_binary(const V &a, const V &b, const Op &op)
{
  V result;
  if constexpr (std::is_same_v<Op, Div>)
  {
    apply_binary_into(result, a, b, op);
  }
  else
  {
    result[0] = op(a[0], b[0]);
    if constexpr (V::dimension >= 2)
      result[1] = op(a[1], b[1]);
    if constexpr (V::dimension >= 3)
      result[2] = op(a[2], b[2]);
    if constexpr (V::dimension >= 4)
      result[3] = op(a[3], b[3]);
  }
  return result;
}

template <c_VectorLike V, typename Op>
requires c_UnaryOp<Op, typename V::value_type>
[[nodiscard]]
constexpr V apply_unary(const V &a, const Op &op)
{
  V result;
  result[0] = op(a[0]);
  if constexpr (V::dimension >= 2)
    result[1] = op(a[1]);
  if constexpr (V::dimension >= 3)
    result[2] = op(a[2]);
  if constexpr (V::dimension >= 4)
    result[3] = op(a[3]);
  return result;
}

template <c_VectorLike V, typename Op>
requires c_BinaryOp<Op, typename V::value_type>
[[nodiscard]]
constexpr V apply_scalar_binary_left(const typename V::value_type s, const V &v, const Op &op)
{
  return apply_unary(v, [s, &op](const auto &x) { return op(s, x); });
}

template <c_VectorLike V, typename Op>
requires c_BinaryOp<Op, typename V::value_type>
[[nodiscard]]
constexpr V apply_scalar_binary_right(const V &v, const typename V::value_type s, const Op &op)
{
  if constexpr (std::is_same_v<Op, Div>)
  {
    // A shared nonzero divisor needs just one check for all lanes at runtime.
    if constexpr (std::floating_point<typename V::value_type>)
      if (!std::is_constant_evaluated() && s != 0)
        return apply_scalar_binary_right(v, s, std::divides<>{});

    V result;
    apply_scalar_binary_right_into(result, v, s, op);
    return result;
  }
  else
  {
    return apply_unary(v, [s, &op](const auto &x) { return op(x, s); });
  }
}

} // namespace m3::detail
