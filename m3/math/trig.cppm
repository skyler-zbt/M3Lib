export module m3.math:trig;

import std;

import m3.detail;
import m3.vector;

namespace m3::detail {

struct Sin {
  template <typename T>
  constexpr T operator()(T x) const noexcept {
    return std::sin(x);
  }
};

struct Cos {
  template <typename T>
  constexpr T operator()(T x) const noexcept {
    return std::cos(x);
  }
};

struct Tan {
  template <typename T>
  constexpr T operator()(T x) const noexcept {
    return std::tan(x);
  }
};

struct Asin {
  template <typename T>
  constexpr T operator()(T x) const noexcept {
    return std::asin(x);
  }
};

struct Acos {
  template <typename T>
  constexpr T operator()(T x) const noexcept {
    return std::acos(x);
  }
};

struct Atan {
  template <typename T>
  constexpr T operator()(T x) const noexcept {
    return std::atan(x);
  }
};

struct Atan2 {
  template <typename T>
  constexpr T operator()(T y, T x) const noexcept {
    return std::atan2(y, x);
  }
};

/// @brief Preserve long double precision even on standard libraries that
/// initialize their variable template from an unsuffixed double literal.
inline constexpr long double angle_pi =
    3.1415926535897932384626433832795028841971693993751L;

struct Radians {
  template <typename T>
  constexpr T operator()(T degrees) const noexcept {
    return degrees * (static_cast<T>(angle_pi) / static_cast<T>(180));
  }
};

struct Degrees {
  template <typename T>
  constexpr T operator()(T radians) const noexcept {
    return radians * (static_cast<T>(180) / static_cast<T>(angle_pi));
  }
};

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
  return detail::apply_unary<detail::Sin, Vec<L, T, Q>>(v);
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T cos(T x) noexcept {
  return std::cos(x);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> cos(const Vec<L, T, Q> &v) noexcept {
  return detail::apply_unary<detail::Cos, Vec<L, T, Q>>(v);
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T tan(T x) noexcept {
  return std::tan(x);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> tan(const Vec<L, T, Q> &v) noexcept {
  return detail::apply_unary<detail::Tan, Vec<L, T, Q>>(v);
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T asin(T x) noexcept {
  return std::asin(x);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> asin(const Vec<L, T, Q> &v) noexcept {
  return detail::apply_unary<detail::Asin, Vec<L, T, Q>>(v);
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T acos(T x) noexcept {
  return std::acos(x);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> acos(const Vec<L, T, Q> &v) noexcept {
  return detail::apply_unary<detail::Acos, Vec<L, T, Q>>(v);
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T atan(T x) noexcept {
  return std::atan(x);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> atan(const Vec<L, T, Q> &v) noexcept {
  return detail::apply_unary<detail::Atan, Vec<L, T, Q>>(v);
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
  return detail::apply_binary<detail::Atan2, Vec<L, T, Q>>(y, x);
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T radians(T degrees) noexcept {
  return detail::Radians{}(degrees);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> radians(const Vec<L, T, Q> &v) noexcept {
  return detail::apply_unary<detail::Radians, Vec<L, T, Q>>(v);
}

template <c_FloatingPoint T>
[[nodiscard]]
constexpr T degrees(T radians) noexcept {
  return detail::Degrees{}(radians);
}

template <int L, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> degrees(const Vec<L, T, Q> &v) noexcept {
  return detail::apply_unary<detail::Degrees, Vec<L, T, Q>>(v);
}

} // namespace m3
