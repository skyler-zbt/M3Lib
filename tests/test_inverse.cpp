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

template <typename M, typename Verify>
void check_success(const M &matrix, std::string_view name, Verify verify) {
  verify(m3::inverse(matrix), std::format("{} / inverse", name));
  const auto checked = m3::try_inverse(matrix);
  const auto label = std::format("{} / try_inverse", name);
  runner.truth(checked.has_value(), label);
  if (checked)
    verify(*checked, label);
}

template <int N, typename T, Q Qualifier>
void compare(const test::GMat<N, T> &input, std::string_view name) {
  using M = m3::Mat<N, N, T, Qualifier>;
  constexpr M diagonal{T{2}};
  static_assert(m3::inverse(diagonal)(0, 0) == T{0.5});
  static_assert(m3::try_inverse(diagonal).value()(N - 1, N - 1) == T{0.5});
  static_assert(HasInverse<M>);
  static_assert(
      std::same_as<decltype(m3::inverse(std::declval<const M &>())), M>);
  static_assert(noexcept(m3::inverse(std::declval<const M &>())));
  static_assert(
      std::same_as<decltype(m3::try_inverse(std::declval<const M &>())),
                   std::expected<M, m3::InverseError>>);
  static_assert(noexcept(m3::try_inverse(std::declval<const M &>())));
  const M matrix = test::as_m3<Qualifier>(input);
  const auto expected = glm::inverse(input);
  const test::GMat<N, T> identity{T{1}};
  check_success(matrix, name, [&](const M &result, const std::string &label) {
    runner.matrix(result, expected, label);
    runner.matrix(matrix * result, identity,
                  label + " right identity residual");
    runner.matrix(result * matrix, identity, label + " left identity residual");
    runner.matrix(matrix, input, label + " preserves input");
  });
}

