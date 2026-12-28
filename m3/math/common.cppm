export module m3.math:common;

import std;

import m3.detail;
import m3.vector;

namespace m3::detail
{

/// @brief Round the product to the component type before subtraction.
/// @details The observable store prevents an optimizer from contracting
/// both operations, even in a downstream translation unit.
template <c_FloatingPoint T>
constexpr T rounded_product(T a, T b) noexcept
{
  if consteval
  {
    return a * b;
  }
  else
  {
    volatile T product = a * b;
    return product;
  }
}

/// @brief Order the shared bounds once, treating negative zero as the lower zero.
template <c_Arithmetic T>
constexpr bool order_bounds(T &a, T &b) noexcept
{
  if constexpr (std::is_floating_point_v<T>)
  {
    if (std::isnan(a) || std::isnan(b))
      return false;
    if (a == b && std::signbit(b))
      std::swap(a, b);
  }
  if (b < a)
    std::swap(a, b);
  return true;
}

/// @brief Clamp with ordered bounds, keeping the sample on ties or NaN.
template <c_Arithmetic T>
constexpr T clamp_ordered(T x, T low, T high) noexcept
{
  const T lower = x < low ? low : x;
  return lower > high ? high : lower;
}

/// @brief Detect a potentially overflowing interval width before subtraction.
template <c_FloatingPoint T>
constexpr bool needs_half_scale(T low, T high) noexcept
{
  return low < T{0} && high >= std::numeric_limits<T>::max() + low;
}

/// @brief Prepare the shared interval for scalar or per-component sampling.
/// @pre Both endpoints are finite and distinct.
template <c_FloatingPoint T>
constexpr auto smoothstep_curve(T start, T end) noexcept
{
  const T low = std::min(start, end);
  const T high = std::max(start, end);
  const bool halve = needs_half_scale(low, high);
  const T origin = halve ? start / T{2} : start;
  const T width = (halve ? end / T{2} : end) - origin;
  return [=](T x) noexcept
  {
    if consteval
    {
      // At runtime the polynomial propagates a NaN sample naturally.
      if (std::isnan(x))
        return x;
    }
    // Clamp before subtracting, even for the narrowest subnormal interval.
    // A negative width avoids subtracting a near-one curve value from one.
    const T sample = clamp_ordered(x, low, high);
    const T t = ((halve ? sample / T{2} : sample) - origin) / width;
    return t * t * (T{3} - T{2} * t);
  };
}

} // namespace m3::detail

