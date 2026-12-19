export module m3.math:quaternion;

import std;

import m3.matrix;
import m3.quaternion;
import m3.vector;
import :vector;

export namespace m3 {

enum class RotationError { zero_axis, zero_norm, non_finite_input };

}

namespace m3::detail {

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr std::expected<Vec<L, T, Q>, RotationError>
try_unit_components(const Vec<L, T, Q> &components,
                    RotationError zero_error) noexcept {
  T scale{};
  for (int i = 0; i < L; ++i) {
    const T component = components[i];
    if (!std::isfinite(component)) {
      return std::unexpected(RotationError::non_finite_input);
    }
    scale = std::max(scale, std::abs(component));
  }
  if (scale == T{0}) {
    return std::unexpected(zero_error);
  }

  // Divide by the scale itself so even a subnormal scale has a finite quotient.
  const auto scaled = components / scale;
  return scaled / std::sqrt(dot(scaled, scaled));
}

} // namespace m3::detail

export namespace m3 {

/// @brief Returns a unit quaternion or reports zero norm or non-finite input.
template <c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr std::expected<Quat<T, Q>, RotationError>
try_normalize(const Quat<T, Q> &q) noexcept {
  const Vec<4, T, Q> components{q.x(), q.y(), q.z(), q.w()};
  const auto unit =
      detail::try_unit_components(components, RotationError::zero_norm);
  if (!unit) {
    return std::unexpected(unit.error());
  }
  return Quat<T, Q>::from_xyzw(unit->x(), unit->y(), unit->z(), unit->w());
}

/// @brief Constructs a right-handed active rotation.
/// @param axis Finite nonzero axis, normalized internally.
/// @param radians Signed angle in radians.
/// @return A unit quaternion or a zero-axis or non-finite-input error.
template <c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr std::expected<Quat<T, Q>, RotationError>
try_quat_from_axis_angle(const Vec<3, T, Q> &axis, T radians) noexcept {
  if (!std::isfinite(radians)) {
    return std::unexpected(RotationError::non_finite_input);
  }
  const auto unit_axis =
      detail::try_unit_components(axis, RotationError::zero_axis);
  if (!unit_axis) {
    return std::unexpected(unit_axis.error());
  }

  const T half_angle = radians * T{0.5};
  const auto imaginary = *unit_axis * std::sin(half_angle);
  return Quat<T, Q>::from_xyzw(imaginary.x(), imaginary.y(), imaginary.z(),
                               std::cos(half_angle));
}

/// @brief Applies the active rotation to v. In a product the right factor acts
/// first.
/// @pre q is finite and has unit length up to rounding.
template <c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<3, T, Q> rotate(const Quat<T, Q> &q,
                              const Vec<3, T, Q> &v) noexcept {
  const Vec<3, T, Q> imaginary{q.x(), q.y(), q.z()};
  const auto perpendicular = cross(imaginary, v);
  const auto correction =
      perpendicular * q.w() + cross(imaginary, perpendicular);
  // Add the correction twice to allow cancellation before doubling it.
  return (v + correction) + correction;
}

template <c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Mat3<T, Q> to_mat3(const Quat<T, Q> &q) noexcept {
  const T xx = q.x() * q.x(), yy = q.y() * q.y(), zz = q.z() * q.z();
  const T xy = q.x() * q.y(), xz = q.x() * q.z(), yz = q.y() * q.z();
  const T wx = q.w() * q.x(), wy = q.w() * q.y(), wz = q.w() * q.z();

  const T columns[]{
      T{1} - T{2} * (yy + zz), T{2} * (xy + wz),        T{2} * (xz - wy),
      T{2} * (xy - wz),        T{1} - T{2} * (xx + zz), T{2} * (yz + wx),
      T{2} * (xz + wy),        T{2} * (yz - wx),        T{1} - T{2} * (xx + yy),
  };
  return Mat3<T, Q>{columns};
}

template <c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Mat4<T, Q> to_mat4(const Quat<T, Q> &q) noexcept {
  const auto rotation = to_mat3(q);
  Mat4<T, Q> result{T{1}};
  for (int c = 0; c < 3; ++c) {
    for (int r = 0; r < 3; ++r) {
      result(c, r) = rotation(c, r);
    }
  }
  return result;
}

} // namespace m3
