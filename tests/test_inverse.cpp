import std;
import m3;
import m3.test.glm;

namespace {
test::Runner runner;
using test::Q;

template <typename M>
concept HasInverse = requires(const M &matrix) { m3::inverse(matrix); };

static_assert(!HasInverse<m3::Mat2<int>>);
static_assert(!HasInverse<m3::Mat3<unsigned>>);
static_assert(!HasInverse<m3::Mat4<bool>>);

template <typename M>
concept HasCheckedInverse =
    requires(const M &matrix) { m3::try_inverse(matrix); };
static_assert(!HasCheckedInverse<m3::Mat2<int>> &&
              !HasCheckedInverse<m3::Mat4<bool>>);

template <int N, typename T, Q Qualifier>
void compare(const test::GMat<N, T> &input, std::string_view name) {
  using M = m3::Mat<N, N, T, Qualifier>;
  static_assert(HasInverse<M>);
  static_assert(
      std::same_as<decltype(m3::inverse(std::declval<const M &>())), M>);
  static_assert(noexcept(m3::inverse(std::declval<const M &>())));
  static_assert(
      std::same_as<decltype(m3::try_inverse(std::declval<const M &>())),
                   std::expected<M, m3::InverseError>>);
  static_assert(noexcept(m3::try_inverse(std::declval<const M &>())));
  const M matrix = test::as_m3<Qualifier>(input);
  const auto result = m3::inverse(matrix);
  runner.matrix(result, glm::inverse(input), name);
  runner.matrix(matrix * result, test::GMat<N, T>{T{1}},
                std::string{name} + " right identity residual");
  runner.matrix(result * matrix, test::GMat<N, T>{T{1}},
                std::string{name} + " left identity residual");
  runner.matrix(matrix, input, std::string{name} + " preserves input");
}

template <int N, typename T, Q Qualifier> void matrices() {
  using G = test::GMat<N, T>;
  compare<N, T, Qualifier>(G{T{1}}, "identity inverse");

  G diagonal{T{1}};
  for (int i = 0; i < N; ++i)
    diagonal[i][i] = static_cast<T>((i + 1) * (i % 2 == 0 ? 1 : -1));
  compare<N, T, Qualifier>(diagonal, "signed diagonal inverse");

  // A zero leading diagonal forces a row exchange despite an invertible matrix.
  G pivot{T{1}};
  pivot[0][0] = T{0};
  pivot[1][0] = T{2};
  pivot[0][1] = T{4};
  pivot[1][1] = T{0};
  compare<N, T, Qualifier>(pivot, "row pivot inverse");

  constexpr auto seed = 0x494e5652U + N;
  std::mt19937 generator{seed};
  std::uniform_int_distribution<int> distribution{-4, 4};
  for (int sample = 0; sample < 24; ++sample) {
    G input{T{0}};
    for (int c = 0; c < N; ++c)
      for (int r = 0; r < N; ++r)
        input[c][r] = static_cast<T>(distribution(generator)) / T{8};
    for (int i = 0; i < N; ++i)
      input[i][i] += static_cast<T>(N);
    const auto context = runner.with_context(
        std::format("{} seed={:#x} sample={} columns(input)={}",
                    test::case_type<T>(N, Qualifier), seed, sample,
                    test::as_m3<Qualifier>(input).to_column_major_array()));
    compare<N, T, Qualifier>(input, "random diagonally dominant inverse");
  }

  // Bound the exponent so GLM's determinant/cofactor implementation remains
  // representable too. Relative comparisons catch errors in the tiny inverse.
  constexpr int exponent = (std::numeric_limits<T>::max_exponent - 1) / (2 * N);
  for (int sign : {-1, 1}) {
    const T scale = std::ldexp(T{1}, sign * exponent);
    const G input = pivot * scale;
    const auto result = m3::inverse(test::as_m3<Qualifier>(input));
    const G expected = glm::inverse(input);
    for (int c = 0; c < N; ++c)
      for (int r = 0; r < N; ++r)
        runner.relative(result(c, r), expected[c][r],
                        "scaled inverse relative GLM");
    runner.matrix(test::as_m3<Qualifier>(input) * result, G{T{1}},
                  "scaled inverse identity residual");
  }

  // Exactly representable binary inputs expose a small nonzero pivot without
  // assigning an arbitrary epsilon threshold to invertibility.
  G near_singular{T{1}};
  near_singular[1][0] = T{1};
  near_singular[0][1] = T{1};
  near_singular[1][1] = T{1} + T{4} * std::numeric_limits<T>::epsilon();
  compare<N, T, Qualifier>(near_singular, "near-singular binary fixture");

  G other{T{1}};
  other[1][0] = T{3};
  other[0][0] = T{2};
  const auto a = test::as_m3<Qualifier>(other);
  const auto b = test::as_m3<Qualifier>(pivot);
  const auto inv_b = m3::inverse(b);
  const G ginverse = glm::inverse(pivot);
  runner.truth(other * ginverse != ginverse * other,
               "left/right inverse fixtures do not commute");
  runner.matrix(a * inv_b, other * ginverse,
                "explicit right inverse multiplication");
  runner.matrix(inv_b * a, ginverse * other,
                "explicit left inverse multiplication");
}

template <typename T, Q Qualifier> void affine() {
  test::GMat<4, T> translation{T{1}}, scale{T{1}}, shear{T{1}};
  translation[3] = test::GVec<4, T>{T{3}, T{-5}, T{7}, T{1}};
  scale[0][0] = T{-2};
  scale[1][1] = T{4};
  scale[2][2] = T{8};
  shear[1][0] = T{0.5};
  shear[2][1] = T{-0.25};
  compare<4, T, Qualifier>(translation * shear * scale,
                           "composed affine inverse");
}

template <typename T, Q Qualifier> constexpr auto constant_inverse() {
  m3::Mat2<T, Qualifier> matrix;
  matrix(0, 0) = T{0};
  matrix(1, 0) = T{2};
  matrix(0, 1) = T{4};
  matrix(1, 1) = T{0};
  return m3::inverse(matrix);
}

template <typename T, Q Qualifier> void type() {
  matrices<2, T, Qualifier>();
  matrices<3, T, Qualifier>();
  matrices<4, T, Qualifier>();
  affine<T, Qualifier>();
  const auto constant_result = constant_inverse<T, Qualifier>();
  const test::GMat<2, T> input{T{0}, T{4}, T{2}, T{0}};
  runner.matrix(constant_result, glm::inverse(input),
                "constant input pivot inverse");
}

template <Q Qualifier> void qualifier() {
  type<float, Qualifier>();
  type<double, Qualifier>();
  type<long double, Qualifier>();
}

template <int N> void failures() {
  using M = m3::Mat<N, N, double>;
  const auto check = [](const M &matrix, m3::InverseError expected,
                        std::string_view name) {
    const auto checked = m3::try_inverse(matrix);
    runner.truth(!checked && checked.error() == expected, name);
    const auto ordinary = m3::inverse(matrix);
    for (int c = 0; c < N; ++c)
      for (int r = 0; r < N; ++r)
        runner.truth(std::isnan(ordinary(c, r)), name);
  };
  M input{1.0};
  input[1] = input[0];
  check(input, m3::InverseError::zero_pivot, "duplicate columns");
  check(M{}, m3::InverseError::zero_pivot, "zero matrix");
  for (double invalid : {std::numeric_limits<double>::quiet_NaN(),
                         std::numeric_limits<double>::infinity(),
                         -std::numeric_limits<double>::infinity()}) {
    input = M{1.0};
    input(1, 0) = invalid;
    check(input, m3::InverseError::non_finite_input, "non-finite input");
  }
  input = M{1.0};
  input(1, 1) = std::numeric_limits<double>::denorm_min();
  check(input, m3::InverseError::out_of_range,
        "inverse outside representable range");
}

constexpr bool scaled_fixture(float m, float h) {
  m3::Mat2<float> a;
  a(0, 0) = m;
  a(1, 0) = m;
  a(0, 1) = m;
  a(1, 1) = -m;
  auto checked = m3::try_inverse(a);
  if (!checked)
    return false;
  const auto ordinary = m3::inverse(a);
  return (*checked)(0, 0) == h && (*checked)(0, 1) == h &&
         (*checked)(1, 0) == h && (*checked)(1, 1) == -h &&
         ordinary(0, 0) == h && ordinary(0, 1) == h && ordinary(1, 0) == h &&
         ordinary(1, 1) == -h;
}

static_assert(scaled_fixture(0x1p127f, 0x1p-128f));
static_assert(scaled_fixture(0x1p-128f, 0x1p127f));

constexpr bool mixed_column_scales() {
  constexpr float large = 0x1p127f, small = 0x1p-100f;
  m3::Mat2<float> matrix;
  matrix(0, 0) = large;
  matrix(1, 0) = small;
  matrix(0, 1) = large;
  matrix(1, 1) = 2 * small;
  // The determinant is large*small. All four inverse entries are exact.
  const auto result = m3::try_inverse(matrix);
  return result && (*result)(0, 0) == 2 / large &&
         (*result)(1, 0) == -1 / large && (*result)(0, 1) == -1 / small &&
         (*result)(1, 1) == 1 / small;
}
static_assert(mixed_column_scales());

constexpr bool rounded_product_limit() {
  constexpr float pivot = 0x1.003adp+0f;
  constexpr float limit = std::numeric_limits<float>::max();
  constexpr float coefficients[]{pivot, pivot, limit, 0.0f};
  const auto result = m3::try_inverse(m3::Mat2<float>{coefficients});
  return result && (*result)(0, 0) == 0.0f && (*result)(1, 0) == 1.0f / pivot &&
         (*result)(0, 1) == 1.0f / limit && (*result)(1, 1) == -1.0f / limit;
}
static_assert(rounded_product_limit());

constexpr bool rounded_difference_limit() {
  constexpr float negative = -0x1.8p104f;
  constexpr float positive = 0x1.fffffcp127f;
  constexpr float coefficients[]{1.0f, 1.0f, negative, positive};
  const auto result = m3::try_inverse(m3::Mat2<float>{coefficients});
  const double determinant =
      static_cast<double>(positive) - static_cast<double>(negative);
  return result &&
         (*result)(0, 0) == static_cast<float>(positive / determinant) &&
         (*result)(1, 0) == static_cast<float>(-negative / determinant) &&
         (*result)(0, 1) == static_cast<float>(-1.0 / determinant) &&
         (*result)(1, 1) == static_cast<float>(1.0 / determinant);
}
static_assert(rounded_difference_limit());

constexpr bool underflow_during_elimination(float large, float small) {
  const float columns[]{large, small, 0, small};
  const m3::Mat2<float> matrix{columns};
  const auto result = m3::try_inverse(matrix);
  if (!result)
    return result.error() == m3::InverseError::out_of_range;
  // For large * small == 1, the inverse has columns (small,-small), (0,large).
  // Losing the elimination term small * small would give a zero in the first
  // column.
  return result->to_column_major_array() ==
         std::array{small, -small, 0.f, large};
}
static_assert(underflow_during_elimination(0x1p100f, 0x1p-100f));
} // namespace

int main() {
  qualifier<Q::aligned_none>();
  qualifier<Q::aligned_low>();
  qualifier<Q::aligned_medium>();
  qualifier<Q::aligned_high>();
  failures<2>();
  failures<3>();
  failures<4>();
  runner.truth(scaled_fixture(0x1p127f, 0x1p-128f),
               "inverse of large Hadamard matrix");
  runner.truth(scaled_fixture(0x1p-128f, 0x1p127f),
               "inverse of subnormal Hadamard matrix");
  runner.truth(mixed_column_scales(),
               "inverse of matrix with unequal column scales");
  runner.truth(rounded_product_limit(),
               "inverse near the rounded product limit");
  runner.truth(rounded_difference_limit(),
               "inverse near the rounded difference limit");
  volatile float small = 0x1p-100f;
  runner.truth(
      underflow_during_elimination(0x1p100f, small),
      "inverse retains the amplified coefficient or reports range failure");
  return runner.finish("Inverse GLM reference tests");
}
