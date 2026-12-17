import std;
import m3;
import m3.test.glm;

namespace {

test::Runner runner;
using test::Q;

template <int L, typename T, Q Qualifier>
void vectors() {
  using V = m3::Vec<L, T, Qualifier>;
  using G = test::GVec<L, T>;
  G ga{T{0}}, gb{T{0}};
  for (int i = 0; i < L; ++i) {
    ga[i] = static_cast<T>(6 * (i + 2));
    gb[i] = static_cast<T>(2 * (i + 2));
  }
  const auto a = test::as_m3<Qualifier>(ga), b = test::as_m3<Qualifier>(gb);
  const auto into = [](int operation, V &out, const V &first, const V &second) {
    if (operation == 0)
      return &m3::add_into(out, first, second) == &out;
    if (operation == 1)
      return &m3::subtract_into(out, first, second) == &out;
    if (operation == 2)
      return &m3::multiply_into(out, first, second) == &out;
    if constexpr (std::is_integral_v<T>)
      return m3::try_divide_into(out, first, second).has_value();
    else
      return &m3::divide_into(out, first, second) == &out;
  };
  for (int operation = 0; operation < 4; ++operation) {
    const G expected = operation == 0   ? ga + gb
                       : operation == 1 ? ga - gb
                       : operation == 2 ? ga * gb
                                        : ga / gb;
    V out, first = a, second = b;
    runner.truth(into(operation, out, a, b), "write-back succeeds");
    runner.truth(into(operation, first, first, b), "into aliases first input");
    runner.truth(into(operation, second, a, second),
                 "into aliases second input");
    runner.vector(out, expected, "into result");
    runner.vector(first, expected, "into first alias result");
    runner.vector(second, expected, "into second alias result");
  }
  auto value = a;
  value += value;
  runner.vector(value, ga + ga, "self addition alias");
  value = a;
  value -= value;
  runner.vector(value, ga - ga, "self subtraction alias");
  value = b;
  value *= value;
  runner.vector(value, gb * gb, "self multiplication alias");
  if constexpr (std::is_floating_point_v<T>) {
    runner.vector(a / b, ga / gb, "vector division");
    runner.vector(a / T{6}, ga / T{6}, "scalar division");
    value = a;
    value /= b;
    runner.vector(value, ga / gb, "division assignment");
    value = a;
    value /= T{6};
    runner.vector(value, ga / T{6}, "scalar division assignment");
    value = a;
    value /= value;
    runner.vector(value, ga / ga, "self division alias");
    value = a;
    value /= value[0];
    runner.vector(value, ga / ga[0], "scalar aliases component");
    const T small = std::numeric_limits<T>::min();
    const T infinity = std::numeric_limits<T>::infinity();
    const T nan = std::numeric_limits<T>::quiet_NaN();
    const G gs{small};
    const V ms{small};
    runner.vector(ms / ms, gs / gs, "tiny direct division");
    runner.vector(ms / small, gs / small, "tiny direct scalar division");
    value = ms;
    value /= ms;
    runner.vector(value, gs / gs, "tiny compound division");
    value = ms;
    value /= small;
    runner.vector(value, gs / small, "tiny compound scalar division");
    runner.vector(a / V{infinity}, ga / G{infinity}, "infinite denominator",
                  true);
    runner.vector(a / V{nan}, ga / G{nan}, "NaN denominator");
    runner.vector(V{-infinity} / T{-2}, G{-infinity} / T{-2},
                  "infinite numerator");
    G gz{T{0}};
    for (int i = 0; i < L; ++i)
      gz[i] = i % 2 == 0 ? -T{0} : T{0};
    const auto zeros = test::as_m3<Qualifier>(gz);
    runner.vector(zeros / T{-2}, gz / T{-2}, "signed zero scalar division",
                  true);
    runner.vector(zeros / V{T{-2}}, gz / G{T{-2}},
                  "signed zero vector division", true);
    value = zeros;
    value /= V{T{-2}};
    runner.vector(value, gz / G{T{-2}}, "signed zero compound division", true);
    for (int i = 0; i < L; ++i) {
      V denominators = b;
      denominators[i] = i % 2 ? T{0} : -T{0};
      G expected = ga / gb;
      expected[i] = i % 2 ? infinity : -infinity;
      runner.vector(a / denominators, expected,
                    "signed zero divisor in one lane");
      m3::divide_into(denominators, a, denominators);
      runner.vector(denominators, expected,
                    "signed zero divisor in aliased output");
    }
    runner.vector(V{T{0}} / T{0}, G{nan}, "zero over zero");
  } else {
    const auto context = runner.with_context(std::format(
        "{} a={} b={} scalar=6", test::case_type<T>(L, Qualifier), a, b));
    runner.quotient(m3::try_divide(a, b), ga / gb, "checked vector division");
    runner.quotient(m3::try_divide(a, T{6}), ga / T{6},
                    "checked scalar division");
    value = a;
    runner.truth(m3::try_divide_into(value, value, value).has_value(),
                 "checked self division");
    runner.vector(value, ga / ga, "checked self division result");
    for (int i = 0; i < L; ++i) {
      V rhs = b;
      rhs[i] = 0;
      const V original = rhs;
      const auto result = m3::try_divide_into(rhs, a, rhs);
      const auto failure = runner.with_context(
          std::format("{} numerator={} divisor={} after={} expected lane={}",
                      test::case_type<T>(L, Qualifier), a, original, rhs, i));
      runner.truth(!result, "invalid divisor rejected");
      if (!result) {
        runner.check(std::to_underlying(result.error().reason),
                     std::to_underlying(m3::DivideReason::zero_divisor),
                     "division reason");
        runner.check(result.error().component, i, "first invalid lane");
      }
      runner.truth(rhs == original,
                   "checked division preserves aliased output on error");
    }
  }
}

template <int N, typename T, Q Qualifier>
void matrices() {
  test::GMat<N, T> ga{T{0}}, gb{T{0}};
  for (int c = 0; c < N; ++c)
    for (int r = 0; r < N; ++r) {
      ga[c][r] = static_cast<T>(6 * (1 + c * N + r));
      gb[c][r] = static_cast<T>(2 * (1 + c * N + r));
    }
  const auto a = test::as_m3<Qualifier>(ga), b = test::as_m3<Qualifier>(gb);
  runner.matrix(m3::component_multiply(a, b), glm::matrixCompMult(ga, gb),
                "component matrix multiplication");
  if constexpr (std::is_integral_v<T>) {
    const auto context = runner.with_context(
        std::format("{} columns(a)={} columns(b)={} scalar=6",
                    test::case_type<T>(N, Qualifier), a.to_column_major_array(),
                    b.to_column_major_array()));
    runner.quotient(m3::try_component_divide(a, b),
                    test::component_divide(ga, gb),
                    "checked component matrix division");
    runner.quotient(m3::try_divide(a, T{6}), ga / T{6},
                    "checked matrix scalar division");
  } else {
    runner.matrix(m3::component_divide(a, b), test::component_divide(ga, gb),
                  "component matrix division");
    runner.matrix(a / T{6}, ga / T{6}, "matrix scalar division");
    auto value = a;
    value = m3::component_divide(value, b);
    runner.matrix(value, test::component_divide(ga, gb),
                  "component matrix division assignment");
    value = a;
    value = m3::component_divide(value, value);
    runner.matrix(value, test::component_divide(ga, ga),
                  "matrix self division alias");
    value = a;
    value /= value(0, 0);
    runner.matrix(value, ga / ga[0][0], "matrix scalar aliases element");

    auto denominators = b;
    denominators(N - 1, 0) = -T{0};
    auto expected = test::component_divide(ga, gb);
    expected[N - 1][0] = -std::numeric_limits<T>::infinity();
    runner.matrix(m3::component_divide(a, denominators), expected,
                  "one zero matrix divisor");
    value = a;
    value /= T{0};
    for (int c = 0; c < N; ++c)
      for (int r = 0; r < N; ++r)
        runner.check(value(c, r), std::numeric_limits<T>::infinity(),
                     "matrix /= +zero");
  }
}

template <Q Qualifier>
constexpr auto constant_operations() {
  m3::Vec<3, double, Qualifier> a{6.0, 12.0, 18.0};
  const m3::Vec<3, double, Qualifier> b{2.0, 3.0, 6.0};
  auto result = a / b;
  result /= 2.0;
  result *= 2.0;
  a /= a;
  m3::add_into(result, result, a);
  m3::subtract_into(result, result, a);
  m3::multiply_into(result, result, a);
  m3::divide_into(result, result, a);
  return result;
}

template <typename T, Q Qualifier>
void type() {
  vectors<1, T, Qualifier>();
  vectors<2, T, Qualifier>();
  vectors<3, T, Qualifier>();
  vectors<4, T, Qualifier>();
  matrices<2, T, Qualifier>();
  matrices<3, T, Qualifier>();
  matrices<4, T, Qualifier>();
}

template <Q Qualifier>
void qualifier() {
  type<int, Qualifier>();
  type<float, Qualifier>();
  type<double, Qualifier>();
  constexpr auto constant_result = constant_operations<Qualifier>();
  const glm::dvec3 ga{6.0, 12.0, 18.0}, gb{2.0, 3.0, 6.0};
  auto expected = ga / gb;
  expected /= 2.0;
  expected *= 2.0;
  const auto self = ga / ga;
  expected += self;
  expected -= self;
  expected *= self;
  expected /= self;
  runner.vector(constant_result, expected,
                "constexpr output and compound operations");
}

template <typename T>
constexpr bool division_api() {
  using V = m3::Vec<3, T>;
  if constexpr (std::floating_point<T>) {
    static_assert(requires(V &a, const V &b, T s) {
      { a / b } noexcept -> std::same_as<V>;
      { a / s } noexcept -> std::same_as<V>;
      { a /= b } noexcept -> std::same_as<V &>;
      { a /= s } noexcept -> std::same_as<V &>;
      { m3::divide_into(a, a, b) } noexcept -> std::same_as<V &>;
    });
  } else {
    static_assert(!requires(V &a) { a / a; });
    static_assert(!requires(V &a, T s) { a / s; });
    static_assert(!requires(V &a) { a /= a; });
    static_assert(!requires(V &a, T s) { a /= s; });
    static_assert(!requires(V &a) { m3::divide_into(a, a, a); });
  }
  if constexpr (std::integral<T> && !std::same_as<T, bool>) {
    using Result = std::expected<V, m3::DivideError>;
    static_assert(requires(V &out, const V &a, T s) {
      { m3::try_divide(a, a) } noexcept -> std::same_as<Result>;
      { m3::try_divide(a, s) } noexcept -> std::same_as<Result>;
      {
        m3::try_divide_into(out, a, a)
      } noexcept -> std::same_as<std::expected<void, m3::DivideError>>;
    });
  } else {
    static_assert(!requires(V &a) { m3::try_divide(a, a); });
    static_assert(!requires(V &a, T s) { m3::try_divide(a, s); });
    static_assert(!requires(V &a) { m3::try_divide_into(a, a, a); });
  }
  return true;
}

template <typename R>
[[nodiscard]]
constexpr bool has_error(const R &result, m3::DivideReason reason,
                         std::size_t component) {
  return !result && result.error().reason == reason &&
         result.error().component == component;
}

template <typename T>
constexpr bool zero_divisors() {
  using V = m3::Vec<3, T>;
  const V a{T{7}, T{5}, T{3}}, b{T{2}};
  const auto quotient = m3::try_divide(a, b);
  if (!quotient || *quotient != V{T{3}, T{2}, T{1}})
    return false;
  const auto zero = m3::DivideReason::zero_divisor;
  if (!has_error(m3::try_divide(a, T{0}), zero, 0))
    return false;
  for (std::size_t i = 0; i < 3; ++i) {
    V denominators = b;
    denominators[i] = 0;
    if (!has_error(m3::try_divide(a, denominators), zero, i))
      return false;
    V out{T{42}}, lhs = a, rhs = denominators;
    if (!has_error(m3::try_divide_into(out, a, denominators), zero, i) ||
        out != V{T{42}})
      return false;
    if (!has_error(m3::try_divide_into(lhs, lhs, rhs), zero, i) || lhs != a)
      return false;
    if (!has_error(m3::try_divide_into(rhs, lhs, rhs), zero, i) ||
        rhs != denominators)
      return false;
  }

  m3::Mat2<T> numerator{T{4}}, divisor;
  divisor[0] = m3::Vec<2, T>{T{2}};
  divisor[1] = m3::Vec<2, T>{T{0}, T{0}};
  return has_error(m3::try_component_divide(numerator, divisor), zero, 2) &&
         has_error(m3::try_divide(numerator, T{0}), zero, 0);
}

template <std::signed_integral T>
constexpr bool signed_quotient_range() {
  using V = m3::Vec<3, T>;
  const T min = std::numeric_limits<T>::min();
  const V a{T{-7}, min, T{1}};
  const auto reason = m3::DivideReason::quotient_out_of_range;
  const V divisor{T{3}, T{-1}, T{0}};
  V out = a;
  if (!has_error(m3::try_divide_into(out, out, divisor), reason, 1) || out != a)
    return false;
  if (!has_error(m3::try_divide(a, T{-1}), reason, 1))
    return false;
  const auto valid = m3::try_divide(a, V{T{2}, T{1}, T{-1}});
  if (!valid || *valid != V{T{-3}, min, T{-1}})
    return false;

  m3::Mat2<T> matrix, denominators;
  matrix(1, 1) = min;
  denominators[0] = m3::Vec<2, T>{T{1}};
  denominators[1] = m3::Vec<2, T>{T{1}, T{-1}};
  return has_error(m3::try_component_divide(matrix, denominators), reason, 3) &&
         has_error(m3::try_divide(matrix, T{-1}), reason, 3);
}

static_assert(division_api<bool>() && division_api<int>() &&
              division_api<unsigned>() && division_api<double>());
static_assert(zero_divisors<signed char>() &&
              zero_divisors<unsigned long long>());
static_assert(signed_quotient_range<signed char>() &&
              signed_quotient_range<short>());
static_assert(signed_quotient_range<int>() &&
              signed_quotient_range<long long>());

[[nodiscard]]
int policy(std::string_view kind) {
  if (kind == "vector-null")
    return test::expect_abort([] {
      const bool *ptr = nullptr;
      const m3::Vec<3, bool> value{ptr};
      (void)value;
    });
  if (kind == "matrix-null")
    return test::expect_abort([] {
      float *ptr = nullptr;
      const m3::Mat2<float> value{ptr};
      (void)value;
    });
  if (kind == "vector-bounds")
    return test::expect_abort([] {
      m3::Vec<3, double> value;
      volatile std::size_t index = 3;
      const volatile double observed = value[index];
      (void)observed;
    });
  if (kind == "matrix-column-bounds")
    return test::expect_abort([] {
      m3::Mat3<double> value;
      volatile std::size_t index = 3;
      const volatile double observed = value[index][0];
      (void)observed;
    });
  if (kind == "matrix-row-bounds")
    return test::expect_abort([] {
      m3::Mat3<double> value;
      volatile std::size_t index = 3;
      const volatile double observed = value(0, index);
      (void)observed;
    });
  if (kind == "vector-negate-min")
    return test::expect_abort([] {
      m3::Vec<1, int> value{std::numeric_limits<int>::lowest()};
      value = -value;
      const volatile int observed = value[0];
      (void)observed;
    });
  return 2;
}

static_assert(!std::is_constructible_v<m3::Vec<2, int>, m3::Vec<3, int>>);
static_assert(sizeof(m3::Vec<3, float>) ==
              sizeof(glm::vec<3, float, glm::packed_highp>));

} // namespace

int main(int argc, char *argv[]) {
  if (argc == 3 && std::string_view{argv[1]} == "--policy")
    return policy(argv[2]);
  if (argc != 1)
    return 2;
  qualifier<Q::aligned_none>();
  qualifier<Q::aligned_low>();
  qualifier<Q::aligned_medium>();
  qualifier<Q::aligned_high>();
  return runner.finish("Division/output GLM reference tests");
}
