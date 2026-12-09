
export module m3.vector:operators;

import std;
export import m3.division;
import m3.detail;
import m3.vector.vec;

export namespace m3 {

// Output forms avoid materializing a returned vector and copying its padding.
// out may exactly alias either input; vector layout and default initialization
// are unchanged.
template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> &add_into(Vec<L, T, Q> &out, const Vec<L, T, Q> &a,
                                 const Vec<L, T, Q> &b) noexcept {
  return detail::apply_binary_into<detail::Add>(out, a, b);
}

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> &subtract_into(Vec<L, T, Q> &out, const Vec<L, T, Q> &a,
                                      const Vec<L, T, Q> &b) noexcept {
  return detail::apply_binary_into<detail::Sub>(out, a, b);
}

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> &multiply_into(Vec<L, T, Q> &out, const Vec<L, T, Q> &a,
                                      const Vec<L, T, Q> &b) noexcept {
  return detail::apply_binary_into<detail::Mul>(out, a, b);
}

template <int L, std::floating_point T, Qualifier Q>
constexpr Vec<L, T, Q> &divide_into(Vec<L, T, Q> &out, const Vec<L, T, Q> &a,
                                    const Vec<L, T, Q> &b) noexcept {
  return detail::apply_binary_into<detail::Div>(out, a, b);
}

template <int L, c_DivisionInteger T, Qualifier Q>
[[nodiscard]] constexpr std::expected<Vec<L, T, Q>, DivideError>
try_divide(const Vec<L, T, Q> &a, const Vec<L, T, Q> &b) noexcept {
  Vec<L, T, Q> result;
  for (std::size_t i = 0; i < L; ++i) {
    const T numerator = a[i], divisor = b[i];
    if (divisor == 0)
      return std::unexpected(DivideError{DivideReason::zero_divisor, i});
    if constexpr (std::is_signed_v<T>) {
      if (numerator == std::numeric_limits<T>::min() && divisor == T{-1})
        return std::unexpected(
            DivideError{DivideReason::quotient_out_of_range, i});
    }
    result[i] = static_cast<T>(numerator / divisor);
  }
  return result;
}

template <int L, c_DivisionInteger T, Qualifier Q>
[[nodiscard]] constexpr std::expected<Vec<L, T, Q>, DivideError>
try_divide(const Vec<L, T, Q> &a, T divisor) noexcept {
  return try_divide(a, Vec<L, T, Q>{divisor});
}

template <int L, c_DivisionInteger T, Qualifier Q>
[[nodiscard]] constexpr std::expected<void, DivideError>
try_divide_into(Vec<L, T, Q> &out, const Vec<L, T, Q> &a,
                const Vec<L, T, Q> &b) noexcept {
  const auto quotient = try_divide(a, b);
  if (!quotient)
    return std::unexpected(quotient.error());
  out = *quotient;
  return {};
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]] constexpr Vec<L, T, Q> operator+(const Vec<L, T, Q> &a,
                                               const Vec<L, T, Q> &b) noexcept {
  return detail::apply_binary<detail::Add>(a, b);
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]] constexpr Vec<L, T, Q> operator-(const Vec<L, T, Q> &a,
                                               const Vec<L, T, Q> &b) noexcept {
  return detail::apply_binary<detail::Sub>(a, b);
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]] constexpr Vec<L, T, Q> operator*(const Vec<L, T, Q> &a,
                                               const Vec<L, T, Q> &b) noexcept {
  return detail::apply_binary<detail::Mul>(a, b);
}

template <int L, std::floating_point T, Qualifier Q>
[[nodiscard]] constexpr Vec<L, T, Q> operator/(const Vec<L, T, Q> &a,
                                               const Vec<L, T, Q> &b) noexcept {
  return detail::apply_binary<detail::Div>(a, b);
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]] constexpr Vec<L, T, Q> operator-(const Vec<L, T, Q> &a) noexcept {
  return detail::apply_unary<detail::Neg>(a);
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]] constexpr Vec<L, T, Q> operator*(const Vec<L, T, Q> &a,
                                               T scalar) noexcept {
  return detail::apply_scalar_binary_right<detail::Mul>(a, scalar);
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]] constexpr Vec<L, T, Q> operator*(T scalar,
                                               const Vec<L, T, Q> &a) noexcept {
  return detail::apply_scalar_binary_left<detail::Mul>(scalar, a);
}