template <int N, typename T, Q Qualifier>
void matrices() {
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
    const auto matrix = test::as_m3<Qualifier>(input);
    const G expected = glm::inverse(input);
    check_success(matrix, "scaled inverse",
                  [&](const auto &result, const std::string &label) {
                    for (int c = 0; c < N; ++c)
                      for (int r = 0; r < N; ++r)
                        runner.relative(result(c, r), expected[c][r],
                                        label + " relative GLM");
                    runner.matrix(matrix * result, G{T{1}},
                                  label + " right identity residual");
                    runner.matrix(result * matrix, G{T{1}},
                                  label + " left identity residual");
                  });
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

template <typename T, Q Qualifier>
void affine() {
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

template <Q Qualifier>
void graphics_inverse() {
  using M = m3::Mat4<float, Qualifier>;
  // Even 41 * (1 / 41) rounds below one in binary32. The affine row
  // must stay exact or transform_point will introduce a spurious division.
  M model{1.f};
  model(0, 0) = 41.f;
  model(3, 0) = 8200.f;
  const auto local = m3::inverse(model);
  runner.truth(local(0, 3) == 0 && local(1, 3) == 0 && local(2, 3) == 0 &&
                   local(3, 3) == 1,
               "large translation preserves the affine row");
  runner.relative(local(3, 0), -200.f, "affine inverse translation");

  // With a projective bottom row, neither the translation nor the final
  // row can be inferred from the upper-left block.
  constexpr float columns[]{0, 0, 0, 4, 0, 1, 0, 0, 0, 0, 1, 0, 2, 0, 0, 0};
  constexpr M projective{columns};
  constexpr std::array expected{0.f, 0.f, 0.f, 0.5f, 0.f,   1.f, 0.f, 0.f,
                                0.f, 0.f, 1.f, 0.f,  0.25f, 0.f, 0.f, 0.f};
  static_assert(m3::inverse(projective).to_column_major_array() == expected);
  check_success(projective, "projective inverse",
                [&](const M &result, const auto &label) {
                  runner.truth(result.to_column_major_array() == expected,
                               label);
                });
}

template <typename T, Q Qualifier>
void type() {
  matrices<2, T, Qualifier>();
  matrices<3, T, Qualifier>();
  matrices<4, T, Qualifier>();
  affine<T, Qualifier>();
  constexpr T columns[]{0, 4, 2, 0};
  constexpr m3::Mat2<T, Qualifier> pivot{columns};
  constexpr std::array expected{T{0}, T{0.5}, T{0.25}, T{0}};
  static_assert(m3::inverse(pivot).to_column_major_array() == expected);
  constexpr auto checked = m3::try_inverse(pivot);
  static_assert(checked && checked->to_column_major_array() == expected);
}

template <Q Qualifier>
void qualifier() {
  graphics_inverse<Qualifier>();
  type<float, Qualifier>();
  type<double, Qualifier>();
  type<long double, Qualifier>();
}

template <int N>
void failures() {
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
  check(input, m3::InverseError::singular, "duplicate columns");
  check(M{}, m3::InverseError::singular, "zero matrix");
  for (double invalid : {std::numeric_limits<double>::quiet_NaN(),
                         std::numeric_limits<double>::infinity(),
                         -std::numeric_limits<double>::infinity()}) {
    input = M{1.0};
    input(1, 0) = invalid;
    check(input, m3::InverseError::non_finite_input, "non-finite input");
  }
  input = M{1.0};
  input(1, 1) = std::numeric_limits<double>::denorm_min();
  check(input, m3::InverseError::result_overflow,
        "inverse outside representable range");

  // A reciprocal would overflow before elimination reaches the zero row.
  input(0, 0) = std::numeric_limits<double>::denorm_min();
  input(1, 1) = 0.0;
  check(input, m3::InverseError::singular,
        "exact dependence takes priority over intermediate overflow");
  input(0, N - 1) = std::numeric_limits<double>::infinity();
  check(input, m3::InverseError::non_finite_input,
        "non-finite input takes priority over dependence");
}

template <int N, typename T>
void check_dependent(const m3::Mat<N, N, T> &matrix, std::string_view name) {
  const auto checked = m3::try_inverse(matrix);
  runner.truth(!checked && checked.error() == m3::InverseError::singular, name);
  for (T value : m3::inverse(matrix).to_column_major_array()) {
    runner.truth(std::isnan(value), name);
  }
}

constexpr bool dependent_sums() {
  constexpr double columns3[]{10000000006., 10000000007., 20000000013.,
                              1.,           10000000006., 10000000007.,
                              2.,           4.,           6.};
  constexpr float columns4[]{100044, 4, 7,      100055, 1, 100044, 8, 100053,
                             2,      5, 100044, 100051, 3, 6,      9, 18};
  const auto a = m3::try_inverse(m3::Mat3<double>{columns3});
  const auto b = m3::try_inverse(m3::Mat4<float>{columns4});
  return !a && a.error() == m3::InverseError::singular && !b &&
         b.error() == m3::InverseError::singular;
}

static_assert(dependent_sums());

// In binary64, rounding each product can hide the dependency in both AX and XA.
constexpr double sum_column3[]{24, 14, -11, 28, 18, 2, 52, 32, -9};
constexpr double product_loss[]{-14, 11, -27, 16, 16, -17, 2, 27, -44};
constexpr double addition_loss[]{17, -30, -3, -6, -14, 18, 11, -44, 15};
constexpr double sum_row3[]{-26, -5, -31, -9, 9, 0, 32, 32, 64};
constexpr double sum_column4[]{-12, -24, -14, -2,  16, -31, 31, -30,
                               5,   13,  30,  -30, 4,  -55, 17, -32};
static_assert(!m3::try_inverse(m3::Mat3<double>{sum_column3}));
static_assert(!m3::try_inverse(m3::Mat3<double>{product_loss}));
static_assert(!m3::try_inverse(m3::Mat3<double>{addition_loss}));
static_assert(!m3::try_inverse(m3::Mat3<double>{sum_row3}));
static_assert(!m3::try_inverse(m3::Mat4<double>{sum_column4}));

constexpr bool large_translation() {
  m3::Mat4<double> matrix{1.0};
  matrix(3, 0) = std::numeric_limits<double>::max();
  const auto result = m3::try_inverse(matrix);
  return result && (*result)(3, 0) == -matrix(3, 0);
}

static_assert(large_translation());

void inverse_cofactor_cancellation() {
  using M = m3::Mat4<float>;
  constexpr float u = 0x1p-60f, v = 0x1p-53f;
  const auto check_origin = [](const M &matrix, float w, float z) {
    check_success(matrix, "inverse projection of the origin",
                  [&](const auto &inv, const auto &label) {
                    runner.truth(inv(3, 3) == w, label + " denominator");
                    runner.truth(m3::transform_point(inv, m3::vec3{}).z() == z,
                                 label + " projected z");
                  });
  };

  // Subtracting row 0 from row 2 gives w = 0. Row 3 then gives z = 1.
  // Vary the unrelated last entry across the cofactor precision threshold.
  for (float d : {0.f, u, 0x1p-31f, 0x1p-30f}) {
    const float repeated[]{1,    0.1f, 1,    0, 1, 1.4f, 1, 0,
                           0.1f, 1,    0.1f, 1, 0, 0,    1, d};
    check_origin(M{repeated}, 0.f, 1.f);
  }
  // A change of one binary32 step in a single entry gives w = -delta.
  // There are no tiny nonzero matrix entries to trigger wider arithmetic.
  for (float delta : {-0x1p-27f, 0.f, 0x1p-27f}) {
    const float adjacent[]{1, 0.2f,         1, 0, 1, 1.4f, 1, 0, 0.1f,
                           1, 0.1f + delta, 1, 0, 0, 1,    0};
    check_origin(M{adjacent}, -delta, delta == 0.f ? 1.f : -1.f / delta);
  }

  // Solve A * (x,y,z,w) = (0,0,0,1). Here x = 1, y = -u, z = u-1.
  constexpr float tiny[]{1, u, 1, 1, 1, 1, 0, 0, 1, 0, 1, 0, 0, 0, 1, 0};
  check_origin(M{tiny}, -u, 0x1p60f);
  for (float term : {-0x1p-119f, 0x1p-119f, -u, std::nextafter(u, 0.f),
                     std::nextafter(u, 1.f)}) {
    M varying{tiny};
    varying(0, 1) = term;
    check_origin(varying, -term, 1.f / term);
  }

  // The first two equations imply x + 1.5y = 0. With z = 1 the third
  // equation gives w = -u, even when the two large products round apart.
  constexpr float finite[]{1,     v,     1, 0, -1.5f * v, -1.5f, 1.5f, 0,
                           1.25f, 1.25f, u, 1, 0,         0,     1,    0};
  check_origin(M{finite}, -u, -0x1p60f);
  // Permuting input axes transposes the permutations in the inverse.
  for (int c = 0; c < 4; ++c) {
    for (int r = 0; r < 4; ++r) {
      M permuted{finite};
      std::swap(permuted[3], permuted[c]);
      for (int j = 0; j < 4; ++j)
        std::swap(permuted(j, 3), permuted(j, r));
      for (float sign : {-1.f, 1.f}) {
        auto input = permuted;
        input[c] *= sign;
        check_success(input, "cancellation after signed row and column swaps",
                      [&](const auto &inv, const auto &label) {
                        runner.truth(inv(r, c) == -sign * u, label);
                      });
      }
    }
  }

  // Subtracting the last two linear equations leaves x = -u. The scaled
  // case gives x = -2^-25 / (s-u), which rounds to -2^-15 in binary32.
  constexpr float affine[]{0, 1, 0, 0, 1, 1, 1, 0, 0, 1, 1, 0, 1, u, 0, 1};
  constexpr float s = 0x1p-10f;
  constexpr float scaled[]{0, s, u, 0, s,       s,        s, 0,
                           0, s, s, 0, 0x1p30f, 0x1p-25f, 0, 1};
  check_success(M{affine}, "inverse translation after cancellation",
                [=](const auto &inv, const auto &label) {
                  runner.truth(inv(3, 0) == -u, label);
                });
  // Scaling the homogeneous row changes w and the translation by the same
  // factor. The Cartesian image of the origin must remain unchanged.
  for (const float scale : {2.f, -0.5f, 0x1p-16f, 0x1p16f}) {
    M homogeneous{affine};
    homogeneous(3, 3) = scale;
    for (float offset : {u, 0x1p-28f}) {
      homogeneous(3, 1) = offset;
      check_success(homogeneous, "constant homogeneous scale",
                    [=](const auto &inv, const auto &label) {
                      runner.truth(inv(3, 0) == -offset / scale, label + " x");
                      runner.truth(m3::transform_point(inv, m3::vec3{}).x() ==
                                       -offset,
                                   label + " projected x");
                    });
    }
  }
  check_success(M{scaled}, "inverse translation after scaled cancellation",
                [](const auto &inv, const auto &label) {
                  runner.truth(inv(3, 0) == -0x1p-15f, label);
                });
}

void inverse_4x4_edge_cases() {
  // The last two columns are the sum and difference of the first two.
  // A rounded cofactor expansion can still produce a finite result.
  constexpr float columns[]{-2830, -9848,  9546,   -2544, -9026, 5041,
                            6765,  1341,   -11856, -4807, 16311, -1203,
                            6196,  -14889, 2781,   -3885};
  check_dependent(m3::Mat4<float>{columns},
                  "two dependent columns in binary32");

  // The two repeated rows remain exactly dependent even if products of
  // the small columns underflow in a cofactor expansion.
  constexpr float s = 0x1p-80f, b = 0x1p40f;
  constexpr float interleaved[]{s, 0, s, 0, b, 0, b, 0, 0, s, 0, s, 0, b, 0, b};
  check_dependent(m3::Mat4<float>{interleaved},
                  "dependent columns at unequal scales");
  for (const float value : {std::numeric_limits<float>::infinity(),
                            std::numeric_limits<float>::quiet_NaN()}) {
    m3::Mat4<float> invalid{1.f};
    invalid(3, 1) = value;
    const auto error = m3::try_inverse(invalid);
    runner.truth(!error && error.error() == m3::InverseError::non_finite_input,
                 "non-finite translation");
    for (float entry : m3::inverse(invalid).to_column_major_array())
      runner.truth(std::isnan(entry),
                   "non-finite translation returns all NaNs");
  }

  // The stored matrix is triangular. Check both orders in double so
  // cancellation in float cannot hide the different translation residuals.
  const auto translation = [](float scale, float offset, float expected) {
    m3::Mat4<float> a{1.f};
    a(0, 0) = scale;
    a(3, 0) = offset;
    const auto valid = [&](const auto &x) {
      const double ax = double(scale) * x(3, 0);
      const double xa = double(x(0, 0)) * offset;
      return std::abs(ax + offset) <=
                 std::numeric_limits<float>::epsilon() * std::abs(ax) &&
             std::abs(xa + x(3, 0)) <=
                 std::numeric_limits<float>::epsilon() * std::abs(xa);
    };
    check_success(a, "scaled translation", [&](auto x, const auto &label) {
      runner.truth(x(0, 0) == 1.f / scale && x(3, 0) == expected && valid(x),
                   label);
      x(3, 0) = 0;
      runner.truth(!valid(x), label + " rejects missing translation");
    });
  };
  translation(3.f, 1e8f, -33333334.f);
  translation(0.1f, 16777215.f, -167772144.f);

  // The cofactor for the translation underflows at 2^-154, but the inverse
  // translation -2^-70 / 2^-42 is exactly representable.
  m3::Mat4<float> tiny{0x1p-42f};
  tiny(3, 3) = 1.f;
  tiny(3, 0) = 0x1p-70f;
  check_success(tiny, "small inverse translation",
                [](const auto &result, const auto &label) {
                  runner.truth(result(3, 0) == -0x1p-28f, label);
                });

  // Here the determinant is normal and the full matrix scale is below
  // the residual trigger, but a translation cofactor still rounds to zero.
  m3::Mat4<float> small{0x1p-18f};
  small(3, 3) = 1.f;
  small(3, 0) = 0x1p-120f;
  check_success(small, "small offset with a normal determinant",
                [](const auto &result, const auto &label) {
                  runner.truth(result(3, 0) == -0x1p-102f, label);
                });

  // The x,w block is [e,s; s,0]. Its inverse has bottom-right entry
  // -e/s^2, even though the corresponding cofactor e*s^2 underflows.
  m3::Mat4<float> projection{0x1p-30f};
  projection(0, 0) = 0x1p-100f;
  projection(0, 3) = projection(3, 0) = 0x1p-30f;
  projection(3, 3) = 0.f;
  check_success(projection, "projective cofactor underflow",
                [](const auto &result, const auto &label) {
                  runner.truth(result(3, 3) == -0x1p-40f, label);
                  const auto origin = m3::transform_point(result, m3::vec3{});
                  runner.truth(origin == m3::vec3{-0x1p70f, 0.f, 0.f},
                               label + " preserves perspective division");
                });

  // The same loss can occur in the linear block of an affine matrix.
  m3::Mat4<float> shear{0x1p-18f};
  shear(3, 3) = 1.f;
  shear(1, 0) = 0x1p-140f;
  check_success(shear, "affine shear cofactor underflow",
                [](const auto &result, const auto &label) {
                  runner.truth(result(1, 0) == -0x1p-104f, label);
                });

  // Pivot division and column scaling can both lose the smallest subnormal.
  // Cofactors still give the exact entry -2^-149 / (2 * 2^-4).
  m3::Mat4<float> mixed{2.f};
  mixed(3, 3) = 1.f;
  mixed(1, 0) = 0x1p-149f;
  mixed(1, 1) = 0x1p-4f;
  mixed(1, 2) = 2.f;
  check_success(mixed, "representable subnormal shear",
                [](const auto &x, const auto &label) {
                  runner.truth(x(1, 0) == -0x1p-146f, label);
                });

  // The inverse x translation is -(3t / 3 - t). Rounding 1/3 to float
  // before multiplying by 3t in double leaves a spurious offset.
  m3::Mat4<float> offset{1.f};
  offset(0, 0) = offset(1, 0) = 3.f;
  offset(3, 0) = 3.f * 0x1p18f;
  offset(3, 1) = 0x1p18f;
  offset(3, 2) = 0x1p-40f;
  check_success(offset, "wide inverse translation cancellation",
                [](const auto &result, const auto &label) {
                  runner.truth(result(3, 0) == 0.f, label);
                });

  // The inverse shear -2^-151 rounds to zero in float. Its contribution
  // to the inverse translation is still representable.
  m3::Mat4<float> shifted{2.f};
  shifted(3, 3) = 1.f;
  shifted(1, 0) = 0x1p-149f;
  shifted(3, 1) = 0x1p10f;
  check_success(shifted, "translation survives final shear underflow",
                [](const auto &x, const auto &label) {
                  runner.truth(x(1, 0) == 0 && x(3, 0) == 0x1p-141f, label);
                });

  // A maps (1, 0, -1) to (d, 0, 0). A rounded cofactor inverse can pass
  // both residual checks with norm 0.25 yet return (1.125, 0, -1.125).
  constexpr float d = 3 * 0x1p-13f;
  constexpr float near_columns[]{1 + d, 1, 1, 0, 1, 1 + d, 1, 0,
                                 1,     1, 1, 0, 0, 0,     0, 1};
  const m3::Mat4<float> near_singular{near_columns};
  check_success(near_singular, "near-singular point recovery",
                [d](const auto &result, const auto &label) {
                  const auto point =
                      m3::transform_point(result, m3::vec3{d, 0.f, 0.f});
                  constexpr float tolerance =
                      std::numeric_limits<float>::epsilon() / d;
                  runner.truth(std::abs(point.x() - 1.f) <= tolerance &&
                                   std::abs(point.y()) <= tolerance &&
                                   std::abs(point.z() + 1.f) <= tolerance,
                               label);
                });
}

template <typename T>
void dependent_rows_and_columns() {
  for (T scale : {T{0x1p-64}, T{1}, T{0x1p64}}) {
    const T rows[]{T{13} * scale, T{13} * scale, T{7} * scale, T{7} * scale};
    m3::Mat2<T> duplicate{rows};
    check_dependent(duplicate, "duplicate scaled rows");
    duplicate(0, 1) *= T{-2};
    duplicate(1, 1) *= T{-2};
    check_dependent(duplicate, "proportional rows after a pivot exchange");
    duplicate(1, 1) = T{-13} * scale;
    runner.truth(m3::try_inverse(duplicate).has_value(),
                 "distinct scaled rows remain invertible");
  }
  const T dependent_column[]{1, 0, 3, 0, 1, 4, 1, 1, 7};
  const T dependent_row[]{-4, -26, -30, 17, -18, -1, 1, 7, 8};
  const T large_residual[]{-6, 19, 13, 10, -26, -16, 25, 15, 40};
  check_dependent(m3::Mat3<T>{dependent_column}, "sum of two columns");
  check_dependent(m3::Mat3<T>{dependent_row}, "sum of two rows");
  check_dependent(m3::Mat3<T>{large_residual},
                  "dependent rows with pivot growth");
  m3::Mat4<T> block{T{1}};
  block(0, 0) = block(0, 3) = T{13};
  block(3, 0) = block(3, 3) = T{7};
  check_dependent(block, "nonadjacent duplicate rows");

  const T adjacent[]{1, 1, 1, T{1} + std::numeric_limits<T>::epsilon()};
  const m3::Mat2<T> close{adjacent};
  const auto result = m3::try_inverse(close);
  runner.truth(result &&
                   (close * *result).to_column_major_array() ==
                       std::array{T{1}, T{0}, T{0}, T{1}} &&
                   (*result * close).to_column_major_array() ==
                       std::array{T{1}, T{0}, T{0}, T{1}},
               "one unit of separation gives a valid nonzero pivot");
}

// det(A) = -3, but rounding its inverse makes row 1 the negative of row 0.
constexpr bool rounded_rank_loss() {
  constexpr float values[]{15000001, 15000004, 15000002, 15000005};
  const auto result = m3::try_inverse(m3::Mat2<float>{values});
  return !result && result.error() == m3::InverseError::unreliable_result;
}

static_assert(rounded_rank_loss());

constexpr bool upper_boundary(float correction) {
  // (A^-1)(2,0) = -2^128 + correction. Half an ULP below 2^128
  // rounds to infinity, but even the next larger correction gives -max.
  m3::Mat3<float> a{1.f};
  a(1, 0) = -0x1p88f;
  a(2, 1) = 0x1p40f;
  a(2, 0) = -correction;
  const auto result = m3::try_inverse(a);
  if (correction <= 0x1p103f)
    return !result && result.error() == m3::InverseError::result_overflow;
  return result && (*result)(2, 0) == -std::numeric_limits<float>::max() &&
         m3::inverse(a)(2, 0) == (*result)(2, 0);
}

static_assert(upper_boundary(0x1p103f));
static_assert(upper_boundary(0x1.000002p103f));

void rounding_boundaries() {
  // The product of the two large entries overflows. The off-diagonal
  // inverse entries still round to the reciprocals of those entries.
  const auto extreme = []<typename T>() {
    const auto large = std::numeric_limits<T>::max();
    m3::Mat2<T> a{T{1}};
    a(0, 1) = a(1, 0) = large;
    const auto x = m3::try_inverse(a);
    if (!x) {
      runner.truth(std::numeric_limits<T>::max_exponent > 1024 &&
                       x.error() == m3::InverseError::numerical_failure,
                   "unresolved exponent span");
      for (T value : m3::inverse(a).to_column_major_array())
        runner.truth(std::isnan(value), "unresolved range returns NaNs");
      return;
    }
    const T reciprocal = T{1} / large;
    runner.truth((*x)(0, 0) == 0 && (*x)(1, 1) == 0 &&
                     (*x)(0, 1) == reciprocal && (*x)(1, 0) == reciprocal,
                 "extreme but representable inverse");
  };
  extreme.operator()<double>();
  extreme.operator()<long double>();
  runner.truth(rounded_rank_loss(), "rounded inverse loses rank");
  constexpr float values[]{15000001, 15000004, 15000002, 15000005};
  for (float x : m3::inverse(m3::Mat2<float>{values}).to_column_major_array())
    runner.truth((std::bit_cast<std::uint32_t>(x) & 0x7fc00000u) == 0x7fc00000u,
                 "rank loss returns quiet NaNs");

  // Two exact ratios lie just below the same binary32 midpoint. A
  // binary64 intermediate can land on it. Check both enclosing values.
  constexpr float b[]{0x1.fffffcp-1f, -0x1.ffffeep-25f, -1, 1};
  check_success(
      m3::Mat2<float>{b}, "adjacent rounding endpoints",
      [](const auto &x, const auto &label) {
        for (int c = 0; c < 2; ++c)
          runner.truth(x(c, 0) == 0x1.000002p0f || x(c, 0) == 0x1.000004p0f,
                       label);
        runner.truth(x(0, 1) == 0x1.fffff4p-25f && x(1, 1) == 1, label);
      });
  for (float c : {0x1p104f, 0x1.000002p103f, 0x1p103f, 0x1.fffffep102f})
    runner.truth(upper_boundary(c), "nearest-even overflow boundary");
  // Exact off-diagonal inverse is -t/4, including the halfway cases.
  for (int i = 1; i <= 6; ++i) {
    m3::Mat2<float> a{2.f};
    a(1, 0) = static_cast<float>(i) * 0x1p-149f;
    check_success(a, "round subnormal once",
                  [i](const auto &x, const auto &label) {
                    const float expected =
                        i <= 2 ? 0.f : (i < 6 ? -0x1p-149f : -0x1p-148f);
                    runner.truth(x(0, 0) == 0.5f && x(1, 1) == 0.5f &&
                                     x(1, 0) == expected && x(0, 1) == 0,
                                 label);
                  });
  }
}

constexpr bool rounded_subnormal_quotient(float small) {
  constexpr float large = 0x1p100f;
  const float columns[]{large, 0.f, 1.5f * small, small};
  const m3::Mat2<float> matrix{columns};
  const auto result = m3::try_inverse(matrix);
  const std::array identity{1.f, 0.f, 0.f, 1.f};
  return result &&
         result->to_column_major_array() ==
             std::array{0x1p-100f, 0.f, -0x1.8p-100f, 0x1p49f} &&
         (matrix * *result).to_column_major_array() == identity &&
         (*result * matrix).to_column_major_array() == identity;
}

static_assert(rounded_subnormal_quotient(0x1p-49f));

constexpr bool rounded_subnormal_product(float small) {
  const float columns[]{0x1p100f, 1.5f * small, 0.f, small};
  const m3::Mat2<float> matrix{columns};
  const auto result = m3::try_inverse(matrix);
  return result && result->to_column_major_array() ==
                       std::array{0x1p-100f, -0x1.8p-100f, 0.f, 0x1p49f};
}

static_assert(rounded_subnormal_product(0x1p-49f));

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
    return false;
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
  inverse_4x4_edge_cases();
  rounding_boundaries();
  inverse_cofactor_cancellation();
  dependent_rows_and_columns<float>();
  dependent_rows_and_columns<double>();
  dependent_rows_and_columns<long double>();
  check_dependent(m3::Mat3<double>{sum_column3}, "binary64 dependent columns");
  check_dependent(m3::Mat3<double>{product_loss}, "rounded residual products");
  check_dependent(m3::Mat3<double>{addition_loss}, "rounded residual sums");
  check_dependent(m3::Mat3<double>{sum_row3}, "binary64 dependent rows");
  check_dependent(m3::Mat4<double>{sum_column4}, "binary64 dependent columns");
  runner.truth(large_translation(),
               "exact cancellation in a large translation");
  runner.truth(dependent_sums(), "reject large dependent row combinations");
  volatile float tiny_column = 0x1p-49f;
  runner.truth(rounded_subnormal_quotient(tiny_column),
               "preserve a small quotient before multiplication");
  runner.truth(rounded_subnormal_product(tiny_column),
               "detect precision loss in a subnormal elimination product");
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
  runner.truth(underflow_during_elimination(0x1p100f, small),
               "inverse retains the amplified coefficient");
  return runner.finish("Inverse GLM reference tests");
}
