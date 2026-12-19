export module m3.math:trig;

import std;

import m3.detail;
import m3.vector;

namespace m3::detail {

/// @brief Preserve long double precision even on standard libraries that
/// initialize their variable template from an unsuffixed double literal.
inline constexpr long double angle_pi =
    3.1415926535897932384626433832795028841971693993751L;

} // namespace m3::detail

export namespace m3 {

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T sin(T x) noexcept {
  return std::sin(x);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> sin(const Vec<L, T, Q> &v) noexcept {
  return detail::apply_unary(v, [](T x) noexcept { return m3::sin(x); });
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T cos(T x) noexcept {
  return std::cos(x);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> cos(const Vec<L, T, Q> &v) noexcept {
  return detail::apply_unary(v, [](T x) noexcept { return m3::cos(x); });
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T tan(T x) noexcept {
  return std::tan(x);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> tan(const Vec<L, T, Q> &v) noexcept {
  return detail::apply_unary(v, [](T x) noexcept { return m3::tan(x); });
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T asin(T x) noexcept {
  return std::asin(x);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> asin(const Vec<L, T, Q> &v) noexcept {
  return detail::apply_unary(v, [](T x) noexcept { return m3::asin(x); });
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T acos(T x) noexcept {
  return std::acos(x);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> acos(const Vec<L, T, Q> &v) noexcept {
  return detail::apply_unary(v, [](T x) noexcept { return m3::acos(x); });
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T atan(T x) noexcept {
  return std::atan(x);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> atan(const Vec<L, T, Q> &v) noexcept {
  return detail::apply_unary(v, [](T x) noexcept { return m3::atan(x); });
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T atan2(T y, T x) noexcept {
  return std::atan2(y, x);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> atan2(const Vec<L, T, Q> &y,
                             const Vec<L, T, Q> &x) noexcept {
  return detail::apply_binary(
      y, x, [](T a, T b) noexcept { return m3::atan2(a, b); });
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T radians(T degrees) noexcept {
  return degrees * (static_cast<T>(detail::angle_pi) / static_cast<T>(180));
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> radians(const Vec<L, T, Q> &v) noexcept {
  return detail::apply_unary(v, [](T x) noexcept { return m3::radians(x); });
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T degrees(T radians) noexcept {
  return radians * (static_cast<T>(180) / static_cast<T>(detail::angle_pi));
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> degrees(const Vec<L, T, Q> &v) noexcept {
  return detail::apply_unary(v, [](T x) noexcept { return m3::degrees(x); });
}

} // namespace m3
