export module m3.vector:operators;

import std;

export import m3.division;
import m3.detail;
import m3.vector.vec;

export namespace m3 {

/// @brief Writes each component sum into out. Either input may alias out.
/// @return A reference to out.
template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> &add_into(Vec<L, T, Q> &out, const Vec<L, T, Q> &a,
                                 const Vec<L, T, Q> &b) noexcept {
  return detail::apply_binary_into(out, a, b, detail::Add{});
}

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> &subtract_into(Vec<L, T, Q> &out, const Vec<L, T, Q> &a,
                                      const Vec<L, T, Q> &b) noexcept {
  return detail::apply_binary_into(out, a, b, detail::Sub{});
}

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> &multiply_into(Vec<L, T, Q> &out, const Vec<L, T, Q> &a,
                                      const Vec<L, T, Q> &b) noexcept {
  return detail::apply_binary_into(out, a, b, detail::Mul{});
}

template <int L, std::floating_point T, Qualifier Q>
constexpr Vec<L, T, Q> &divide_into(Vec<L, T, Q> &out, const Vec<L, T, Q> &a,
                                    const Vec<L, T, Q> &b) noexcept {
  return detail::apply_binary_into(out, a, b, detail::Div{});
}

/// @return Component quotients or the first failure in increasing index order.
template <int L, c_DivisionInteger T, Qualifier Q>
[[nodiscard]]
constexpr std::expected<Vec<L, T, Q>, DivideError>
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
[[nodiscard]]
constexpr std::expected<Vec<L, T, Q>, DivideError>
try_divide(const Vec<L, T, Q> &a, T divisor) noexcept {
  return try_divide(a, Vec<L, T, Q>{divisor});
}

/// @brief Writes all quotients on success. Either input may alias out.
/// @return The first division error on failure, leaving out unchanged.
template <int L, c_DivisionInteger T, Qualifier Q>
[[nodiscard("Check the result. On failure the output is unchanged.")]]
constexpr std::expected<void, DivideError>
try_divide_into(Vec<L, T, Q> &out, const Vec<L, T, Q> &a,
                const Vec<L, T, Q> &b) noexcept {
  const auto quotient = try_divide(a, b);
  if (!quotient)
    return std::unexpected(quotient.error());
  out = *quotient;
  return {};
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> operator+(const Vec<L, T, Q> &a,
                                 const Vec<L, T, Q> &b) noexcept {
  return detail::apply_binary(a, b, detail::Add{});
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> operator-(const Vec<L, T, Q> &a,
                                 const Vec<L, T, Q> &b) noexcept {
  return detail::apply_binary(a, b, detail::Sub{});
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> operator*(const Vec<L, T, Q> &a,
                                 const Vec<L, T, Q> &b) noexcept {
  return detail::apply_binary(a, b, detail::Mul{});
}

template <int L, std::floating_point T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> operator/(const Vec<L, T, Q> &a,
                                 const Vec<L, T, Q> &b) noexcept {
  return detail::apply_binary(a, b, detail::Div{});
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> operator-(const Vec<L, T, Q> &a) noexcept {
  return detail::apply_unary(a, detail::Neg{});
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> operator*(const Vec<L, T, Q> &a, T scalar) noexcept {
  return detail::apply_scalar_binary_right(a, scalar, detail::Mul{});
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> operator*(T scalar, const Vec<L, T, Q> &a) noexcept {
  return detail::apply_scalar_binary_left(scalar, a, detail::Mul{});
}

template <int L, std::floating_point T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> operator/(const Vec<L, T, Q> &a, T scalar) noexcept {
  return detail::apply_scalar_binary_right(a, scalar, detail::Div{});
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> operator+(const Vec<L, T, Q> &a, T scalar) noexcept {
  return detail::apply_scalar_binary_right(a, scalar, detail::Add{});
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> operator+(T scalar, const Vec<L, T, Q> &a) noexcept {
  return detail::apply_scalar_binary_left(scalar, a, detail::Add{});
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> operator-(const Vec<L, T, Q> &a, T scalar) noexcept {
  return detail::apply_scalar_binary_right(a, scalar, detail::Sub{});
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr Vec<L, T, Q> operator-(T scalar, const Vec<L, T, Q> &a) noexcept {
  return detail::apply_scalar_binary_left(scalar, a, detail::Sub{});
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
  return detail::apply_scalar_binary_right_into(a, a, scalar, detail::Mul{});
}

template <int L, std::floating_point T, Qualifier Q>
constexpr Vec<L, T, Q> &operator/=(Vec<L, T, Q> &a, T scalar) noexcept {
  return detail::apply_scalar_binary_right_into(a, a, scalar, detail::Div{});
}

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> &operator+=(Vec<L, T, Q> &a, T scalar) noexcept {
  return detail::apply_scalar_binary_right_into(a, a, scalar, detail::Add{});
}

template <int L, c_Arithmetic T, Qualifier Q>
constexpr Vec<L, T, Q> &operator-=(Vec<L, T, Q> &a, T scalar) noexcept {
  return detail::apply_scalar_binary_right_into(a, a, scalar, detail::Sub{});
}

template <int L, c_Arithmetic T, Qualifier Q>
[[nodiscard]]
constexpr bool operator==(const Vec<L, T, Q> &a,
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
[[nodiscard]]
constexpr bool operator!=(const Vec<L, T, Q> &a,
                          const Vec<L, T, Q> &b) noexcept {
  return !(a == b);
}

} // namespace m3
