export module m3.quaternion;

import std;

export import m3.detail.qualifier;
export import m3.detail.concepts;
import m3.detail.alignment_traits;

export namespace m3 {

template <c_FloatingPoint T, Qualifier Q = Qualifier::aligned_none>
  requires c_Arithmetic<T>
class alignas(detail::AlignmentTraits<Q, T>::value) Quat {
public:
  using value_type = T;
  using qualifier_type = Qualifier;

  constexpr Quat() noexcept = default;

  // Raw coefficients. Use try_normalize before using them as a rotation.
  [[nodiscard]]
  static constexpr Quat from_xyzw(T x, T y, T z, T w) noexcept {
    return Quat{std::array<T, 4>{x, y, z, w}};
  }

  [[nodiscard]]
  constexpr std::array<T, 4> to_xyzw() const noexcept {
    return m_components;
  }

  [[nodiscard]]
  constexpr T x() const noexcept {
    return m_components[0];
  }

  [[nodiscard]]
  constexpr T y() const noexcept {
    return m_components[1];
  }

  [[nodiscard]]
  constexpr T z() const noexcept {
    return m_components[2];
  }

  [[nodiscard]]
  constexpr T w() const noexcept {
    return m_components[3];
  }

private:
  constexpr explicit Quat(std::array<T, 4> components) noexcept
      : m_components(components) {}

  std::array<T, 4> m_components{T{0}, T{0}, T{0}, T{1}};
};

using quat = Quat<float>;

// For rotations a * b applies b first, then a.
template <c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Quat<T, Q> operator*(const Quat<T, Q> &a,
                               const Quat<T, Q> &b) noexcept {
  const T x = a.w() * b.x() + a.x() * b.w() + a.y() * b.z() - a.z() * b.y();
  const T y = a.w() * b.y() + a.y() * b.w() + a.z() * b.x() - a.x() * b.z();
  const T z = a.w() * b.z() + a.z() * b.w() + a.x() * b.y() - a.y() * b.x();
  const T w = a.w() * b.w() - a.x() * b.x() - a.y() * b.y() - a.z() * b.z();
  return Quat<T, Q>::from_xyzw(x, y, z, w);
}

template <c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Quat<T, Q> conjugate(const Quat<T, Q> &q) noexcept {
  return Quat<T, Q>::from_xyzw(-q.x(), -q.y(), -q.z(), q.w());
}

} // namespace m3
