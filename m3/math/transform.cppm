export module m3.math:transform;

import std;

import m3.detail.qualifier;
import m3.detail.concepts;
import m3.matrix;
import m3.vector;

namespace m3::detail {

/// @brief Recompute an overflowing homogeneous product outside the common path.
template <typename W, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<3, T, Q> recover_point(const Mat<4, 4, T, Q> &m,
                                     const Vec<4, T, Q> &homogeneous,
                                     const Vec<4, T, Q> &result) noexcept {
  std::array<W, 4> wide{};
  for (std::size_t r = 0; r < 4; ++r) {
    for (std::size_t c = 0; c < 4; ++c) {
      wide[r] += static_cast<W>(m(c, r)) * homogeneous[c];
    }
  }
  if (wide[3] != W{0} && std::isfinite(wide[3])) {
    const W x = wide[0] / wide[3], y = wide[1] / wide[3], z = wide[2] / wide[3];
    constexpr W limit = std::numeric_limits<T>::max();
    if (std::abs(x) <= limit && std::abs(y) <= limit && std::abs(z) <= limit) {
      return Vec<3, T, Q>{static_cast<T>(x), static_cast<T>(y),
                          static_cast<T>(z)};
    }
  }
  return Vec<3, T, Q>{result.x() / result.w(), result.y() / result.w(),
                      result.z() / result.w()};
}

} // namespace m3::detail

export namespace m3 {

/// @brief Transforms the homogeneous point (p, 1).
/// @param m Matrix applied to the column vector.
/// @param p Input point.
/// @return The transformed xyz divided by w, or the unscaled xyz for zero w.
/// @note A wider floating type, when available, can recover a finite quotient
/// after overflow at run time. This does not detect every range error.
template <c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<3, T, Q> transform_point(const Mat<4, 4, T, Q> &m,
                                       const Vec<3, T, Q> &p) noexcept {
  Vec<4, T, Q> homogeneous{p.x(), p.y(), p.z(), static_cast<T>(1)};
  Vec<4, T, Q> result = m * homogeneous;

  if (result.w() == static_cast<T>(0)) {
    return Vec<3, T, Q>{result.x(), result.y(), result.z()};
  }
  using W = std::conditional_t<std::is_same_v<T, float>, double, long double>;
  if constexpr (std::numeric_limits<W>::max_exponent >
                2 * std::numeric_limits<T>::max_exponent + 2) {
    if (!std::isfinite(result.x()) || !std::isfinite(result.y()) ||
        !std::isfinite(result.z()) || !std::isfinite(result.w())) {
      return detail::recover_point<W>(m, homogeneous, result);
    }
  }
  return Vec<3, T, Q>{result.x() / result.w(), result.y() / result.w(),
                      result.z() / result.w()};
}

/// @brief Applies the matrix to (d, 0) and returns xyz without division.
/// @note Translation has no effect. Scaling can change the length.
template <c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<3, T, Q> transform_direction(const Mat<4, 4, T, Q> &m,
                                           const Vec<3, T, Q> &d) noexcept {
  Vec<4, T, Q> homogeneous{d.x(), d.y(), d.z(), static_cast<T>(0)};
  Vec<4, T, Q> result = m * homogeneous;
  return Vec<3, T, Q>{result.x(), result.y(), result.z()};
}

} // namespace m3
