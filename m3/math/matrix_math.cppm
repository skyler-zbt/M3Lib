export module m3.math:matrix;

import std;

import m3.detail.qualifier;
import m3.detail.concepts;
import m3.matrix;

export namespace m3 {

/// @brief Reason why try_inverse could not supply a checked inverse.
enum class InverseError {
  non_finite_input,  ///< A coefficient is infinite or NaN.
  singular,          ///< The stored input is provably singular.
  result_overflow,   ///< A component of the exact inverse rounds to infinity.
  numerical_failure, ///< Computation or classification was inconclusive.
  unreliable_result  ///< The finite candidate lacks sufficient quality or rank.
};

} // namespace m3

namespace m3::detail {

template <typename T>
constexpr T inverse_magnitude(T x) noexcept {
  if consteval {
    return x < 0 ? -x : x;
  } else {
    return std::abs(x);
  }
}

// Bounded, exact recovery for an uncertain determinant, cancellation or a
// format boundary. A number is sign * words * 2^(32 * base), least word first.
// Four binary32 factors span at most 4*(128+149) bits. Adding 24 terms and
// aligning a quotient still fit in 40 words. For binary64, 4*(1024+1074)
// plus alignment and quotient bits fit in 272. Keep that stack budget even
// for extended formats. Never use a truncated minor to classify a zero.
template <typename T>
struct InverseDyadic {
  using Word = std::uint32_t;
  using Wide = std::uint64_t;
  static constexpr int capacity = std::same_as<T, float> ? 40 : 272;
  Word words[capacity]{};
  int base{}, size{};
  bool negative{};

  static constexpr InverseDyadic from(T x) noexcept {
    InverseDyadic v;
    v.negative = x < 0;
    x = inverse_magnitude(x);
    constexpr T radix = T{0x1p32};
    while (x >= radix) {
      x /= radix;
      ++v.base;
    }
    while (x < 1) {
      x *= radix;
      if (x == 0)
        return {}; // A flush-to-zero mode erased the remaining input.
      --v.base;
    }
    // Extract complete base-2^32 digits, including a partial leading one.
    do {
      auto digit = static_cast<Word>(x);
      v.words[v.size++] = digit;
      x = (x - static_cast<T>(digit)) * radix;
    } while (x != 0);
    v.base -= v.size - 1;
    std::reverse(v.words, v.words + v.size);
    return v;
  }

  constexpr void trim() noexcept {
    while (size && !words[size - 1])
      --size;
  }

  // Only multiply individual input factors, at most four per term.
  constexpr void multiply(const InverseDyadic &other) noexcept {
    InverseDyadic product;
    product.negative = negative != other.negative;
    product.base = base + other.base;
    for (int i = 0; i < size; ++i) {
      Wide carry{};
      for (int j = 0; j < other.size; ++j) {
        carry += Wide(words[i]) * other.words[j] + product.words[i + j];
        product.words[i + j] = Word(carry);
        carry >>= 32;
      }
      product.words[i + other.size] = Word(carry);
    }
    product.size = size + other.size;
    product.trim();
    *this = product;
  }

  constexpr Word at(int i) const noexcept {
    return i >= base && i < base + size ? words[i - base] : 0;
  }

  constexpr int compare(const InverseDyadic &b) const noexcept {
    if (!size || !b.size)
      return size - b.size;
    if (base + size != b.base + b.size)
      return base + size - b.base - b.size;
    for (int i = base + size - 1; i >= std::min(base, b.base); --i) {
      if (at(i) != b.at(i))
        return at(i) > b.at(i) ? 1 : -1;
    }
    return 0;
  }

  constexpr bool add(const InverseDyadic &b) noexcept {
    if (!b.size)
      return true;
    if (!size) {
      *this = b;
      return true;
    }
    const bool subtract = negative != b.negative;
    const bool reverse = subtract && compare(b) < 0;
    const auto &larger = reverse ? b : *this;
    const auto &smaller = reverse ? *this : b;
    InverseDyadic sum;
    sum.negative = larger.negative;
    sum.base = std::min(base, b.base);
    sum.size = std::max(base + size, b.base + b.size) - sum.base;
    if (sum.size >= capacity)
      return false;
    Wide carry{};
    for (int i = 0; i < sum.size; ++i) {
      const int k = i + sum.base;
      if (subtract) {
        const Wide diff = Wide(larger.at(k)) - smaller.at(k) - carry;
        sum.words[i] = Word(diff);
        carry = diff >> 63;
      } else {
        carry += Wide(at(k)) + b.at(k);
        sum.words[i] = Word(carry);
        carry >>= 32;
      }
    }
    if (carry)
      sum.words[sum.size++] = Word(carry);
    sum.trim();
    *this = sum;
    return true;
  }

