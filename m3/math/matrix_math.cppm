export module m3.math:matrix;

import std;

import m3.detail.qualifier;
import m3.detail.concepts;
import m3.matrix;

export namespace m3 {

enum class InverseError {
  non_finite_input,
  zero_pivot,
  out_of_range,
  unreliable_result
};

}

namespace m3::detail {

// Some supported C++23 libraries still lack constexpr floating std::abs.
template <typename T>
constexpr T inverse_magnitude(T value) noexcept {
  if consteval {
    return value < T{0} ? -value : value;
  } else {
    return std::abs(value);
  }
}

template <typename T>
constexpr bool inverse_finite(T value) noexcept {
  if consteval {
    return value >= std::numeric_limits<T>::lowest() &&
           value <= std::numeric_limits<T>::max();
  } else {
    return std::isfinite(value);
  }
}

// Runtime IEEE arithmetic can be checked after the operation. Overflowing
// floating expressions cannot be evaluated in a core constant expression.
template <typename T>
constexpr bool product_overflows(T a, T b) noexcept {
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

/// @brief Equilibrate a column with a representable power of two.
template <int N, c_FloatingPoint T, Qualifier Q>
constexpr T inverse_column_scale(const Mat<N, N, T, Q> &matrix,
                                 int column) noexcept {
  T largest{};
  for (int row = 0; row < N; ++row) {
    largest = std::max(largest, inverse_magnitude(matrix(column, row)));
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
  return scale;
}

/// @brief Recover the rounding error of a finite product in a residual.
template <typename W>
constexpr W inverse_product_error(W a, W b, W product) noexcept {
  if consteval {
    // Split each operand into high and low parts when std::fma cannot be
    // evaluated at compile time. Scale down the larger operand and product
    // together to keep both the split and the high product in range.
    constexpr int bits = (std::numeric_limits<W>::digits + 1) / 2;
    constexpr W shift = static_cast<W>(std::uintmax_t{1} << bits);
    constexpr W limit = std::numeric_limits<W>::max() / (W{2} * shift);
    if (inverse_magnitude(a) < inverse_magnitude(b)) {
      std::swap(a, b);
    }
    const W scale =
        inverse_magnitude(a) > limit || inverse_magnitude(product) > limit
            ? W{2} * shift
            : W{1};
    a /= scale;
    product /= scale;
    const auto high = [](W x) {
      const W expanded = (shift + W{1}) * x;
      return expanded - (expanded - x);
    };
    const W ah = high(a), al = a - ah;
    const W bh = high(b), bl = b - bh;
    return (((ah * bh - product) + ah * bl + al * bh) + al * bl) * scale;
  } else {
    return std::fma(a, b, -product);
  }
}

/// @brief Tests whether the infinity norm of I - left * right is below one.
/// @details A singular product cannot satisfy this inequality in exact
/// arithmetic. Rounding still prevents a proof of invertibility.
template <int N, c_FloatingPoint T, Qualifier Q>
constexpr bool
inverse_residual_below_one(const Mat<N, N, T, Q> &left,
                           const Mat<N, N, T, Q> &right) noexcept {
  // A double has enough significand bits for an exact product of two
  // binary32 components, including when their exponents differ greatly.
  using W = std::conditional_t<std::same_as<T, float>, double, long double>;
  for (int row = 0; row < N; ++row) {
    W residual{};
    for (int column = 0; column < N; ++column) {
      W value{}, correction{};
      for (int k = 0; k < N; ++k) {
        const W a = left(k, row);
        const W b = right(column, k);
        if consteval {
          if (product_overflows(a, b)) {
            return false;
          }
        }
        const W product = a * b;
        if consteval {
          if (difference_overflows(value, -product)) {
            return false;
          }
        }
        const W sum = value + product;
        if constexpr (std::numeric_limits<W>::digits ==
                      std::numeric_limits<T>::digits) {
          // With no wider accumulator, cancellation can round a singular
          // product to the identity. Recover both product and addition errors.
          if (!inverse_finite(sum)) {
            return false;
          }
          const W lost = inverse_magnitude(value) >= inverse_magnitude(product)
                             ? (value - sum) + product
                             : (product - sum) + value;
          correction += lost + inverse_product_error(a, b, product);
        }
        value = sum;
      }
      const W delta = value - (row == column ? W{1} : W{0});
      if consteval {
        if (difference_overflows(delta, -correction)) {
          return false;
        }
      }
      residual += inverse_magnitude(delta + correction);
      if (!(residual < W{1})) {
        return false;
      }
    }
  }
  return true;
}

/// @brief Use the largest coefficients to decide when to check both products.
template <int N, typename T>
constexpr bool inverse_needs_recheck(T largest, T largest_inverse) noexcept {
  constexpr T threshold =
      T{1} / (static_cast<T>(N * N) * std::numeric_limits<T>::epsilon());
  return largest >= T{1} ? largest_inverse >= threshold / largest
                         : largest * largest_inverse >= threshold;
}

/// @brief Invert by partial pivoting and check potentially unreliable results.
/// @details For A and its candidate inverse X, N² max|A| max|X| bounds the
/// product of their infinity norms. If this bound times epsilon reaches one,
/// check both multiplication orders. The bound alone never rejects a matrix.
template <bool Scaled, int N, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr std::expected<Mat<N, N, T, Q>, InverseError> inverse_attempt(
    const Mat<N, N, T, Q> &matrix,
    const std::array<T, static_cast<std::size_t>(N)> &column_scales) noexcept {
  constexpr std::size_t size = static_cast<std::size_t>(N);
  constexpr T limit = std::numeric_limits<T>::max();
  std::array<std::array<T, 2 * size>, size> augmented{};
  T largest{};

  for (std::size_t row = 0; row < size; ++row) {
    for (std::size_t column = 0; column < size; ++column) {
      const T input = matrix(column, row);
      T value = input;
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
      largest = std::max(largest, inverse_magnitude(input));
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
      if (!inverse_finite(divided) || (divided == T{0} && value != T{0}) ||
          (entry < size &&
           inverse_magnitude(divided) < std::numeric_limits<T>::min() &&
           divided * pivot != value)) [[unlikely]] {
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
        if (coefficient != T{0} &&
            (product == T{0} ||
             (row > column &&
              inverse_magnitude(product) < std::numeric_limits<T>::min() &&
              product / factor != coefficient))) [[unlikely]] {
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
  T largest_inverse{};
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
      largest_inverse = std::max(largest_inverse, inverse_magnitude(value));
    }
  }
  const bool recheck = inverse_needs_recheck<N>(largest, largest_inverse);
  if (recheck && (!inverse_residual_below_one(matrix, result) ||
                  !inverse_residual_below_one(result, matrix))) {
    return std::unexpected(InverseError::unreliable_result);
  }
  return result;
}

/// @brief Check the top three rows of an affine product against the identity.
/// @pre Both bottom rows are exactly (0, 0, 0, 1).
template <Qualifier Q>
bool affine_residual_below_one(const Mat4<float, Q> &left,
                               const Mat4<float, Q> &right) noexcept {
  // Each binary32 product is exact in binary64. Keep the translation term
  // in the row sum even when the linear blocks are well conditioned.
  for (int row = 0; row < 3; ++row) {
    const double a = left(0, row), b = left(1, row), c = left(2, row);
    const auto dot = [&](int column) {
      return a * right(column, 0) + b * right(column, 1) + c * right(column, 2);
    };
    const double residual =
        std::abs(dot(0) - (row == 0)) + std::abs(dot(1) - (row == 1)) +
        std::abs(dot(2) - (row == 2)) + std::abs(dot(3) + left(3, row));
    if (!(residual < 1.0))
      return false;
  }
  return true;
}

/// @brief Compute a binary32 cofactor inverse for ordinary graphics transforms.
/// @return False requests pivoted elimination. Only use result on success.
template <Qualifier Q>
[[nodiscard]]
bool fast_inverse_4x4(const Mat4<float, Q> &matrix,
                      Mat4<float, Q> &result) noexcept {
  // aij is row i, column j. The two sets of 2x2 minors use rows 0-1
  // and 2-3 respectively, with their column pair as the suffix.
  const float a00 = matrix(0, 0), a01 = matrix(1, 0), a02 = matrix(2, 0),
              a03 = matrix(3, 0);
  const float a10 = matrix(0, 1), a11 = matrix(1, 1), a12 = matrix(2, 1),
              a13 = matrix(3, 1);
  const float a20 = matrix(0, 2), a21 = matrix(1, 2), a22 = matrix(2, 2),
              a23 = matrix(3, 2);
  const float a30 = matrix(0, 3), a31 = matrix(1, 3), a32 = matrix(2, 3),
              a33 = matrix(3, 3);
  const bool affine = a30 == 0 && a31 == 0 && a32 == 0 && a33 == 1;
  const auto column_max = [&](int column) {
    return std::max(
        std::max(std::abs(matrix(column, 0)), std::abs(matrix(column, 1))),
        std::max(std::abs(matrix(column, 2)), std::abs(matrix(column, 3))));
  };
  const float b0 = column_max(0), b1 = column_max(1), b2 = column_max(2),
              b3 = column_max(3);
  const float first_three = std::max(std::max(b0, b1), b2);
  const float largest = std::max(first_three, b3);
  const float smallest = std::min(std::min(b0, b1), std::min(b2, b3));
  // The fourth-degree expansion has up to 24 products. Keep their scale
  // away from binary32 overflow and the product of column maxima normal.
  if (!(smallest >= 0x1p-30f && largest <= 0x1p30f))
    return false;

  const float top01 = a00 * a11 - a01 * a10, top02 = a00 * a12 - a02 * a10,
              top03 = a00 * a13 - a03 * a10;
  const float top12 = a01 * a12 - a02 * a11, top13 = a01 * a13 - a03 * a11,
              top23 = a02 * a13 - a03 * a12;
  const float bottom01 = a20 * a31 - a21 * a30,
              bottom02 = a20 * a32 - a22 * a30,
              bottom03 = a20 * a33 - a23 * a30;
  const float bottom12 = a21 * a32 - a22 * a31,
              bottom13 = a21 * a33 - a23 * a31,
              bottom23 = a22 * a33 - a23 * a32;
  const float det = (top01 * bottom23 - top02 * bottom13) +
                    (top03 * bottom12 + top12 * bottom03) +
                    (top23 * bottom01 - top13 * bottom02);

  // Small normalized determinants and large coefficient growth are two
  // distinct signs of cancellation. Neither test declares a matrix singular.
  const float tolerance = std::sqrt(std::numeric_limits<float>::epsilon());
  const float volume = (b0 * b1) * (b2 * (affine ? 1.f : b3));
  if (!std::isfinite(det) ||
      std::abs(det) < std::numeric_limits<float>::min() ||
      !(std::abs(det) > tolerance * volume))
    return false;
  const float inv = 1.f / det;
  result(0, 0) = (a11 * bottom23 - a12 * bottom13 + a13 * bottom12) * inv;
  result(1, 0) = (-a01 * bottom23 + a02 * bottom13 - a03 * bottom12) * inv;
  result(2, 0) = (a31 * top23 - a32 * top13 + a33 * top12) * inv;
  result(0, 1) = (-a10 * bottom23 + a12 * bottom03 - a13 * bottom02) * inv;
  result(1, 1) = (a00 * bottom23 - a02 * bottom03 + a03 * bottom02) * inv;
  result(2, 1) = (-a30 * top23 + a32 * top03 - a33 * top02) * inv;
  result(0, 2) = (a10 * bottom13 - a11 * bottom03 + a13 * bottom01) * inv;
  result(1, 2) = (-a00 * bottom13 + a01 * bottom03 - a03 * bottom01) * inv;
  result(2, 2) = (a30 * top13 - a31 * top03 + a33 * top01) * inv;
  if (affine) {
    // For [L,t;0,1], form -inverse(L)*t after the division. A translation
    // cofactor can underflow even when the final offset is representable.
    for (int row = 0; row < 3; ++row) {
      result(3, row) =
          -(result(0, row) * a03 + result(1, row) * a13 + result(2, row) * a23);
    }
    // Preserve the exact homogeneous row, including the unit w used by
    // transform_point. Computing det * (1 / det) can round away from one.
    result(0, 3) = result(1, 3) = result(2, 3) = 0.f;
    result(3, 3) = 1.f;
  } else {
    result(3, 0) = (-a21 * top23 + a22 * top13 - a23 * top12) * inv;
    result(3, 1) = (a20 * top23 - a22 * top03 + a23 * top02) * inv;
    result(3, 2) = (-a20 * top13 + a21 * top03 - a23 * top01) * inv;
    result(0, 3) = (-a10 * bottom12 + a11 * bottom02 - a12 * bottom01) * inv;
    result(1, 3) = (a00 * bottom12 - a01 * bottom02 + a02 * bottom01) * inv;
    result(2, 3) = (-a30 * top12 + a31 * top02 - a32 * top01) * inv;
    result(3, 3) = (a20 * top12 - a21 * top02 + a22 * top01) * inv;
  }

  float inverse_max = 0.f, block_max = 0.f;
  for (int c = 0; c < 4; ++c) {
    for (int r = 0; r < 4; ++r) {
      const float value = std::abs(result(c, r));
      if (!std::isfinite(value))
        return false;
      inverse_max = std::max(inverse_max, value);
      if (c < 3 && r < 3)
        block_max = std::max(block_max, value);
    }
  }
  // Translation alone can trigger the full-matrix test. Screen the linear
  // block separately before trusting an affine candidate with a large offset.
  const float input_scale = affine ? first_three : largest;
  const float output_scale = affine ? block_max : inverse_max;
  const float limit = 1.f / tolerance;
  if (!(output_scale > 0 && output_scale < limit / input_scale))
    return false;
  if (!inverse_needs_recheck<4>(largest, inverse_max))
    return true;
  return affine && input_scale < limit && output_scale < limit &&
         affine_residual_below_one(matrix, result) &&
         affine_residual_below_one(result, matrix);
}

} // namespace m3::detail

export namespace m3 {

/// @brief Computes a candidate inverse without modifying matrix.
/// @return An approximate inverse or the detected failure. A failed residual
/// check reports unreliable_result. Success gives no accuracy bound.
template <int N, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr std::expected<Mat<N, N, T, Q>, InverseError>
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
    scales[c] = detail::inverse_column_scale(matrix, c);
    changed |= scales[c] != T{1};
  }
  if (!changed) {
    return result;
  }
  return detail::inverse_attempt<true>(matrix, scales);
}

/// @brief Returns the approximate inverse or a matrix of quiet NaNs.
/// @details At runtime 4x4 float matrices may use a cofactor expansion.
/// Rounding can change which extreme inputs succeed compared with try_inverse.
/// @see try_inverse for reporting a failure to the caller.
template <int N, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Mat<N, N, T, Q> inverse(const Mat<N, N, T, Q> &matrix) noexcept {
  if constexpr (N == 4 && std::same_as<T, float> &&
                std::numeric_limits<float>::is_iec559 &&
                std::numeric_limits<float>::digits == 24 &&
                std::numeric_limits<double>::digits >= 53) {
    if !consteval {
      Mat4<float, Q> candidate;
      if (detail::fast_inverse_4x4(matrix, candidate))
        return candidate;
    }
  }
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
