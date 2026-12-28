export module m3.math:exp;

import std;

import m3.detail;
import m3.vector;

export namespace m3
{

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T pow(T x, T y) noexcept
{
  return std::pow(x, y);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> pow(const Vec<L, T, Q> &x, const Vec<L, T, Q> &y) noexcept
{
  return detail::apply_binary(x, y, [](T a, T b) noexcept { return m3::pow(a, b); });
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T exp(T x) noexcept
{
  return std::exp(x);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> exp(const Vec<L, T, Q> &v) noexcept
{
  return detail::apply_unary(v, [](T x) noexcept { return m3::exp(x); });
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T log(T x) noexcept
{
  return std::log(x);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> log(const Vec<L, T, Q> &v) noexcept
{
  return detail::apply_unary(v, [](T x) noexcept { return m3::log(x); });
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T exp2(T x) noexcept
{
  return std::exp2(x);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> exp2(const Vec<L, T, Q> &v) noexcept
{
  return detail::apply_unary(v, [](T x) noexcept { return m3::exp2(x); });
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T log2(T x) noexcept
{
  return std::log2(x);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> log2(const Vec<L, T, Q> &v) noexcept
{
  return detail::apply_unary(v, [](T x) noexcept { return m3::log2(x); });
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T sqrt(T x) noexcept
{
  return std::sqrt(x);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> sqrt(const Vec<L, T, Q> &v) noexcept
{
  return detail::apply_unary(v, [](T x) noexcept { return m3::sqrt(x); });
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T inversesqrt(T x) noexcept
{
  if (x == T{0})
    return std::signbit(x) ? -std::numeric_limits<T>::infinity()
                           : std::numeric_limits<T>::infinity();
  if (!(x > T{0}))
    return std::numeric_limits<T>::quiet_NaN();
  if (std::isinf(x))
    return T{0};
  return T{1} / std::sqrt(x);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> inversesqrt(const Vec<L, T, Q> &v) noexcept
{
  return detail::apply_unary(v, [](T x) noexcept { return m3::inversesqrt(x); });
}

} // namespace m3
