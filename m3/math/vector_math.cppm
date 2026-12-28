export module m3.math:vector;

import std;

import m3.detail;
import m3.vector;
import :common;

export namespace m3
{

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr T dot(const Vec<L, T, Q> &a, const Vec<L, T, Q> &b) noexcept
{
  if constexpr (std::is_integral_v<T>)
  {
    // Unsigned multiply-add computes the low bits of the exact sum. When
    // that sum fits T, converting back reproduces it even after cancellation.
    decltype(detail::arithmetic_operand(T{})) sum{};
    for (int i = 0; i < L; ++i)
    {
      sum += detail::arithmetic_operand(a[i]) * detail::arithmetic_operand(b[i]);
    }
    return static_cast<T>(sum);
  }
  else if constexpr (L == 1)
  {
    return a[0] * b[0];
  }
  else if constexpr (L == 2)
  {
    return a[0] * b[0] + a[1] * b[1];
  }
  else if constexpr (L == 3)
  {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
  }
  else
  {
    static_assert(L == 4);
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
  }
}

template <c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<3, T, Q> cross(const Vec<3, T, Q> &a, const Vec<3, T, Q> &b) noexcept
{
  const auto component = [&](int i, int j) -> T
  {
    if constexpr (std::is_floating_point_v<T>)
    {
      // Compare the rounded products before subtraction. A fused subtraction
      // alone can leave a spurious normal for exactly parallel inputs.
      const T first = a[i] * b[j];
      const T second = a[j] * b[i];
      return first == second ? T{0} : first - second;
    }
    return static_cast<T>(
      detail::arithmetic_operand(a[i]) * detail::arithmetic_operand(b[j]) -
      detail::arithmetic_operand(a[j]) * detail::arithmetic_operand(b[i]));
  };
  return Vec<3, T, Q>{component(1, 2), component(2, 0), component(0, 1)};
}

} // namespace m3

namespace m3::detail
{

/// @brief Checks whether the norm can use an unscaled sum of squares.
/// @param v Input vector.
/// @param[out] sum The normal sum of squares on success.
/// @return False when scaling is needed or overflow is possible.
template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr bool try_squared_length(const Vec<L, T, Q> &v, T &sum) noexcept
{
  if consteval
  {
    // Match dot's accumulation order. Include equality in the guards because
    // the division and subtraction used to compute the bounds can round up.
    constexpr T limit = std::numeric_limits<T>::max();
    sum = T{};
    for (int i = 0; i < L; ++i)
    {
      if (!std::isfinite(v[i]))
        return false;
      const T x = m3::abs(v[i]);
      if (x > T{1} && x >= limit / x)
        return false;
      const T square = x * x;
      if (square >= limit - sum)
        return false;
      sum += square;
    }
    return sum >= std::numeric_limits<T>::min();
  }
  else
  {
    sum = dot(v, v);
    return std::isnormal(sum);
  }
}

/// @brief Evaluate a norm near the upper limit without rounding the scale.
template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr T upper_length(const Vec<L, T, Q> &v) noexcept
{
  // For IEEE binary formats max * min = 4 - 2 * epsilon. Scaling by a
  // normal power of two avoids rounding the significant components.
  constexpr T scale = std::numeric_limits<T>::min();
  T root;
  if constexpr (std::same_as<T, float>)
  {
    double sum{};
    for (int i = 0; i < L; ++i)
    {
      const double x = static_cast<double>(v[i]) * scale;
      sum += x * x;
    }
    root = static_cast<T>(std::sqrt(sum));
  }
  else
  {
    const auto scaled = v * scale;
    const T estimate = dot(scaled, scaled);
    constexpr T eps = std::numeric_limits<T>::epsilon();
    // For up to four squares near 16, rounding the products and additions
    // can cost about 32 eps. Refine within four such error bounds.
    if (std::abs(estimate - T{16}) > T{128} * eps)
      return estimate > T{16} ? std::numeric_limits<T>::infinity() : std::sqrt(estimate) / scale;

    // A wider type is not always available. Split each significand to
    // recover the rounding error of a square even in constant expressions.
    const auto square_error = [](T x, T square)
    {
      constexpr int bits = (std::numeric_limits<T>::digits + 1) / 2;
      constexpr T split = static_cast<T>(std::uintmax_t{1} << bits) + T{1};
      const T expanded = rounded_product(split, x);
      const T hi = expanded - (expanded - x), lo = x - hi;
      return ((hi * hi - square) + T{2} * hi * lo) + lo * lo;
    };
    T sum{}, correction{};
    for (int i = 0; i < L; ++i)
    {
      const T x = scaled[i];
      const T square = rounded_product(x, x);
      const T next = sum + square;
      correction += sum >= square ? (sum - next) + square : (square - next) + sum;
      correction += square_error(x, square);
      sum = next;
    }
    // Apply one Newton step using the accumulated low-order terms.
    root = std::sqrt(sum);
    const T square = rounded_product(root, root);
    const T residual = (sum - square) + (correction - square_error(root, square));
    root += residual / (T{2} * root);
  }
  return root >= T{4} ? std::numeric_limits<T>::infinity() : root / scale;
}

/// @brief Computes a norm when the sum of squares may underflow or overflow.
template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr T scaled_length(const Vec<L, T, Q> &v) noexcept
{
  T scale{};
  for (int i = 0; i < L; ++i)
  {
    if (!std::isfinite(v[i]))
    {
      T result{};
      for (int j = 0; j < L; ++j)
      {
        result = std::hypot(result, v[j]);
      }
      return result;
    }
    scale = std::max(scale, std::abs(v[i]));
  }
  if (L == 1 || scale == T{0})
    return scale;
  // The scaled norm is at most sqrt(L) <= 2.
  if (scale >= std::numeric_limits<T>::max() / T{2})
    return upper_length(v);
  const auto scaled = apply_scalar_binary_right(v, scale, std::divides<>{});
  return scale * std::sqrt(dot(scaled, scaled));
}

} // namespace m3::detail