  constexpr int bits() const noexcept {
    return 32 * (base + size) - std::countl_zero(words[size - 1]);
  }

  constexpr bool shift(int bits) noexcept {
    int offset = bits % 32;
    if (offset < 0)
      offset += 32;
    base += (bits - offset) / 32;
    if (!offset)
      return true;
    Wide carry{};
    for (int i = 0; i < size; ++i) {
      carry |= Wide(words[i]) << offset;
      words[i] = Word(carry);
      carry >>= 32;
    }
    if (carry) {
      if (size == capacity)
        return false;
      words[size++] = Word(carry);
    }
    return true;
  }
};

// Lexicographic permutations give at most 24 terms. Deleting input row c and
// column r gives the numerator for output (c,r), including its checkerboard
// sign.
template <int N, typename T, Qualifier Q>
constexpr bool inverse_minor(const Mat<N, N, T, Q> &a, InverseDyadic<T> &sum,
                             int c = -1, int r = -1) noexcept {
  int rows[N]{}, cols[N]{};
  int nr = 0, nc = 0;
  for (int i = 0; i < N; ++i) {
    if (i != c)
      rows[nr++] = i;
    if (i != r)
      cols[nc++] = i;
  }
  do {
    InverseDyadic<T> term{{1}, 0, 1, (c + r) % 2 != 0};
    for (int i = 0; i < nr; ++i) {
      const T x = a(cols[i], rows[i]);
      if (x == 0) {
        term.size = 0;
        break;
      }
      const auto factor = InverseDyadic<T>::from(x);
      if (!factor.size)
        return false;
      term.multiply(factor);
      for (int j = 0; j < i; ++j)
        term.negative ^= cols[j] > cols[i];
    }
    if (!sum.add(term))
      return false;
  } while (std::next_permutation(cols, cols + nc));
  return true;
}

// The caller supplies a representable result and a binary scale. Some
// standard libraries cannot yet constant-evaluate ldexp.
template <typename T>
constexpr T inverse_shift(T value, int exponent) noexcept {
  if consteval {
    T scale = exponent < 0 ? T{0.5} : T{2};
    for (int power = exponent < 0 ? -exponent : exponent; power; power /= 2) {
      if (power % 2)
        value *= scale;
      if (power >= 2)
        scale *= scale;
    }
    return value;
  } else {
    return std::ldexp(value, exponent);
  }
}

// Generate just the target significand. Compare twice the remainder with the
// divisor to handle ties, including half a subnormal and the overflow midpoint.
template <typename T>
constexpr std::expected<T, InverseError>
inverse_quotient(InverseDyadic<T> rem, InverseDyadic<T> divisor) noexcept {
  if (!rem.size)
    return T{};
  using Limits = std::numeric_limits<T>;
  constexpr int bottom = Limits::min_exponent - Limits::digits;
  const bool negative = rem.negative != divisor.negative;
  rem.negative = false;
  divisor.negative = true;
  int exponent = rem.bits() - divisor.bits();
  if (!rem.shift(-exponent))
    return std::unexpected(InverseError::numerical_failure);
  if (rem.compare(divisor) < 0) {
    --exponent;
    if (!rem.shift(1))
      return std::unexpected(InverseError::numerical_failure);
  }
  if (exponent >= Limits::max_exponent)
    return std::unexpected(InverseError::result_overflow);
  if (exponent < bottom - 1)
    return negative ? -T{0} : T{0};
  const int step = std::max(bottom, exponent - Limits::digits + 1);
  T digits{};
  bool odd = false;
  for (int bit = exponent; bit >= step; --bit) {
    odd = rem.compare(divisor) >= 0;
    if (odd && !rem.add(divisor))
      return std::unexpected(InverseError::numerical_failure);
    digits = digits * T{2} + static_cast<T>(odd);
    if (!rem.shift(1))
      return std::unexpected(InverseError::numerical_failure);
  }
  const int tail = rem.compare(divisor);
  if (tail > 0 || (tail == 0 && odd))
    ++digits;
  if (exponent == Limits::max_exponent - 1 &&
      digits >= T{2} / Limits::epsilon())
    return std::unexpected(InverseError::result_overflow);
  const T x = inverse_shift(digits, step);
  return negative ? -x : x;
}

template <int N, typename T, Qualifier Q>
constexpr std::expected<Mat<N, N, T, Q>, InverseError>
recover_inverse(const Mat<N, N, T, Q> &a) noexcept {
  // Common exact dependencies need no permutation expansion.
  for (int i = 0; i < N; ++i) {
    for (int j = 0; j <= i; ++j) {
      bool row = true, column = true;
      for (int k = 0; k < N; ++k) {
        row &= a(k, i) == (i == j ? T{} : a(k, j));
        column &= a(i, k) == (i == j ? T{} : a(j, k));
      }
      if (row || column)
        return std::unexpected(InverseError::singular);
    }
  }
  InverseDyadic<T> determinant;
  if (!inverse_minor(a, determinant))
    return std::unexpected(InverseError::numerical_failure);
  if (!determinant.size)
    return std::unexpected(InverseError::singular);
  Mat<N, N, T, Q> x;
  for (int c = 0; c < N; ++c) {
    for (int r = 0; r < N; ++r) {
      InverseDyadic<T> cofactor;
      if (!inverse_minor(a, cofactor, c, r))
        return std::unexpected(InverseError::numerical_failure);
      const auto entry = inverse_quotient<T>(cofactor, determinant);
      if (!entry)
        return std::unexpected(entry.error());
      x(c, r) = *entry;
    }
  }
  // X is rounded once per entry. Thus I-AX = A(A^-1-X), and likewise
  // on the right. Only certified final underflow needs an absolute allowance.
  // Rounding can still make the rows dependent, even for normal results.
  InverseDyadic<T> rank;
  if (!inverse_minor(x, rank) || !rank.size)
    return std::unexpected(InverseError::unreliable_result);
  return x;
}

// The binary32 path has enough exponent range in double for every minor:
// nonzero terms are multiples of 2^-596 and the determinant is below 2^517.
// Other formats use a conservative common exponent interval. Outside it the
// exact path avoids evaluating any overflowing constant expression.
template <typename T>
using InverseWork = std::conditional_t<std::same_as<T, float>, double, T>;

template <typename T>
struct InverseMinors {
  using W = InverseWork<T>;
  static constexpr bool wide = std::same_as<T, float>;
  bool uncertain = false;

