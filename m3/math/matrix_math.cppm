export module m3.math:matrix;

import std;
import m3.detail;
import m3.matrix;

export namespace m3 {
enum class InverseError { non_finite_input, zero_pivot, out_of_range };
}

namespace m3::detail {

// Some supported C++23 libraries still lack constexpr floating std::abs.
template <typename T> constexpr T inverse_magnitude(T value) noexcept {
  if consteval {
    return value < T{0} ? -value : value;
  } else {
    return std::abs(value);
  }
}

template <typename T> constexpr bool inverse_finite(T value) noexcept {
  if consteval {
    return value >= std::numeric_limits<T>::lowest() &&
           value <= std::numeric_limits<T>::max();
  } else {
    return std::isfinite(value);
  }
}

// Runtime IEEE arithmetic can be checked after the operation. Overflowing
// floating expressions cannot be evaluated in a core constant expression.
template <typename T> constexpr bool product_overflows(T a, T b) noexcept {
  a = inverse_magnitude(a);
  if (a <= T{1}) {
    return false;
  }
  b = inverse_magnitude(b);
  constexpr T limit = std::numeric_limits<T>::max();
  const T threshold = limit / a;
  // The threshold itself is rounded. Evaluate at half scale on equality.
  return b > threshold || (b == threshold && (a * T{0.5}) * b > limit * T{0.5});
}

template <typename T>
constexpr bool difference_overflows(T value, T product) noexcept {
  if ((value < T{0} && product > T{0}) || (value > T{0} && product < T{0})) {
    // Opposite signs add magnitudes. At half scale that sum is always finite.
    return inverse_magnitude(value) * T{0.5} +
               inverse_magnitude(product) * T{0.5} >
           std::numeric_limits<T>::max() * T{0.5};
  }
  return false;
}

template <bool Scaled, int N, c_FloatingPoint T, Qualifier Q>
constexpr std::expected<Mat<N, N, T, Q>, InverseError> inverse_attempt(
    const Mat<N, N, T, Q> &matrix,
    const std::array<T, static_cast<std::size_t>(N)> &column_scales) noexcept {
  constexpr std::size_t size = static_cast<std::size_t>(N);
  constexpr T limit = std::numeric_limits<T>::max();
  std::array<std::array<T, 2 * size>, size> augmented{};

  for (std::size_t row = 0; row < size; ++row) {
    for (std::size_t column = 0; column < size; ++column) {
      T value = matrix(column, row);
      if constexpr (Scaled) {
        const T scale = column_scales[column];
        const T scaled = value * scale;
        // Power-of-two scaling must preserve even subnormal input coefficients.
        if (scaled / scale != value) {
          return std::unexpected(InverseError::out_of_range);
        }
        value = scaled;
      } else if (!inverse_finite(value)) [[unlikely]] {
        return std::unexpected(InverseError::non_finite_input);
      }
      augmented[row][column] = value;
    }
    augmented[row][size + row] = T{1};
  }

  for (std::size_t column = 0; column < size; ++column) {
    std::size_t pivot_row = column;
    T pivot_magnitude = inverse_magnitude(augmented[column][column]);
    for (std::size_t row = column + 1; row < size; ++row) {
      const T magnitude = inverse_magnitude(augmented[row][column]);
      if (magnitude > pivot_magnitude) {
        pivot_magnitude = magnitude;
        pivot_row = row;
      }
    }
    if (pivot_magnitude == T{0}) [[unlikely]] {
      return std::unexpected(InverseError::zero_pivot);
    }
    if (pivot_row != column) {
      std::swap(augmented[column], augmented[pivot_row]);
    }

    const T pivot = augmented[column][column];
    for (std::size_t entry = column + 1; entry < 2 * size; ++entry) {
      T &value = augmented[column][entry];
      if consteval {
        if (pivot_magnitude < T{1} &&
            inverse_magnitude(value) > limit * pivot_magnitude) {
          return std::unexpected(InverseError::out_of_range);
        }
      }
      const T divided = value / pivot;
      if (!inverse_finite(divided) || (divided == T{0} && value != T{0}))
          [[unlikely]] {
        return std::unexpected(InverseError::out_of_range);
      }
      value = divided;
    }
    augmented[column][column] = T{1};

    for (std::size_t row = 0; row < size; ++row) {
      if (row == column) {
        continue;
      }
      const T factor = augmented[row][column];
      augmented[row][column] = T{0};
      if (factor == T{0}) {
        continue;
      }
      for (std::size_t entry = column + 1; entry < 2 * size; ++entry) {
        const T coefficient = augmented[column][entry];
        if consteval {
          if (product_overflows(factor, coefficient)) {
            return std::unexpected(InverseError::out_of_range);
          }
        }
        const T product = factor * coefficient;
        if (product == T{0} && coefficient != T{0}) [[unlikely]] {
          return std::unexpected(InverseError::out_of_range);
        }
        T &value = augmented[row][entry];
        if consteval {
          if (difference_overflows(value, product)) {
            return std::unexpected(InverseError::out_of_range);
          }
        }
        value -= product;
        if (!inverse_finite(value)) [[unlikely]] {
          return std::unexpected(InverseError::out_of_range);
        }
      }
    }
  }

  Mat<N, N, T, Q> result;
  for (std::size_t row = 0; row < size; ++row) {
    for (std::size_t column = 0; column < size; ++column) {
      T value = augmented[row][size + column];
      if constexpr (Scaled) {
        // B = A * D, hence inverse(A) = D * inverse(B): scale result rows.
        const T scale = column_scales[row];
        if consteval {
          if (product_overflows(scale, value)) {
            return std::unexpected(InverseError::out_of_range);
          }
        }
        const T restored = value * scale;
        if (!inverse_finite(restored) || (value != T{0} && restored == T{0})) {
          return std::unexpected(InverseError::out_of_range);
        }
        value = restored;
      }
      result(column, row) = value;
    }
  }
  return result;
}

} // namespace m3::detail

