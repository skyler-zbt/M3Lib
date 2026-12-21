export module m3.math:common;

import std;

import m3.detail;
import m3.vector;

namespace m3::detail {

/// @brief Round the product to the component type before subtraction.
/// @details The observable store prevents an optimizer from contracting
/// both operations, even in a downstream translation unit.
template <c_FloatingPoint T>
constexpr T rounded_product(T a, T b) noexcept {
  if consteval {
    return a * b;
  } else {
    volatile T product = a * b;
    return product;
  }
}

template <c_Arithmetic T>
constexpr void check_clamp_bounds(T min_value, T max_value) noexcept {
  if (min_value > max_value) [[unlikely]] {
    std::abort();
  }
}

/// @brief Detect a potentially overflowing interval width before subtraction.
template <c_FloatingPoint T>
constexpr bool needs_half_scale(T low, T high) noexcept {
  return low < T{0} && high >= std::numeric_limits<T>::max() + low;
}

/// @brief Evaluate the smoothstep cubic for a parameter in [0, 1].
template <c_FloatingPoint T>
constexpr T smoothstep_curve(T t) noexcept {
  return t * t * (T{3} - T{2} * t);
}

} // namespace m3::detail

export namespace m3 {

template <c_Arithmetic T>
[[nodiscard]]
constexpr T mix(T x, T y, T a) noexcept {
  if constexpr (std::is_floating_point_v<T>) {
    if (x == y && std::isfinite(x) && std::isfinite(a)) {
      return x;
    }
  }
  const auto factor = detail::arithmetic_operand(a);
  return static_cast<T>(detail::arithmetic_operand(x) *
                            (detail::arithmetic_operand(T{1}) - factor) +
                        detail::arithmetic_operand(y) * factor);
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> mix(const Vec<L, T, Q> &x, const Vec<L, T, Q> &y,
                           T a) noexcept {
  return detail::apply_binary(
      x, y, [a](T left, T right) noexcept { return m3::mix(left, right, a); });
}

/// @brief Clamps each input to the closed interval.
/// @pre min_value <= max_value. Reversed bounds call std::abort.
template <c_Arithmetic T>
[[nodiscard]]
constexpr T clamp(T x, T min_value, T max_value) noexcept {
  detail::check_clamp_bounds(min_value, max_value);
  return std::clamp(x, min_value, max_value);
}

/// @brief Clamps each input to the closed interval.
/// @pre min_value <= max_value. Reversed bounds call std::abort.
template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> clamp(const Vec<L, T, Q> &x, T min_value,
                             T max_value) noexcept {
  detail::check_clamp_bounds(min_value, max_value);
  return detail::apply_unary(x, [min_value, max_value](T value) noexcept {
    return std::clamp(value, min_value, max_value);
  });
}

template <c_Arithmetic T>
[[nodiscard]]
constexpr T lerp(T x, T y, T a) noexcept {
  return mix(x, y, a);
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> lerp(const Vec<L, T, Q> &x, const Vec<L, T, Q> &y,
                            T a) noexcept {
  return mix(x, y, a);
}

template <c_Arithmetic T>
[[nodiscard]]
constexpr T abs(T x) noexcept {
  // For signed integers the positive magnitude must be representable in T.
  return x < T{0} ? detail::Neg{}(x) : x;
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> abs(const Vec<L, T, Q> &x) noexcept {
  return detail::apply_unary(x,
                             [](T value) noexcept { return m3::abs(value); });
}

template <c_Arithmetic T>
[[nodiscard]]
constexpr T sign(T x) noexcept {
  if (x > static_cast<T>(0))
    return static_cast<T>(1);
  if (x < static_cast<T>(0))
    return static_cast<T>(-1);
  return static_cast<T>(0);
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> sign(const Vec<L, T, Q> &x) noexcept {
  return detail::apply_unary(x,
                             [](T value) noexcept { return m3::sign(value); });
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T floor(T x) noexcept {
  return std::floor(x);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> floor(const Vec<L, T, Q> &x) noexcept {
  return detail::apply_unary(x,
                             [](T value) noexcept { return m3::floor(value); });
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T ceil(T x) noexcept {
  return std::ceil(x);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> ceil(const Vec<L, T, Q> &x) noexcept {
  return detail::apply_unary(x,
                             [](T value) noexcept { return m3::ceil(value); });
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T fract(T x) noexcept {
  return x - std::floor(x);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> fract(const Vec<L, T, Q> &x) noexcept {
  return detail::apply_unary(x,
                             [](T value) noexcept { return m3::fract(value); });
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T mod(T x, T y) noexcept {
  const auto reduce = [x, y] {
    // fmod reduces the arguments without needing a representable quotient.
    auto remainder = std::fmod(x, y);
    if (remainder != T{0} && ((remainder < T{0}) != (y < T{0}))) {
      remainder += y;
    }
    return remainder;
  };
  const T divisor_magnitude = std::abs(y);
  const T limit = std::numeric_limits<T>::max();
  // Preflight the same overflow cases at compile time and at run time.
  if (divisor_magnitude < T{1} && std::abs(x) >= limit * divisor_magnitude) {
    return reduce();
  }
  const T quotient = std::floor(x / y);
  const T quotient_magnitude = std::abs(quotient);
  if (quotient_magnitude > T{1} &&
      divisor_magnitude >= limit / quotient_magnitude) {
    return reduce();
  }
  return x - detail::rounded_product(y, quotient);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> mod(const Vec<L, T, Q> &x,
                           const Vec<L, T, Q> &y) noexcept {
  return detail::apply_binary(x, y,
                              [](T a, T b) noexcept { return m3::mod(a, b); });
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> mod(const Vec<L, T, Q> &x, T y) noexcept {
  return detail::apply_scalar_binary_right(
      x, y, [](T a, T b) noexcept { return m3::mod(a, b); });
}

template <c_Arithmetic T>
[[nodiscard]]
constexpr T min(T x, T y) noexcept {
  return x < y ? x : y;
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> min(const Vec<L, T, Q> &x,
                           const Vec<L, T, Q> &y) noexcept {
  return detail::apply_binary(x, y,
                              [](T a, T b) noexcept { return m3::min(a, b); });
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> min(const Vec<L, T, Q> &x, T y) noexcept {
  return detail::apply_scalar_binary_right(
      x, y, [](T a, T b) noexcept { return m3::min(a, b); });
}

template <c_Arithmetic T>
[[nodiscard]]
constexpr T max(T x, T y) noexcept {
  return x > y ? x : y;
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> max(const Vec<L, T, Q> &x,
                           const Vec<L, T, Q> &y) noexcept {
  return detail::apply_binary(x, y,
                              [](T a, T b) noexcept { return m3::max(a, b); });
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> max(const Vec<L, T, Q> &x, T y) noexcept {
  return detail::apply_scalar_binary_right(
      x, y, [](T a, T b) noexcept { return m3::max(a, b); });
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T step(T edge, T x) noexcept {
  return x < edge ? static_cast<T>(0) : static_cast<T>(1);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> step(T edge, const Vec<L, T, Q> &x) noexcept {
  return detail::apply_scalar_binary_left(
      edge, x,
      [](T threshold, T value) noexcept { return m3::step(threshold, value); });
}

/// @brief Interpolates smoothly from zero to one between the edges.
/// @pre edge0 < edge1. The caller must enforce this ordering.
template <c_FloatingPoint T>
[[nodiscard]]
constexpr T smoothstep(T edge0, T edge1, T x) noexcept {
  if (x <= edge0)
    return T{0};
  if (x >= edge1)
    return T{1};
  const auto t = detail::needs_half_scale(edge0, edge1)
                     ? (x / T{2} - edge0 / T{2}) / (edge1 / T{2} - edge0 / T{2})
                     : (x - edge0) / (edge1 - edge0);
  return detail::smoothstep_curve(t);
}

/// @brief Interpolates smoothly from zero to one between the edges.
/// @pre edge0 < edge1. The caller must enforce this ordering.
template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> smoothstep(T edge0, T edge1,
                                  const Vec<L, T, Q> &x) noexcept {
  // Check the shared interval once. Keep the scalar endpoint handling for
  // exceptional widths and avoid passing unordered bounds to std::clamp.
  if (!(edge0 < edge1) || detail::needs_half_scale(edge0, edge1)) [[unlikely]] {
    return detail::apply_unary(x, [edge0, edge1](T value) noexcept {
      return m3::smoothstep(edge0, edge1, value);
    });
  }
  const T width = edge1 - edge0;
  return detail::apply_unary(x, [=](T value) noexcept {
    // Clamp before division to avoid overflow even for subnormal widths.
    return detail::smoothstep_curve((std::clamp(value, edge0, edge1) - edge0) /
                                    width);
  });
}

} // namespace m3