  constexpr W difference(W a, W b, W c, W d) noexcept {
    const W x = a * b, y = c * d;
    const W z = x - y;
    // For binary32 the products are exact. Even complete cancellation
    // in their subtraction leaves a correctly rounded difference.
    if constexpr (!wide)
      uncertain |= inverse_magnitude(z) <
                   W{0x1p-10} * (inverse_magnitude(x) + inverse_magnitude(y));
    return z;
  }

  static constexpr bool cancellation(W value, W x, W y, W z) noexcept {
    return inverse_magnitude(value) <
           W{0x1p-21} * (inverse_magnitude(x) + inverse_magnitude(y) +
                         inverse_magnitude(z));
  }

  constexpr W sum(W x, W y, W z) noexcept {
    const W value = x + y + z;
    uncertain |= cancellation(value, x, y, z);
    return value;
  }
};

// Reconstruct the leading three words of an exact binary32 minor. This
// keeps at least 65 significant bits before rounding to double. Discarding
// the lower words cannot change the sign or turn a nonzero minor into zero.
template <int N, Qualifier Q>
constexpr double inverse_refined_minor(const Mat<N, N, float, Q> &a, int c = -1,
                                       int r = -1) noexcept {
  InverseDyadic<float> minor;
  if (!inverse_minor(a, minor, c, r))
    return std::numeric_limits<double>::quiet_NaN();
  const int lowest = std::max(0, minor.size - 3);
  double value{};
  for (int i = minor.size - 1; i >= lowest; --i)
    value = value * 0x1p32 + minor.words[i];
  return inverse_shift(minor.negative ? -value : value,
                       32 * (minor.base + lowest));
}

template <bool DeterminantOnly = false, int N, typename T, Qualifier Q>
constexpr InverseWork<T> inverse_adjugate(const Mat<N, N, T, Q> &matrix,
                                          InverseWork<T> (&adj)[N][N],
                                          bool affine) noexcept {
  using W = InverseWork<T>;
  InverseMinors<T> arithmetic;
  const auto diff = [&](W a, W b, W c, W d) {
    return arithmetic.difference(a, b, c, d);
  };
  const W a00 = matrix(0, 0), a01 = matrix(1, 0), a10 = matrix(0, 1),
          a11 = matrix(1, 1);
  const W top01 = diff(a00, a11, a01, a10);
  if constexpr (N == 2) {
    adj[0][0] = a11;
    adj[0][1] = -a10;
    adj[1][0] = -a01;
    adj[1][1] = a00;
    return arithmetic.uncertain ? W{} : top01;
  } else {
    const W a02 = matrix(2, 0), a12 = matrix(2, 1);
    const W a20 = matrix(0, 2), a21 = matrix(1, 2), a22 = matrix(2, 2);
    const W top02 = diff(a00, a12, a02, a10), top12 = diff(a01, a12, a02, a11);
    const auto set_entry = [&](int c, int r, W x, W y, W z) {
      if constexpr (N == 4 && std::same_as<T, float>) {
        const W value = x + y + z;
        adj[c][r] = arithmetic.cancellation(value, x, y, z)
                        ? inverse_refined_minor(matrix, c, r)
                        : value;
      } else
        adj[c][r] = arithmetic.sum(x, y, z);
    };
    if (N == 3 || affine) {
      W det = arithmetic.sum(a20 * top12, -a21 * top02, a22 * top01);
      if constexpr (!DeterminantOnly && std::same_as<T, float>) {
        if (arithmetic.uncertain && det != 0) {
          det = inverse_refined_minor(matrix);
          arithmetic.uncertain = false;
        }
      }
      if constexpr (DeterminantOnly)
        return arithmetic.uncertain ? W{} : det;
      adj[0][0] = diff(a11, a22, a12, a21);
      adj[0][1] = diff(a12, a20, a10, a22);
      adj[0][2] = diff(a10, a21, a11, a20);
      adj[1][0] = diff(a02, a21, a01, a22);
      adj[1][1] = diff(a00, a22, a02, a20);
      adj[1][2] = diff(a01, a20, a00, a21);
      adj[2][0] = top12;
      adj[2][1] = -top02;
      adj[2][2] = top01;
      if constexpr (N == 4) {
        // Form -adj(L)t before narrowing any entry of the linear inverse.
        for (int i = 0; i < 3; ++i)
          set_entry(3, i, -adj[0][i] * matrix(3, 0), -adj[1][i] * matrix(3, 1),
                    -adj[2][i] * matrix(3, 2));
        adj[3][3] = det;
      }
      return arithmetic.uncertain ? W{} : det;
    }
    if constexpr (N == 4) {
      const W a03 = matrix(3, 0), a13 = matrix(3, 1), a23 = matrix(3, 2);
      const W a30 = matrix(0, 3), a31 = matrix(1, 3), a32 = matrix(2, 3),
              a33 = matrix(3, 3);
      const W top03 = diff(a00, a13, a03, a10),
              top13 = diff(a01, a13, a03, a11),
              top23 = diff(a02, a13, a03, a12);
      const W bottom01 = diff(a20, a31, a21, a30),
              bottom02 = diff(a20, a32, a22, a30),
              bottom03 = diff(a20, a33, a23, a30),
              bottom12 = diff(a21, a32, a22, a31),
              bottom13 = diff(a21, a33, a23, a31),
              bottom23 = diff(a22, a33, a23, a32);
      const W p = top01 * bottom23, q = top02 * bottom13, s = top03 * bottom12,
              u = top12 * bottom03, v = top23 * bottom01, w = top13 * bottom02;
      W det = (p - q) + (s + u) + (v - w);
      const W norm = inverse_magnitude(p) + inverse_magnitude(q) +
                     inverse_magnitude(s) + inverse_magnitude(u) +
                     inverse_magnitude(v) + inverse_magnitude(w);
      if (inverse_magnitude(det) <= W{0x1p-21} * norm) {
        if constexpr (!DeterminantOnly && std::same_as<T, float>) {
          if (det == 0)
            return W{};
          det = inverse_refined_minor(matrix);
        } else
          return W{};
      }
      if constexpr (DeterminantOnly)
        return arithmetic.uncertain ? W{} : det;
      set_entry(0, 0, a11 * bottom23, -a12 * bottom13, a13 * bottom12);
      set_entry(1, 0, -a01 * bottom23, a02 * bottom13, -a03 * bottom12);
      set_entry(2, 0, a31 * top23, -a32 * top13, a33 * top12);
      set_entry(0, 1, -a10 * bottom23, a12 * bottom03, -a13 * bottom02);
      set_entry(1, 1, a00 * bottom23, -a02 * bottom03, a03 * bottom02);
      set_entry(2, 1, -a30 * top23, a32 * top03, -a33 * top02);
      set_entry(0, 2, a10 * bottom13, -a11 * bottom03, a13 * bottom01);
      set_entry(1, 2, -a00 * bottom13, a01 * bottom03, -a03 * bottom01);
      set_entry(2, 2, a30 * top13, -a31 * top03, a33 * top01);
      set_entry(3, 0, -a21 * top23, a22 * top13, -a23 * top12);
      set_entry(3, 1, a20 * top23, -a22 * top03, a23 * top02);
      set_entry(3, 2, -a20 * top13, a21 * top03, -a23 * top01);
      set_entry(0, 3, -a10 * bottom12, a11 * bottom02, -a12 * bottom01);
      set_entry(1, 3, a00 * bottom12, -a01 * bottom02, a02 * bottom01);
      set_entry(2, 3, -a30 * top12, a31 * top02, -a32 * top01);
      set_entry(3, 3, a20 * top12, -a21 * top02, a22 * top01);
      return arithmetic.uncertain ? W{} : det;
    }
    return W{};
  }
}

// Test the stored candidate, including translation, in both orders. The
// computed numerator has error at most gamma_(2N+1) times the exact weight.
// The factor-of-two margin also covers the rounded weight and comparison.
// A small absolute row bound on either side proves full rank separately.
template <int N, typename T, Qualifier Q>
constexpr bool inverse_quality(const Mat<N, N, T, Q> &left,
                               const Mat<N, N, T, Q> &right, bool affine,
                               bool &rank) noexcept {
  using W = InverseWork<T>;
  constexpr W tolerance = W{4 * N} * std::numeric_limits<T>::epsilon();
  bool small = true;
  for (int i = 0; i < N; ++i) {
    W bound{};
    for (int j = 0; j < N; ++j) {
      W weight = i == j ? W{1} : W{0};
      W delta = -weight;
      for (int k = 0; k < N; ++k) {
        const W term = W(left(k, i)) * right(j, k);
        weight += inverse_magnitude(term);
        delta += term;
      }
      if (!(inverse_magnitude(delta) <= tolerance * weight))
        return false;
      // For exact [L,t;0,1] pairs only the linear block affects rank.
      // The quality check above still includes the translation.
      if (!affine || j != 3)
        bound += inverse_magnitude(delta) +
                 W{2 * N} * std::numeric_limits<W>::epsilon() * weight;
    }
    small &= bound < W{0.5};
  }
  rank |= small;
  return true;
}

// Each binary32 pair multiplies exactly in double. The remaining product
// and sum errors (at most eight unit roundoffs, amplified by at most 2^21
// per minor) give a relative error below 2^-27 before target conversion.
// At a format boundary, certify a unique rounding or divide that entry exactly.
template <int N, Qualifier Q>
constexpr std::expected<float, InverseError>
inverse_boundary(const Mat<N, N, float, Q> &a, int c, int r,
                 double x) noexcept {
  const double magnitude = inverse_magnitude(x);
  if (magnitude >= 0x1p128)
    return std::unexpected(InverseError::result_overflow);
  if (magnitude < 0x1p-125) {
    const float nearest = static_cast<float>(x);
    if (inverse_magnitude(x - nearest) + magnitude * 0x1p-27 < 0x1p-150)
      return nearest;
  }
  InverseDyadic<float> determinant, cofactor;
  if (!inverse_minor(a, determinant) || !determinant.size ||
      !inverse_minor(a, cofactor, c, r))
    return std::unexpected(InverseError::numerical_failure);
  return inverse_quotient<float>(cofactor, determinant);
}

template <bool Checked, int N, typename T, Qualifier Q>
constexpr std::expected<Mat<N, N, T, Q>, InverseError>
compute_inverse(const Mat<N, N, T, Q> &matrix) noexcept {
  using W = InverseWork<T>;
  using Limits = std::numeric_limits<T>;
  constexpr bool wide = std::same_as<T, float>;
  W largest{};
  bool outside = false;
  for (int c = 0; c < N; ++c) {
    for (int r = 0; r < N; ++r) {
      const T a = inverse_magnitude(matrix(c, r));
      if (!(a <= Limits::max()))
        return std::unexpected(InverseError::non_finite_input);
      largest = std::max(largest, W(a));
      if constexpr (!wide)
        outside |= a != 0 && (a < T{0x1p-64} || a > T{0x1p64});
    }
  }
  if constexpr (Limits::radix != 2 || Limits::digits > 113 ||
                std::numeric_limits<W>::digits < 53 ||
                (std::numeric_limits<W>::max_exponent) < 1024 ||
                std::numeric_limits<W>::min_exponent > -1021 ||
                (wide && (Limits::digits != 24 || Limits::max_exponent != 128 ||
                          Limits::min_exponent != -125)))
    return std::unexpected(InverseError::numerical_failure);
  if (outside)
    return recover_inverse(matrix);
  bool affine = false;
  if constexpr (N == 4)
    affine = matrix(0, 3) == 0 && matrix(1, 3) == 0 && matrix(2, 3) == 0 &&
             matrix(3, 3) == 1;
  W adj[N][N]{};
  const W det = inverse_adjugate(matrix, adj, affine);
  if (det == 0)
    return recover_inverse(matrix);
  const W reciprocal = W{1} / det;
  Mat<N, N, T, Q> result;
  W max_inverse{};
  bool boundary = false;
  for (int c = 0; c < N; ++c) {
    for (int r = 0; r < N; ++r) {
      const W x = adj[c][r] * reciprocal;
      if constexpr (wide) {
        const W magnitude = inverse_magnitude(x);
        // Resolve the target range *before* casting. Near either boundary
        // an extra rounding can decide between zero, finite and infinity.
        if (!(magnitude <= W(Limits::max())) ||
            (magnitude != 0 && magnitude < W(Limits::min()) * 2)) [[unlikely]] {
          const auto rounded = inverse_boundary(matrix, c, r, x);
          if (!rounded)
            return std::unexpected(rounded.error());
          result(c, r) = *rounded;
          boundary = true;
          continue;
        }
      }
      result(c, r) = static_cast<T>(x);
      max_inverse = std::max(max_inverse, W(inverse_magnitude(result(c, r))));
    }
  }
  if constexpr (N == 4) {
    if (affine)
      result(3, 3) = T{1};
  }
  if constexpr (wide && !Checked) {
    // With normal outputs, |X-A^-1| <= 2 eps |X| including conversion.
    // This norm bound then certifies both ranks on routine inputs.
    if (!boundary &&
        largest * max_inverse < W{0.25} / (N * N * Limits::epsilon()))
      return result;
  }
  bool rank = false;
  // At a range boundary the componentwise bound plus the proven final
  // rounding errors imply both quality inequalities. Check rank separately.
  if (boundary || (inverse_quality(matrix, result, affine, rank) &&
                   inverse_quality(result, matrix, affine, rank))) {
    if (rank)
      return result;
    if constexpr (wide) {
      // The same determinant filter is valid on the rounded binary32 entries.
      W unused[N][N]{};
      if (inverse_adjugate<true>(result, unused, affine) != 0)
        return result;
    }
    InverseDyadic<T> determinant;
    if (inverse_minor(result, determinant) && determinant.size)
      return result;
  }
  auto recovered = recover_inverse(matrix);
  if (!recovered && recovered.error() == InverseError::numerical_failure)
    return std::unexpected(InverseError::unreliable_result);
  return recovered;
}

} // namespace m3::detail

export namespace m3 {

/// @brief Checks the approximate inverse of a floating-point square matrix.
/// @return A finite, full-rank result with two-sided quality evidence, or
/// an InverseError. Success gives no application-specific accuracy bound.
/// @see inverse
template <int N, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr std::expected<Mat<N, N, T, Q>, InverseError>
try_inverse(const Mat<N, N, T, Q> &matrix) noexcept {
  return detail::compute_inverse<true>(matrix);
}

/// @brief Computes an approximate inverse, returning quiet NaNs on failure.
/// @details Routine binary32 inputs can use a cofactor error bound. Numerical
/// risks trigger further checks or recovery without changing the input.
/// @see try_inverse for a diagnostic on failure.
template <int N, c_FloatingPoint T, Qualifier Q>
[[nodiscard]]
constexpr Mat<N, N, T, Q> inverse(const Mat<N, N, T, Q> &matrix) noexcept {
  if (auto result = detail::compute_inverse<false>(matrix))
    return *result;
  Mat<N, N, T, Q> failed;
  for (int c = 0; c < N; ++c)
    for (int r = 0; r < N; ++r)
      failed(c, r) = std::numeric_limits<T>::quiet_NaN();
  return failed;
}

} // namespace m3