export namespace m3
{

template <c_Arithmetic T>
[[nodiscard]]
constexpr T mix(T x, T y, T a) noexcept
{
  if constexpr (std::is_floating_point_v<T>)
  {
    if (x == y && std::isfinite(x) && std::isfinite(a))
    {
      return x;
    }
  }
  const auto factor = detail::arithmetic_operand(a);
  return static_cast<T>(
    detail::arithmetic_operand(x) * (detail::arithmetic_operand(T{1}) - factor) +
    detail::arithmetic_operand(y) * factor);
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> mix(const Vec<L, T, Q> &x, const Vec<L, T, Q> &y, T a) noexcept
{
  return detail::apply_binary(
    x,
    y,
    [a](T left, T right) noexcept { return m3::mix(left, right, a); });
}

/// @brief Clamp to a closed interval with bounds in either order.
template <c_Arithmetic T>
[[nodiscard]]
constexpr T clamp(T x, T bound0, T bound1) noexcept
{
  if (!detail::order_bounds(bound0, bound1))
    return std::numeric_limits<T>::quiet_NaN();
  return detail::clamp_ordered(x, bound0, bound1);
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> clamp(const Vec<L, T, Q> &x, T bound0, T bound1) noexcept
{
  if (!detail::order_bounds(bound0, bound1))
    return Vec<L, T, Q>{std::numeric_limits<T>::quiet_NaN()};
  return detail::apply_unary(
    x,
    [=](T value) noexcept { return detail::clamp_ordered(value, bound0, bound1); });
}

template <c_Arithmetic T>
[[nodiscard]]
constexpr T lerp(T x, T y, T a) noexcept
{
  return mix(x, y, a);
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> lerp(const Vec<L, T, Q> &x, const Vec<L, T, Q> &y, T a) noexcept
{
  return mix(x, y, a);
}

template <c_Arithmetic T>
[[nodiscard]]
constexpr T abs(T x) noexcept
{
  if constexpr (std::is_floating_point_v<T>)
  {
    if consteval
    {
      // Some standard libraries do not yet provide constexpr floating abs.
      return x == T{0} ? T{0} : x < T{0} ? -x : x;
    }
    else
    {
      return std::abs(x);
    }
  }
  else if constexpr (std::is_signed_v<T>)
  {
    if (x == std::numeric_limits<T>::lowest())
      return std::numeric_limits<T>::max();
    return x < T{0} ? -x : x;
  }
  else
  {
    return x;
  }
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> abs(const Vec<L, T, Q> &x) noexcept
{
  return detail::apply_unary(x, [](T value) noexcept { return m3::abs(value); });
}

template <c_Arithmetic T>
[[nodiscard]]
constexpr T sign(T x) noexcept
{
  if constexpr (std::is_floating_point_v<T>)
  {
    if (std::isnan(x))
      return x;
  }
  if (x > static_cast<T>(0))
    return static_cast<T>(1);
  if (x < static_cast<T>(0))
    return static_cast<T>(-1);
  return static_cast<T>(0);
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> sign(const Vec<L, T, Q> &x) noexcept
{
  return detail::apply_unary(x, [](T value) noexcept { return m3::sign(value); });
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T floor(T x) noexcept
{
  return std::floor(x);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> floor(const Vec<L, T, Q> &x) noexcept
{
  return detail::apply_unary(x, [](T value) noexcept { return m3::floor(value); });
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T ceil(T x) noexcept
{
  return std::ceil(x);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> ceil(const Vec<L, T, Q> &x) noexcept
{
  return detail::apply_unary(x, [](T value) noexcept { return m3::ceil(value); });
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T fract(T x) noexcept
{
  if (!std::isfinite(x))
    return std::numeric_limits<T>::quiet_NaN();
  return x - std::floor(x);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> fract(const Vec<L, T, Q> &x) noexcept
{
  return detail::apply_unary(x, [](T value) noexcept { return m3::fract(value); });
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T mod(T x, T y) noexcept
{
  if (!std::isfinite(x) || !std::isfinite(y) || y == T{0})
    return std::numeric_limits<T>::quiet_NaN();
  const auto reduce = [x, y]
  {
    // fmod reduces the arguments without needing a representable quotient.
    auto remainder = std::fmod(x, y);
    if (remainder != T{0} && ((remainder < T{0}) != (y < T{0})))
    {
      remainder += y;
    }
    return remainder;
  };
  const T divisor_magnitude = std::abs(y);
  const T limit = std::numeric_limits<T>::max();
  // Preflight the same overflow cases at compile time and at run time.
  if (divisor_magnitude < T{1} && std::abs(x) >= limit * divisor_magnitude)
  {
    return reduce();
  }
  const T quotient = std::floor(x / y);
  const T quotient_magnitude = std::abs(quotient);
  if (quotient_magnitude > T{1} && divisor_magnitude >= limit / quotient_magnitude)
  {
    return reduce();
  }
  return x - detail::rounded_product(y, quotient);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> mod(const Vec<L, T, Q> &x, const Vec<L, T, Q> &y) noexcept
{
  return detail::apply_binary(x, y, [](T a, T b) noexcept { return m3::mod(a, b); });
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> mod(const Vec<L, T, Q> &x, T y) noexcept
{
  return detail::apply_scalar_binary_right(x, y, [](T a, T b) noexcept { return m3::mod(a, b); });
}

template <c_Arithmetic T>
[[nodiscard]]
constexpr T min(T x, T y) noexcept
{
  // An unordered comparison selects y, so only x needs a NaN check.
  const T ordered = x < y ? x : y;
  if constexpr (std::is_floating_point_v<T>)
  {
    if (std::isnan(x) || (x == y && std::signbit(x)))
      return x;
  }
  return ordered;
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> min(const Vec<L, T, Q> &x, const Vec<L, T, Q> &y) noexcept
{
  return detail::apply_binary(x, y, [](T a, T b) noexcept { return m3::min(a, b); });
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> min(const Vec<L, T, Q> &x, T y) noexcept
{
  return detail::apply_scalar_binary_right(x, y, [](T a, T b) noexcept { return m3::min(a, b); });
}

template <c_Arithmetic T>
[[nodiscard]]
constexpr T max(T x, T y) noexcept
{
  const T ordered = x > y ? x : y;
  if constexpr (std::is_floating_point_v<T>)
  {
    if (std::isnan(x) || (x == y && !std::signbit(x)))
      return x;
  }
  return ordered;
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> max(const Vec<L, T, Q> &x, const Vec<L, T, Q> &y) noexcept
{
  return detail::apply_binary(x, y, [](T a, T b) noexcept { return m3::max(a, b); });
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> max(const Vec<L, T, Q> &x, T y) noexcept
{
  return detail::apply_scalar_binary_right(x, y, [](T a, T b) noexcept { return m3::max(a, b); });
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T step(T edge, T x) noexcept
{
  if (std::isnan(edge) || std::isnan(x))
    return std::numeric_limits<T>::quiet_NaN();
  return x < edge ? T{0} : T{1};
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> step(T edge, const Vec<L, T, Q> &x) noexcept
{
  return detail::apply_scalar_binary_left(
    edge,
    x,
    [](T threshold, T value) noexcept { return m3::step(threshold, value); });
}

/// @brief Transition from zero at start to one at end, in either direction.
/// @note Equal finite endpoints select step. Non-finite endpoints return NaN.
template <c_FloatingPoint T>
[[nodiscard]]
constexpr T smoothstep(T start, T end, T x) noexcept
{
  if (!std::isfinite(start) || !std::isfinite(end))
    return std::numeric_limits<T>::quiet_NaN();
  if (start == end)
    return m3::step(start, x);
  return detail::smoothstep_curve(start, end)(x);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> smoothstep(T start, T end, const Vec<L, T, Q> &x) noexcept
{
  if (!std::isfinite(start) || !std::isfinite(end))
    return Vec<L, T, Q>{std::numeric_limits<T>::quiet_NaN()};
  if (start == end)
    return m3::step(start, x);
  return detail::apply_unary(x, detail::smoothstep_curve(start, end));
}

} // namespace m3
