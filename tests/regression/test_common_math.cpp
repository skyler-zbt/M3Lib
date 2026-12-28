import std;
import m3;
import m3.test.glm;

namespace
{

using test::Q;
test::Runner runner;

constexpr auto wide_max = std::numeric_limits<std::int64_t>::max();
static_assert(m3::mix(wide_max, wide_max, std::int64_t{3}) == wide_max);
constexpr auto mixed = m3::lerp(m3::Vec<2, short>{2, -2}, m3::Vec<2, short>{5, 1}, short{2});
static_assert(mixed[0] == 8 && mixed[1] == 4);
static_assert(m3::mix(false, true, true) && !m3::mix(false, true, false));
static_assert(m3::abs(static_cast<signed char>(-127)) == 127);
static_assert(
  m3::abs(std::numeric_limits<signed char>::lowest()) == std::numeric_limits<signed char>::max());
static_assert(!std::signbit(m3::abs(-0.f)));
static_assert(std::signbit(m3::min(-0.f, 0.f)) && !std::signbit(m3::max(0.f, -0.f)));
constexpr float qnan = std::numeric_limits<float>::quiet_NaN();
static_assert(std::isnan(m3::min(0.f, qnan)) && std::isnan(m3::max(qnan, 0.f)));
static_assert(std::isnan(m3::clamp(qnan, 1.f, 0.f)) && std::isnan(m3::clamp(1.f, 0.f, qnan)));
static_assert(std::isnan(m3::mod(qnan, 0.f)) && std::isnan(m3::mod(1.f, -0.f)));
static_assert(std::isnan(m3::step(qnan, 0.f)) && std::isnan(m3::smoothstep(1.f, 1.f, qnan)));
static_assert(m3::step(0.5f, 0.5f) == 1.f);
static_assert(m3::smoothstep(0.f, 1.f, 0.5f) == 0.5f);
static_assert(m3::smoothstep<const float>(0.f, 1.f, 0.25f) == 0.15625f);
static_assert(m3::smoothstep(0.f, std::numeric_limits<float>::min(), 8.f) == 1.f);
static_assert(
  m3::smoothstep(0.f, std::numeric_limits<float>::min(), m3::vec2{-8.f, 8.f}) ==
  m3::vec2{0.f, 1.f});
static_assert(
  m3::smoothstep(-std::numeric_limits<double>::max(), std::numeric_limits<double>::max(), 0.) ==
  0.5);
constexpr m3::vec3 samples{0.f, 2.f, 4.f};
static_assert(m3::step(2.f, samples) == m3::vec3{0.f, 1.f, 1.f});
static_assert(m3::smoothstep(1.f, 3.f, samples) == m3::vec3{0.f, 0.5f, 1.f});
static_assert(m3::smoothstep(3.f, 1.f, samples) == m3::vec3{1.f, 0.5f, 0.f});
static_assert(m3::smoothstep(2.f, 2.f, samples) == m3::vec3{0.f, 1.f, 1.f});
static_assert(m3::clamp(samples, 1.f, 3.f) == m3::vec3{1.f, 2.f, 3.f});
static_assert(m3::clamp(samples, 3.f, 1.f) == m3::vec3{1.f, 2.f, 3.f});

template <int L, typename T, Q Qualifier>
void floating()
{
  using G = test::GVec<L, T>;
  constexpr T values[] = {T{-3.5}, T{-2}, T{-1.25}, T{-0.0}, T{0}, T{0.25}, T{1.5}, T{2}, T{3.75}};
  constexpr T divisors[] = {T{-2}, T{-0.5}, T{0.5}, T{2}};
  for (int sample = 0; sample < 9; ++sample)
  {
    G gx{T{0}}, gy{T{0}}, gd{T{1}};
    for (int i = 0; i < L; ++i)
    {
      gx[i] = values[(sample + i) % 9];
      gy[i] = values[(sample + 2 * i + 3) % 9];
      gd[i] = divisors[(sample + i) % 4];
    }
    const auto x = test::as_m3<Qualifier>(gx);
    const auto y = test::as_m3<Qualifier>(gy);
    const auto d = test::as_m3<Qualifier>(gd);
    runner.vector(m3::abs(x), glm::abs(gx), "abs vector");
    runner.vector(m3::sign(x), glm::sign(gx), "sign vector");
    runner.vector(m3::floor(x), glm::floor(gx), "floor vector");
    runner.vector(m3::ceil(x), glm::ceil(gx), "ceil vector");
    runner.vector(m3::fract(x), glm::fract(gx), "fract vector");
    runner.vector(m3::clamp(x, T{-1}, T{2}), glm::clamp(gx, T{-1}, T{2}), "clamp vector");
    runner.vector(m3::min(x, y), glm::min(gx, gy), "min vector");
    runner.vector(m3::max(x, y), glm::max(gx, gy), "max vector");
    runner.vector(m3::min(x, T{1}), glm::min(gx, T{1}), "min scalar bound");
    runner.vector(m3::max(x, T{1}), glm::max(gx, T{1}), "max scalar bound");
    runner.vector(m3::mod(x, d), glm::mod(gx, gd), "mod vector");
    runner.vector(m3::mod(x, T{2}), glm::mod(gx, T{2}), "mod scalar divisor");
    runner.vector(m3::step(T{0}, x), glm::step(T{0}, gx), "step vector");
    runner.vector(
      m3::smoothstep(T{-2}, T{2}, x),
      glm::smoothstep(T{-2}, T{2}, gx),
      "smoothstep vector");
    for (int i = 0; i < L; ++i)
    {
      runner.check(m3::abs(x[i]), glm::abs(gx[i]), "abs scalar");
      runner.check(m3::sign(x[i]), glm::sign(gx[i]), "sign scalar");
      runner.check(m3::floor(x[i]), glm::floor(gx[i]), "floor scalar");
      runner.check(m3::ceil(x[i]), glm::ceil(gx[i]), "ceil scalar");
      runner.check(m3::fract(x[i]), glm::fract(gx[i]), "fract scalar");
      runner.check(m3::clamp(x[i], T{-1}, T{2}), glm::clamp(gx[i], T{-1}, T{2}), "clamp scalar");
      runner.check(m3::min(x[i], y[i]), glm::min(gx[i], gy[i]), "min scalar");
      runner.check(m3::max(x[i], y[i]), glm::max(gx[i], gy[i]), "max scalar");
      runner.check(m3::mod(x[i], d[i]), glm::mod(gx[i], gd[i]), "mod scalar");
      runner.check(m3::step(T{0}, x[i]), glm::step(T{0}, gx[i]), "step scalar");
      runner.check(
        m3::smoothstep(T{-2}, T{2}, x[i]),
        glm::smoothstep(T{-2}, T{2}, gx[i]),
        "smoothstep scalar");
    }
    for (T factor : {T{-0.5}, T{0}, T{0.25}, T{0.5}, T{1}, T{1.5}})
    {
      const auto expected = glm::mix(gx, gy, factor);
      runner.vector(m3::mix(x, y, factor), expected, "mix vector");
      runner.vector(m3::lerp(x, y, factor), expected, "lerp vector uses GLM mix");
      for (int i = 0; i < L; ++i)
      {
        runner.check(m3::mix(x[i], y[i], factor), glm::mix(gx[i], gy[i], factor), "mix scalar");
        runner.check(m3::lerp(x[i], y[i], factor), glm::mix(gx[i], gy[i], factor), "lerp scalar");
      }
    }
  }
  // Opposite zero signs are ordered independently of operand order.
  for (T y : {T{0}, -T{0}})
  {
    const auto x = test::as_m3<Qualifier>(G{-y});
    const auto bound = test::as_m3<Qualifier>(G{y});
    runner.check(m3::abs(-y), T{0}, "abs signed zero", true);
    runner.vector(m3::abs(x), G{T{0}}, "abs vector signed zero", true);
    runner.check(m3::min(-y, y), -T{0}, "min signed tie", true);
    runner.check(m3::max(-y, y), T{0}, "max signed tie", true);
    runner.check(m3::min(y, y), y, "min identical zeros", true);
    runner.check(m3::max(y, y), y, "max identical zeros", true);
    runner.vector(m3::min(x, bound), G{-T{0}}, "min vector signed tie", true);
    runner.vector(m3::max(x, bound), G{T{0}}, "max vector signed tie", true);
    runner.vector(m3::min(x, y), G{-T{0}}, "min scalar bound signed tie", true);
    runner.vector(m3::max(x, y), G{T{0}}, "max scalar bound signed tie", true);
    runner.check(m3::clamp(T{-1}, y, -y), -T{0}, "clamp lower zero", true);
    runner.check(m3::clamp(T{1}, y, -y), T{0}, "clamp upper zero", true);
    runner.check(m3::clamp(-y, y, T{1}), -y, "clamp retains input zero", true);
    runner.vector(m3::clamp(x, y, T{1}), G{-y}, "clamp vector zero", true);
    for (T weight : {T{0}, T{1}, std::numeric_limits<T>::max()})
    {
      runner.check(m3::mix(-y, y, weight), -y, "mix equal zero endpoints", true);
      runner.vector(m3::lerp(x, bound, weight), G{-y}, "lerp equal zero endpoints", true);
    }
  }
  const T constant_mod = m3::mod(T{1}, static_cast<T>(0.1));
  volatile T runtime_one = T{1}, runtime_tenth = static_cast<T>(0.1);
  runner.check(constant_mod, glm::mod(T{1}, static_cast<T>(0.1)), "constant input mod GLM");
  runner.check(
    m3::mod(static_cast<T>(runtime_one), static_cast<T>(runtime_tenth)),
    glm::mod(T{1}, static_cast<T>(0.1)),
    "runtime mod GLM");

  // Widen GLM's own functions, rather than duplicating their formulas.
  if constexpr (std::numeric_limits<long double>::max_exponent >
                2 * std::numeric_limits<T>::max_exponent)
  {
    const T largest = std::numeric_limits<T>::max();
    const T half = largest / T{2};
    const long double wide = largest;
    for (T input : {-largest, -half, T{0}, half, largest})
    {
      const auto x = test::as_m3<Qualifier>(G{input});
      runner.vector(
        m3::smoothstep(-largest, largest, x),
        glm::smoothstep(-wide, wide, test::GVec<L, long double>{input}),
        "wide smoothstep GLM long double");
      runner.check(
        m3::smoothstep(-largest, largest, input),
        glm::smoothstep(-wide, wide, static_cast<long double>(input)),
        "wide smoothstep scalar GLM long double");
    }
    for (T input : {-largest, largest})
    {
      for (T divisor : {T{-0.25}, T{0.25}})
      {
        const auto x = test::as_m3<Qualifier>(G{input});
        const auto d = test::as_m3<Qualifier>(G{divisor});
        const auto expected =
          glm::mod(test::GVec<L, long double>{input}, test::GVec<L, long double>{divisor});
        runner.vector(m3::mod(x, d), expected, "wide mod vector GLM long double");
        runner.vector(m3::mod(x, divisor), expected, "wide mod scalar divisor GLM long double");
        runner.check(
          m3::mod(input, divisor),
          glm::mod(static_cast<long double>(input), static_cast<long double>(divisor)),
          "wide mod scalar GLM long double");
      }
    }
    const T divisor = largest * T{0.75};
    runner.check(
      m3::mod(-largest, divisor),
      glm::mod(-wide, static_cast<long double>(divisor)),
      "mod product range GLM long double");
    const T ulp =
      std::ldexp(T{1}, std::numeric_limits<T>::max_exponent - std::numeric_limits<T>::digits);
    const T edge0 = T{-1.5} * ulp;
    const T edge1 = largest - ulp;
    const T input = edge1 / T{2};
    runner.check(
      m3::smoothstep(edge0, edge1, input),
      glm::smoothstep(
        static_cast<long double>(edge0),
        static_cast<long double>(edge1),
        static_cast<long double>(input)),
      "smoothstep threshold tie GLM long double");
    const T constant_wide =
      m3::smoothstep(-std::numeric_limits<T>::max(), std::numeric_limits<T>::max(), T{0});
    const T constant_remainder = m3::mod(std::numeric_limits<T>::max(), T{0.25});
    runner.check(
      constant_wide,
      glm::smoothstep(-wide, wide, 0.0L),
      "constant input wide smoothstep GLM");
    runner.check(constant_remainder, glm::mod(wide, 0.25L), "constant input wide mod GLM");
  }
  else if constexpr (L == 1 && Qualifier == Q::aligned_none)
  {
    std::println(
      "SKIP wide common functions: long double exponent range is "
      "insufficient");
  }
}

template <int L, typename T, Q Qualifier>
void special_values()
{
  using V = m3::Vec<L, T, Qualifier>;
  constexpr T nan = std::numeric_limits<T>::quiet_NaN();
  constexpr T inf = std::numeric_limits<T>::infinity();
  const auto context = runner.with_context(test::case_type<T>(L, Qualifier));
  V x{T{0.25}}, y{T{1}};
  x[0] = nan;
  y[L - 1] = -T{0};
  const auto low = m3::min(x, y);
  const auto high = m3::max(y, x);
  const auto clamped = m3::clamp(x, T{1}, T{0});
  const auto stepped = m3::step(T{0}, x);
  const auto reverse = m3::smoothstep(T{1}, T{0}, x);
  const auto equal = m3::smoothstep(T{0}, T{0}, x);
  const auto residue = m3::mod(x, y);
  for (int i = 0; i < L; ++i)
  {
    const bool invalid = i == 0;
    runner.check(low[i], invalid ? nan : i == L - 1 ? -T{0} : T{0.25}, "min mixed lanes", true);
    runner.check(high[i], invalid ? nan : i == L - 1 ? T{0.25} : T{1}, "max mixed lanes");
    runner.check(clamped[i], invalid ? nan : T{0.25}, "clamp mixed lanes");
    runner.check(stepped[i], invalid ? nan : T{1}, "step mixed lanes");
    runner.check(reverse[i], invalid ? nan : T{0.84375}, "reverse smoothstep mixed lanes");
    runner.check(equal[i], invalid ? nan : T{1}, "equal smoothstep mixed lanes");
    runner.check(residue[i], invalid || i == L - 1 ? nan : T{0.25}, "mod mixed lanes");
  }
  for (const auto &result :
       {m3::min(x, nan),
        m3::max(x, nan),
        m3::clamp(x, nan, T{1}),
        m3::clamp(x, T{1}, nan),
        m3::step(nan, x),
        m3::mod(x, T{0}),
        m3::smoothstep(nan, T{1}, x),
        m3::smoothstep(T{1}, nan, x),
        m3::smoothstep(-inf, T{0}, x),
        m3::smoothstep(T{0}, inf, x)})
  {
    for (int i = 0; i < L; ++i)
      runner.truth(std::isnan(result[i]), "invalid shared parameter affects all lanes");
  }
}

template <int L, typename T, Q Qualifier>
void integral()
{
  test::GVec<L, T> gx{T{0}}, gy{T{0}};
  for (int i = 0; i < L; ++i)
  {
    gx[i] = static_cast<T>(std::is_signed_v<T> ? i - 2 : i);
    gy[i] = static_cast<T>(i + 3);
  }
  const auto x = test::as_m3<Qualifier>(gx);
  const auto y = test::as_m3<Qualifier>(gy);
  const auto wide_x = test::as_glm<long double>(x);
  const auto wide_y = test::as_glm<long double>(y);
  runner.vector(m3::abs(x), glm::abs(wide_x), "integer abs GLM widened");
  runner.vector(m3::sign(x), glm::sign(wide_x), "integer sign GLM widened");
  runner.vector(m3::min(x, y), glm::min(gx, gy), "integer min GLM");
  runner.vector(m3::max(x, y), glm::max(gx, gy), "integer max GLM");
  runner.vector(m3::clamp(x, T{0}, T{2}), glm::clamp(gx, T{0}, T{2}), "integer clamp GLM");
  runner.vector(
    m3::mix(x, y, T{0}),
    glm::mix(wide_x, wide_y, 0.0L),
    "integer mix extension GLM widened");
  runner.vector(
    m3::lerp(x, y, T{1}),
    glm::mix(wide_x, wide_y, 1.0L),
    "integer lerp extension GLM widened");
  for (int i = 0; i < L; ++i)
  {
    runner.check(m3::abs(x[i]), glm::abs(wide_x[i]), "integer scalar abs GLM");
    runner.check(m3::sign(x[i]), glm::sign(wide_x[i]), "integer scalar sign GLM");
    runner.check(
      m3::clamp(x[i], T{0}, T{2}),
      glm::clamp(gx[i], T{0}, T{2}),
      "integer scalar clamp GLM");
  }
}

template <int L, Q Qualifier>
void dimension()
{
  floating<L, float, Qualifier>();
  floating<L, double, Qualifier>();
  special_values<L, float, Qualifier>();
  special_values<L, double, Qualifier>();
  special_values<L, long double, Qualifier>();
  integral<L, int, Qualifier>();
  integral<L, unsigned, Qualifier>();
}

template <std::signed_integral T, Q Qualifier>
void check_abs_limits()
{
  using V = m3::Vec<2, T, Qualifier>;
  constexpr T low = std::numeric_limits<T>::lowest();
  constexpr T high = std::numeric_limits<T>::max();
  static_assert(m3::abs(low) == high);
  static_assert(m3::abs(V{low, static_cast<T>(-high)}) == V{high, high});

  const volatile T minimum = low;
  const V v{T{1}, T(minimum)};
  const auto context = runner.with_context(test::case_type<T>(2, Qualifier));
  runner.truth(m3::abs(minimum) == high, "abs of signed minimum saturates");
  runner.truth(m3::abs(v) == V{T{1}, high}, "abs saturates only the affected lane");
  runner.truth(m3::abs(-v) == m3::abs(v), "abs is invariant under low-bit negation");
}

template <Q Qualifier>
void qualifier()
{
  check_abs_limits<signed char, Qualifier>();
  check_abs_limits<short, Qualifier>();
  check_abs_limits<int, Qualifier>();
  check_abs_limits<std::int64_t, Qualifier>();
  dimension<1, Qualifier>();
  dimension<2, Qualifier>();
  dimension<3, Qualifier>();
  dimension<4, Qualifier>();
}

template <typename T>
void floating_limits()
{
  constexpr T large = std::numeric_limits<T>::max();
  constexpr T small = std::numeric_limits<T>::min();
  constexpr T tiny = std::numeric_limits<T>::denorm_min();
  constexpr T nan = std::numeric_limits<T>::quiet_NaN();
  constexpr T inf = std::numeric_limits<T>::infinity();
  for (T nonfinite : {-inf, inf, nan})
  {
    runner.truth(std::isnan(m3::fract(nonfinite)), "non-finite fract");
    runner.truth(
      std::isnan(m3::mod(nonfinite, T{1})) && std::isnan(m3::mod(T{1}, nonfinite)),
      "non-finite mod");
    runner.truth(
      std::isnan(m3::smoothstep(nonfinite, nonfinite, T{0})),
      "non-finite endpoints override equality");
  }
  runner.truth(std::isnan(m3::sign(nan)) && std::isnan(m3::abs(nan)), "NaN sign and abs");
  runner.truth(
    m3::min(-inf, T{1}) == -inf && m3::max(T{1}, inf) == inf && m3::clamp(inf, inf, -inf) == inf &&
      m3::step(inf, inf) == T{1},
    "ordered infinities");
  runner.truth(
    m3::smoothstep(T{0}, T{1}, -inf) == T{0} && m3::smoothstep(T{0}, T{1}, inf) == T{1} &&
      m3::smoothstep(T{1}, T{0}, -inf) == T{1} && m3::smoothstep(T{1}, T{0}, inf) == T{0},
    "infinite samples at finite endpoints");
  runner.truth(
    m3::smoothstep(T{1}, T{1}, T{1}) == T{1} && m3::smoothstep(T{1}, T{1}, T{0}) == T{0} &&
      std::isnan(m3::smoothstep(T{1}, T{1}, nan)),
    "equal endpoints select step");
  const T x = T{-5};
  runner.truth(
    m3::mod<const T>(x, T{3}) == T{1} && m3::mod(x, T{3}) == T{1} &&
      m3::smoothstep<const T>(T{-6}, T{-2}, x) == T{0.15625},
    "explicit const floating arguments and deduction");
  // The quotient overflows for these powers of two. The exact remainder is 0.
  runner.truth(
    m3::mod<const T>(T{8}, small) == T{0} && m3::mod(T{-8}, tiny) == T{0},
    "mod quotient overflow");
  // The quotient rounds down to -2. Forming -2 * divisor would overflow.
  constexpr T divisor = large * T{0.75};
  constexpr T residue = divisor - (large - divisor);
  runner.truth(
    m3::mod<const T>(-large, divisor) == residue && m3::mod(large, -divisor) == -residue,
    "mod product overflow and sign correction");
  constexpr bool has_fmod =
    requires { typename std::bool_constant<(std::fmod(T{8}, small) == T{0})>; };
  constexpr bool has_floor =
    requires { typename std::bool_constant<(std::floor(T{-1.5}) == T{-2})>; };
  constexpr bool has_abs = requires { typename std::bool_constant<(std::abs(T{-1}) == T{1})>; };
  // The quotient guard returns before floor. Only the product guard needs it.
  constexpr bool can_reduce = has_fmod && has_abs;
  if constexpr (can_reduce)
    static_assert(m3::mod<const T>(T{8}, small) == T{0});
  if constexpr (can_reduce && has_floor)
  {
    static_assert(m3::mod<const T>(-large, divisor) == residue);
  }
  else
  {
    constexpr auto type = std::same_as<T, float>    ? "float"
                          : std::same_as<T, double> ? "double"
                                                    : "long double";
    std::println(
      "SKIP constexpr mod ({}): {}, fmod={}, floor={}, abs={}",
      type,
      can_reduce ? "1 assertion" : "2 assertions",
      has_fmod,
      has_floor,
      has_abs);
  }
  const m3::Vec<4, T> input{-large, T{0}, tiny, large};
  runner.truth(
    m3::smoothstep(T{0}, tiny, input) == m3::Vec<4, T>{T{0}, T{0}, T{1}, T{1}},
    "narrowest smoothstep interval");
  runner.truth(
    m3::smoothstep(tiny, T{0}, input) == m3::Vec<4, T>{T{1}, T{1}, T{0}, T{0}},
    "narrowest reversed smoothstep interval");
  // At t = 2^-20 the cubic is exactly representable in binary32 and binary64.
  runner.truth(
    m3::smoothstep(T{0}, T{1}, T{0x1p-20}) == T{0x1.7ffffp-39},
    "tiny nonzero smoothstep result");
  runner.truth(
    m3::smoothstep(T{0}, T{-1}, -T{0x1p-20}) == T{0x1.7ffffp-39},
    "tiny nonzero reversed smoothstep result");
  const m3::Vec<4, T> wide{-large, -large / 2, large / 2, large};
  runner.truth(
    m3::smoothstep(-large, large, wide) == m3::Vec<4, T>{T{0}, T{0.15625}, T{0.84375}, T{1}},
    "scaled smoothstep endpoints and quarter points");
  runner.truth(
    m3::smoothstep(large, -large, wide) == m3::Vec<4, T>{T{1}, T{0.84375}, T{0.15625}, T{0}},
    "scaled reversed smoothstep endpoints and quarter points");
}

template <typename T>
void interpolation_limits()
{
  constexpr T tiny = std::numeric_limits<T>::denorm_min();
  constexpr T large = std::numeric_limits<T>::max();
  const m3::Vec<2, T> constants{tiny, large};
  for (T a : {T{-1}, T{0}, T{0.5}, T{1}, T{2}})
  {
    runner.truth(
      m3::mix(tiny, tiny, a) == tiny && m3::lerp(large, large, a) == large,
      "equal scalar endpoints stay constant");
    const auto mixed = m3::mix(constants, constants, a);
    const auto lerped = m3::lerp(constants, constants, a);
    runner.truth(
      mixed[0] == tiny && mixed[1] == large && lerped[0] == tiny && lerped[1] == large,
      "equal vector endpoints stay constant");
  }
  runner.truth(
    m3::mix(-large, large, T{0}) == -large && m3::lerp(-large, large, T{1}) == large &&
      m3::mix(-large, large, T{0.5}) == T{0},
    "opposite endpoints and midpoint");
}

} // namespace

