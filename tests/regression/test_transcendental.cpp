import std;
import m3;
import m3.test.glm;

namespace
{

using test::Q;
test::Runner runner;

template <int L, typename T, Q Qualifier>
void functions()
{
  using G = test::GVec<L, T>;
  for (int sample = 0; sample < 12; ++sample)
  {
    G ga{T{0}}, gu{T{0}}, gp{T{1}}, ge{T{0}}, gy{T{1}}, gx{T{1}};
    for (int i = 0; i < L; ++i)
    {
      const int index = (sample + i) % 8;
      ga[i] = static_cast<T>(index - 4) / T{4};
      gu[i] = static_cast<T>(index - 4) / T{4};
      gp[i] = static_cast<T>(index + 1) / T{4};
      ge[i] = static_cast<T>(index - 3) / T{2};
      gy[i] = index % 2 == 0 ? gp[i] : -gp[i];
      const T magnitude = static_cast<T>(8 - index) / T{4};
      gx[i] = index % 3 == 0 ? -magnitude : magnitude;
    }
    const auto a = test::as_m3<Qualifier>(ga), u = test::as_m3<Qualifier>(gu);
    const auto p = test::as_m3<Qualifier>(gp), e = test::as_m3<Qualifier>(ge);
    const auto y = test::as_m3<Qualifier>(gy), x = test::as_m3<Qualifier>(gx);
    runner.vector(m3::sin(a), glm::sin(ga), "sin vector");
    runner.vector(m3::cos(a), glm::cos(ga), "cos vector");
    runner.vector(m3::tan(a), glm::tan(ga), "tan vector");
    runner.vector(m3::asin(u), glm::asin(gu), "asin vector");
    runner.vector(m3::acos(u), glm::acos(gu), "acos vector");
    runner.vector(m3::atan(a), glm::atan(ga), "atan vector");
    runner.vector(m3::atan2(y, x), glm::atan(gy, gx), "atan2 vector uses GLM atan(y,x)");
    runner.vector(m3::pow(p, e), glm::pow(gp, ge), "pow vector");
    runner.vector(m3::exp(a), glm::exp(ga), "exp vector");
    runner.vector(m3::exp2(e), glm::exp2(ge), "exp2 vector");
    runner.vector(m3::log(p), glm::log(gp), "log vector");
    runner.vector(m3::log2(p), glm::log2(gp), "log2 vector");
    runner.vector(m3::sqrt(p), glm::sqrt(gp), "sqrt vector");
    runner.vector(m3::inversesqrt(p), glm::inversesqrt(gp), "inversesqrt vector");
    if constexpr (!std::is_same_v<T, long double>)
    {
      runner.vector(m3::radians(a), glm::radians(ga), "radians vector");
      runner.vector(m3::degrees(a), glm::degrees(ga), "degrees vector");
    }
    for (int i = 0; i < L; ++i)
    {
      runner.check(m3::sin(a[i]), glm::sin(ga[i]), "sin scalar");
      runner.check(m3::cos(a[i]), glm::cos(ga[i]), "cos scalar");
      runner.check(m3::tan(a[i]), glm::tan(ga[i]), "tan scalar");
      runner.check(m3::asin(u[i]), glm::asin(gu[i]), "asin scalar");
      runner.check(m3::acos(u[i]), glm::acos(gu[i]), "acos scalar");
      runner.check(m3::atan(a[i]), glm::atan(ga[i]), "atan scalar");
      runner.check(m3::atan2(y[i], x[i]), glm::atan(gy[i], gx[i]), "atan2 scalar");
      runner.check(m3::pow(p[i], e[i]), glm::pow(gp[i], ge[i]), "pow scalar");
      runner.check(m3::exp(a[i]), glm::exp(ga[i]), "exp scalar");
      runner.check(m3::exp2(e[i]), glm::exp2(ge[i]), "exp2 scalar");
      runner.check(m3::log(p[i]), glm::log(gp[i]), "log scalar");
      runner.check(m3::log2(p[i]), glm::log2(gp[i]), "log2 scalar");
      runner.check(m3::sqrt(p[i]), glm::sqrt(gp[i]), "sqrt scalar");
      runner.check(m3::inversesqrt(p[i]), glm::inversesqrt(gp[i]), "inversesqrt scalar");
      if constexpr (std::is_same_v<T, long double>)
      {
        // This GLM version's angle-conversion coefficients are double literals.
        runner.check(
          static_cast<double>(m3::radians(a[i])),
          glm::radians(static_cast<double>(ga[i])),
          "long double radians at GLM coefficient precision");
        runner.check(
          static_cast<double>(m3::degrees(a[i])),
          glm::degrees(static_cast<double>(ga[i])),
          "long double degrees at GLM coefficient precision");
      }
      else
      {
        runner.check(m3::radians(a[i]), glm::radians(ga[i]), "radians scalar");
        runner.check(m3::degrees(a[i]), glm::degrees(ga[i]), "degrees scalar");
      }
    }
  }
  const auto context = runner.with_context(test::case_type<T>(L, Qualifier));
  constexpr T pi = static_cast<T>(0x1.921fb54442d18469898cc51701b839a2p+1L);
  runner.check(m3::atan2(T{1}, T{0}), pi / T{2}, "positive y axis");
  runner.check(m3::atan2(-T{1}, T{0}), -pi / T{2}, "negative y axis");
  runner.check(m3::asin(T{1}), pi / T{2}, "asin upper endpoint");
  runner.check(m3::acos(T{1}), T{0}, "acos upper endpoint");
  runner.check(m3::sqrt(T{0}), T{0}, "sqrt zero");
  if constexpr (std::numeric_limits<T>::is_iec559)
  {
    runner.truth(std::isnan(m3::sqrt(-T{1})), "negative square root");
    runner.check(m3::log(T{0}), -std::numeric_limits<T>::infinity(), "log zero");
    runner.truth(std::isnan(m3::asin(std::nextafter(T{1}, T{2}))), "asin above one");
  }
  using V = m3::Vec<L, T, Qualifier>;
  const auto angles = m3::radians(V{T{180}});
  const auto degrees = m3::degrees(V{pi});
  for (int i = 0; i < L; ++i)
  {
    runner.check(angles[i], pi, "half-turn in radians");
    runner.check(degrees[i], T{180}, "half-turn in degrees");
  }
  const T zero = T{0}, negative_zero = -zero;
  runner
    .check(m3::atan2(zero, T{-1}), glm::atan(zero, T{-1}), "atan2 positive-zero quadrant", true);
  runner.check(
    m3::atan2(negative_zero, T{-1}),
    glm::atan(negative_zero, T{-1}),
    "atan2 negative-zero quadrant",
    true);
  runner.check(
    m3::atan2(negative_zero, T{1}),
    glm::atan(negative_zero, T{1}),
    "atan2 signed zero",
    true);
  runner.vector(
    m3::atan2(V{negative_zero}, V{T{1}}),
    G{negative_zero},
    "atan2 vector signed zero",
    true);
  runner.vector(m3::atan2(V{zero}, V{T{-1}}), G{pi}, "atan2 vector positive-zero quadrant");
  runner.vector(
    m3::atan2(V{negative_zero}, V{T{-1}}),
    G{-pi},
    "atan2 vector negative-zero quadrant");
  runner.vector(m3::pow(V{T{-2}}, V{T{3}}), G{T{-8}}, "pow vector negative base and odd exponent");
  runner.vector(m3::sqrt(V{negative_zero}), G{negative_zero}, "sqrt vector signed zero", true);

  constexpr T inf = std::numeric_limits<T>::infinity();
  constexpr T nan = std::numeric_limits<T>::quiet_NaN();
  static_assert(m3::inversesqrt(T{0}) == inf && m3::inversesqrt(-T{0}) == -inf);
  static_assert(std::isnan(m3::inversesqrt(T{-1})) && m3::inversesqrt(inf) == T{0});
  const T inputs[] = {zero, negative_zero, inf, -inf, nan, T{-1}, T{4}};
  const T expected[] = {inf, -inf, zero, nan, nan, nan, T{0.5}};
  for (int sample = 0; sample < 7; ++sample)
  {
    V input{T{4}};
    input[0] = inputs[sample];
    const V result = m3::inversesqrt(input);
    runner.check(
      m3::inversesqrt(inputs[sample]),
      expected[sample],
      "inversesqrt scalar boundary",
      true);
    runner.check(result[0], expected[sample], "inversesqrt vector boundary", true);
    for (int i = 1; i < L; ++i)
      runner.truth(result[i] == T{0.5}, "inversesqrt unaffected lane");
  }
}

template <typename T, Q Qualifier>
void type()
{
  functions<1, T, Qualifier>();
  functions<2, T, Qualifier>();
  functions<3, T, Qualifier>();
  functions<4, T, Qualifier>();
}

template <typename T>
void near_zero()
{
  // The first correction to sin(x) and atan(x) is O(x^3). At epsilon it
  // is smaller than half an ulp. Allow one adjacent result on either side.
  constexpr T small = std::numeric_limits<T>::epsilon();
  for (T x : {-small, small})
  {
    const T low = std::nextafter(x, T{-1});
    const T high = std::nextafter(x, T{1});
    const T sine = m3::sin(x), angle = m3::atan(x);
    runner.truth(low <= sine && sine <= high, "sin near zero within one ulp");
    runner.truth(low <= angle && angle <= high, "atan near zero within one ulp");
  }
  runner.truth(
    m3::sqrt(T{0x1p-80}) == T{0x1p-40} && m3::inversesqrt(T{0x1p80}) == T{0x1p-40},
    "exact tiny roots of powers of two");
}

template <Q Qualifier>
void qualifier()
{
  type<float, Qualifier>();
  type<double, Qualifier>();
  type<long double, Qualifier>();
}

} // namespace

int main()
{
  near_zero<float>();
  near_zero<double>();
  near_zero<long double>();
  qualifier<Q::aligned_none>();
  qualifier<Q::aligned_low>();
  qualifier<Q::aligned_medium>();
  qualifier<Q::aligned_high>();
  return runner.finish("Transcendental GLM reference");
}