template <int L, std::floating_point T, Qualifier Q>
[[nodiscard]] constexpr Vec<L, T, Q> operator/(const Vec<L, T, Q> &a,
                                               T scalar) noexcept {
  return detail::apply_scalar_binary_right<detail::Div>(a, scalar);
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]] constexpr Vec<L, T, Q> operator+(const Vec<L, T, Q> &a,
                                               T scalar) noexcept {
  return detail::apply_scalar_binary_right<detail::Add>(a, scalar);
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]] constexpr Vec<L, T, Q> operator+(T scalar,
                                               const Vec<L, T, Q> &a) noexcept {
  return detail::apply_scalar_binary_left<detail::Add>(scalar, a);
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]] constexpr Vec<L, T, Q> operator-(const Vec<L, T, Q> &a,
                                               T scalar) noexcept {
  return detail::apply_scalar_binary_right<detail::Sub>(a, scalar);
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]] constexpr Vec<L, T, Q> operator-(T scalar,
                                               const Vec<L, T, Q> &a) noexcept {
  return detail::apply_scalar_binary_left<detail::Sub>(scalar, a);
}

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> &operator+=(Vec<L, T, Q> &a,
                                   const Vec<L, T, Q> &b) noexcept {
  return add_into(a, a, b);
}

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> &operator-=(Vec<L, T, Q> &a,
                                   const Vec<L, T, Q> &b) noexcept {
  return subtract_into(a, a, b);
}

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> &operator*=(Vec<L, T, Q> &a,
                                   const Vec<L, T, Q> &b) noexcept {
  return multiply_into(a, a, b);
}

template <int L, std::floating_point T, Qualifier Q>
constexpr Vec<L, T, Q> &operator/=(Vec<L, T, Q> &a,
                                   const Vec<L, T, Q> &b) noexcept {
  return divide_into(a, a, b);
}

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> &operator*=(Vec<L, T, Q> &a, T scalar) noexcept {
  return detail::apply_scalar_binary_right_into<detail::Mul>(a, a, scalar);
}

template <int L, std::floating_point T, Qualifier Q>
constexpr Vec<L, T, Q> &operator/=(Vec<L, T, Q> &a, T scalar) noexcept {
  return detail::apply_scalar_binary_right_into<detail::Div>(a, a, scalar);
}

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> &operator+=(Vec<L, T, Q> &a, T scalar) noexcept {
  return detail::apply_scalar_binary_right_into<detail::Add>(a, a, scalar);
}

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> &operator-=(Vec<L, T, Q> &a, T scalar) noexcept {
  return detail::apply_scalar_binary_right_into<detail::Sub>(a, a, scalar);
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]] constexpr bool operator==(const Vec<L, T, Q> &a,
                                        const Vec<L, T, Q> &b) noexcept {
  if constexpr (L == 1) {
    return a[0] == b[0];
  } else if constexpr (L == 2) {
    return a[0] == b[0] && a[1] == b[1];
  } else if constexpr (L == 3) {
    return a[0] == b[0] && a[1] == b[1] && a[2] == b[2];
  } else if constexpr (L == 4) {
    return a[0] == b[0] && a[1] == b[1] && a[2] == b[2] && a[3] == b[3];
  } else {
    for (int i = 0; i < L; ++i) {
      if (a[i] != b[i])
        return false;
    }
    return true;
  }
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]] constexpr bool operator!=(const Vec<L, T, Q> &a,
                                        const Vec<L, T, Q> &b) noexcept {
  return !(a == b);
}

} // namespace m3