int main(int argc, char **)
{
  if (argc != 1)
    return 2;

  runner.truth(m3::clamp(0, 1, -1) == 0, "reversed scalar clamp");
  runner.truth(m3::clamp(m3::ivec2{0, 0}, 1, -1) == m3::ivec2{0, 0}, "reversed vector clamp");
  runner.truth(m3::clamp(m3::ivec2{-2, 2}, 1, 1) == m3::ivec2{1, 1}, "equal integer bounds");

  // At float precision 3 * floor(2^25 / 3) rounds back to 2^25.
  volatile float input = 0x1p25f;
  const float value = input;
  runner.relative(m3::mod(value, 3.0f), 0.0f, "mod(2^25, 3)");
  const auto residues = m3::mod(m3::Vec<2, float>{value, 5.0f}, 3.0f);
  runner.relative(residues[0], 0.0f, "mod([2^25,5], 3) lane 0");
  runner.truth(residues[1] == 2.0f, "mod([2^25,5], 3) lane 1");
  const float limit = std::numeric_limits<float>::max();
  const float below = std::nextafter(limit, 0.0f);
  runner.truth(
    m3::mod(limit, 11.f) == 9.f && m3::mod(limit, -11.f) == -2.f && m3::mod(-limit, 11.f) == 2.f,
    "mod uses sign-corrected fmod at the product limit");
  runner.truth(
    m3::mod(below, 11.f) == 0.f && m3::mod(below, -11.f) == 0.f,
    "mod rounds the product below the fallback threshold");
  interpolation_limits<float>();
  interpolation_limits<double>();
  floating_limits<float>();
  floating_limits<double>();
  floating_limits<long double>();
  qualifier<Q::aligned_none>();
  qualifier<Q::aligned_low>();
  qualifier<Q::aligned_medium>();
  qualifier<Q::aligned_high>();
  return runner.finish("Common math GLM reference");
}