export namespace m3
{

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr auto length(const Vec<L, T, Q> &v) noexcept -> decltype(std::sqrt(dot(v, v)))
{
  if constexpr (std::is_integral_v<T>)
  {
    // The result is floating point: widen before multiplying integral
    // components.
    using result_type = decltype(std::sqrt(T{}));
    result_type squared_length{};
    for (int i = 0; i < L; ++i)
    {
      const auto component = static_cast<result_type>(v[i]);
      squared_length += component * component;
    }
    return std::sqrt(squared_length);
  }
  else
  {
    T squared_length;
    if (detail::try_squared_length(v, squared_length))
      return std::sqrt(squared_length);
    return detail::scaled_length(v);
  }
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr auto distance(const Vec<L, T, Q> &a, const Vec<L, T, Q> &b) noexcept
  -> decltype(length(a - b))
{
  if constexpr (std::is_integral_v<T>)
  {
    using result_type = decltype(length(a));
    Vec<L, result_type, Q> difference;
    for (int i = 0; i < L; ++i)
    {
      if constexpr (std::is_same_v<T, bool>)
      {
        difference[i] = a[i] != b[i] ? result_type{1} : result_type{0};
      }
      else
      {
        // Unsigned magnitudes hold even the full signed min-to-max span.
        // Subtract before floating conversion so adjacent 64-bit values stay
        // distinct.
        using unsigned_type = std::make_unsigned_t<T>;
        const auto first = static_cast<unsigned_type>(a[i]);
        const auto second = static_cast<unsigned_type>(b[i]);
        const auto magnitude = a[i] >= b[i] ? static_cast<unsigned_type>(first - second)
                                            : static_cast<unsigned_type>(second - first);
        difference[i] = static_cast<result_type>(magnitude);
      }
    }
    return length(difference);
  }
  else
  {
    return length(a - b);
  }
}

/// @brief Return a normalized copy, or zero for the zero vector.
/// @return If any component is non-finite, all output components are NaN.
template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard("Use the returned vector. normalize does not modify its input.")]]
constexpr Vec<L, T, Q> normalize(const Vec<L, T, Q> &v) noexcept
{
  T squared_length;
  if (detail::try_squared_length(v, squared_length))
  {
    // A normal sum of squares already guarantees a finite, positive divisor.
    return detail::apply_scalar_binary_right(v, std::sqrt(squared_length), std::divides<>{});
  }
  T scale{};
  for (int i = 0; i < L; ++i)
  {
    if (!std::isfinite(v[i]))
    {
      return Vec<L, T, Q>{std::numeric_limits<T>::quiet_NaN()};
    }
    scale = std::max(scale, m3::abs(v[i]));
  }
  if (scale == T{0})
  {
    return Vec<L, T, Q>{T{0}};
  }
  // The positive scale makes at least one component exactly +1 or -1.
  const auto scaled = detail::apply_scalar_binary_right(v, scale, std::divides<>{});
  return detail::apply_scalar_binary_right(
    scaled,
    std::sqrt(dot(scaled, scaled)),
    std::divides<>{});
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> reflect(const Vec<L, T, Q> &I, const Vec<L, T, Q> &N) noexcept
{
  if constexpr (std::is_integral_v<T>)
  {
    const auto factor =
      detail::arithmetic_operand(static_cast<T>(2)) * detail::arithmetic_operand(dot(N, I));
    Vec<L, T, Q> result;
    for (int i = 0; i < L; ++i)
    {
      result[i] = static_cast<T>(
        detail::arithmetic_operand(I[i]) - detail::arithmetic_operand(N[i]) * factor);
    }
    return result;
  }
  else
  {
    // Subtract twice so cancellation can precede an overflowing doubling.
    const auto projection = N * dot(N, I);
    return (I - projection) - projection;
  }
}

/// @brief Computes the transmitted direction at an interface.
/// @param I Unit incident direction.
/// @param N Unit normal pointing into the incident medium.
/// @param eta Positive ratio of incident to transmitted refractive index.
/// @return The zero vector for total internal reflection. Normal incidence
/// preserves I even when the rounded dot product differs from -1.
/// @note If rounding removes the sine term, the tangential components
/// determine whether the incident direction can be transmitted.
template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> refract(const Vec<L, T, Q> &I, const Vec<L, T, Q> &N, T eta) noexcept
{
  if (I == -N)
  {
    return I;
  }
  if (eta == T{1})
  {
    return dot(N, I) <= T{0} ? I : reflect(I, N);
  }
  if constexpr (std::same_as<T, float>)
  {
    // For eta < 1, k is a sum of nonnegative terms. Otherwise the error
    // in sqrt(k) is amplified by about eta^2 / sqrt(k). Recompute in
    // double near the critical angle. At eta >= 4 the guard reaches 1.
    if (eta < 4.f)
    {
      const float z = eta * dot(N, I);
      const float k = (1.f - eta) * (1.f + eta) + z * z;
      const float guard = eta * eta / 16.f;
      if (eta < 1.f || std::abs(k) > guard * guard)
      {
        if (k < 0.f)
          return {};
        return eta * I - (z + std::sqrt(k)) * N;
      }
    }
  }
  using W = std::conditional_t<std::is_same_v<T, float>, double, T>;
  W d{};
  for (int i = 0; i < L; ++i)
  {
    d += static_cast<W>(N[i]) * static_cast<W>(I[i]);
  }
  const W ratio = eta;
  const auto tangent = [&](int i) { return ratio * (static_cast<W>(I[i]) - d * N[i]); };
  const W sine_squared = (W{1} - d) * (W{1} + d);
  W k = W{1};
  if (sine_squared <= W{0})
  {
    for (int i = 0; i < L; ++i)
    {
      const W t = tangent(i);
      if (std::abs(t) > W{1})
      {
        return Vec<L, T, Q>{};
      }
      k -= detail::rounded_product(t, t);
    }
  }
  else
  {
    k -= detail::rounded_product(ratio, ratio * sine_squared);
  }
  if (k < W{0})
  {
    return Vec<L, T, Q>{};
  }
  const W normal = std::sqrt(k);
  Vec<L, T, Q> result;
  for (int i = 0; i < L; ++i)
  {
    result[i] = static_cast<T>(tangent(i) - normal * N[i]);
  }
  return result;
}

} // namespace m3