export namespace m3 {

template <int N, c_FloatingPoint T, Qualifier Q>
[[nodiscard]] constexpr std::expected<Mat<N, N, T, Q>, InverseError>
try_inverse(const Mat<N, N, T, Q> &matrix) noexcept {
  auto result = detail::inverse_attempt<false>(matrix, {});
  if (result || result.error() != InverseError::out_of_range) [[likely]] {
    return result;
  }

  // Equilibrate each column separately so a small column survives a large
  // pivot in another column. Power-of-two factors preserve input precision.
  std::array<T, static_cast<std::size_t>(N)> scales;
  bool changed = false;
  for (int c = 0; c < N; ++c) {
    T largest{};
    for (int r = 0; r < N; ++r) {
      largest = std::max(largest, detail::inverse_magnitude(matrix(c, r)));
    }
    T scale{1};
    while (largest >= T{2}) {
      largest /= T{2};
      scale /= T{2};
    }
    while (largest > T{0} && largest < T{1} &&
           scale <= std::numeric_limits<T>::max() / T{2}) {
      largest *= T{2};
      scale *= T{2};
    }
    scales[c] = scale;
    changed |= scale != T{1};
  }
  if (!changed) {
    return result;
  }
  return detail::inverse_attempt<true>(matrix, scales);
}

template <int N, c_FloatingPoint T, Qualifier Q>
[[nodiscard("pure function: discarding an inverse is likely a bug")]]
constexpr Mat<N, N, T, Q> inverse(const Mat<N, N, T, Q> &matrix) noexcept {
  if (auto result = try_inverse(matrix)) {
    return *result;
  }
  Mat<N, N, T, Q> failed;
  for (int c = 0; c < N; ++c) {
    for (int r = 0; r < N; ++r) {
      failed(c, r) = std::numeric_limits<T>::quiet_NaN();
    }
  }
  return failed;
}

} // namespace m3
