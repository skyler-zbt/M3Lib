import std;
import m3;
import m3.test.glm;

namespace {

using test::Q;
test::Runner runner;

constexpr auto int_max = std::numeric_limits<int>::max();
static_assert(m3::dot(m3::Vec<3, int>{int_max, 2, int_max},
                      m3::Vec<3, int>{1, 1, -1}) == 2);
constexpr auto wide_max = std::numeric_limits<std::int64_t>::max();
static_assert(m3::dot(m3::Vec<3, std::int64_t>{wide_max, wide_max, 1},
                      m3::Vec<3, std::int64_t>{wide_max, -wide_max, 1}) == 1);
// Consecutive integers satisfy n*n - (n-1)*(n+1) == 1.
constexpr auto cross16 = m3::cross(m3::Vec<3, std::uint16_t>{65534, 65533, 0},
                                   m3::Vec<3, std::uint16_t>{65535, 65534, 0});
static_assert(cross16[0] == 0 && cross16[1] == 0 && cross16[2] == 1);
constexpr m3::ivec3 edge_u{2, 0, 0}, edge_v{0, 3, 0};
constexpr auto face_normal = m3::cross(edge_u, edge_v);
static_assert(face_normal[2] == 6 && m3::dot(edge_u, face_normal) == 0 &&
              m3::dot(edge_v, face_normal) == 0);
static_assert(m3::reflect(m3::Vec<2, int>{int_max, 7},
                          m3::Vec<2, int>{1, 0})[0] == -int_max);
constexpr float float_max = std::numeric_limits<float>::max();
static_assert(m3::reflect(m3::vec2{0.f, -float_max}, m3::vec2{0.f, 1.f}) ==
              m3::vec2{0.f, float_max});

template <int L, typename T, Q Qualifier>
void vectors() {
  test::GVec<L, T> ga{T{0}}, gb{T{0}}, gn{T{0}};
  constexpr int a_values[] = {2, -3, 4, -5};
  constexpr int b_values[] = {-4, 5, 2, -3};
  for (int i = 0; i < L; ++i) {
    ga[i] = static_cast<T>(a_values[i]);
    gb[i] = static_cast<T>(b_values[i]);
  }
  gn[0] = T{1};
  const auto a = test::as_m3<Qualifier>(ga);
  const auto b = test::as_m3<Qualifier>(gb);
  const auto n = test::as_m3<Qualifier>(gn);
  if constexpr (std::is_integral_v<T>) {
    const auto wa = test::as_glm<long double>(a);
    const auto wb = test::as_glm<long double>(b);
    const auto wn = test::as_glm<long double>(n);
    runner.check(m3::dot(a, b), glm::dot(wa, wb), "integer dot GLM widened");
    runner.check(m3::length(a), glm::length(wa), "integer length GLM widened");
    runner.check(m3::distance(a, b), glm::distance(wa, wb),
                 "integer distance GLM widened");
    runner.vector(m3::reflect(a, n), glm::reflect(wa, wn),
                  "integer reflect GLM widened");
  } else {
    runner.check(m3::dot(a, b), glm::dot(ga, gb), "dot GLM");
    runner.check(m3::length(a), glm::length(ga), "length GLM");
    runner.check(m3::distance(a, b), glm::distance(ga, gb), "distance GLM");
    runner.check(m3::distance(b, a), glm::distance(gb, ga),
                 "reverse distance GLM");
    runner.vector(m3::reflect(a, n), glm::reflect(ga, gn), "reflect GLM");
    runner.vector(m3::normalize(a), glm::normalize(ga), "normalize GLM");
    runner.check(m3::length(m3::normalize(a)), glm::length(glm::normalize(ga)),
                 "normalized length GLM");
    // M3 defines this result; GLM's normalize(zero) is not the reference.
    runner.vector(m3::normalize(m3::Vec<L, T, Qualifier>{}),
                  test::GVec<L, T>{T{0}}, "M3 policy: normalize zero");
    test::GVec<L, T> gi{T{0}};
    gi[0] = T{-1};
    runner.vector(m3::refract(test::as_m3<Qualifier>(gi), n, T{0.5}),
                  glm::refract(gi, gn, T{0.5}), "normal incidence refract GLM");
    if constexpr (L >= 2) {
      gi[0] = static_cast<T>(0.6);
      gi[1] = static_cast<T>(-0.8);
      gn[0] = T{0};
      gn[1] = T{1};
      runner.vector(m3::refract(test::as_m3<Qualifier>(gi),
                                test::as_m3<Qualifier>(gn), T{0.5}),
                    glm::refract(gi, gn, T{0.5}), "oblique refract GLM");
      runner.vector(m3::refract(test::as_m3<Qualifier>(gi),
                                test::as_m3<Qualifier>(gn), T{2}),
                    glm::refract(gi, gn, T{2}),
                    "total internal reflection GLM");
    }
  }
}

template <typename T, Q Qualifier>
void cross() {
  const test::GVec<3, T> ga{T{2}, T{-3}, T{4}}, gb{T{-4}, T{5}, T{2}};
  const auto a = test::as_m3<Qualifier>(ga), b = test::as_m3<Qualifier>(gb);
  if constexpr (std::is_integral_v<T>) {
    runner.vector(
        m3::cross(a, b),
        glm::cross(test::as_glm<long double>(a), test::as_glm<long double>(b)),
        "integer cross GLM widened");
    runner.vector(
        m3::cross(b, a),
        glm::cross(test::as_glm<long double>(b), test::as_glm<long double>(a)),
        "reverse integer cross GLM widened");
  } else {
    const auto expected = glm::cross(ga, gb);
    runner.vector(m3::cross(a, b), expected, "cross GLM");
    runner.vector(m3::cross(b, a), glm::cross(gb, ga), "reverse cross GLM");
    runner.check(m3::dot(m3::cross(a, b), a), glm::dot(expected, ga),
                 "cross orthogonality GLM");
  }
}

template <typename T, Q Qualifier>
constexpr auto maximum_norm_vector() {
  // Each hypotenuse divides the all-ones significand of the largest finite
  // value: 13 divides 2^24-1 and 6361 divides 2^53-1.
  constexpr T limit = std::numeric_limits<T>::max();
  using V = m3::Vec<2, T, Qualifier>;
  if constexpr (std::same_as<T, float>) {
    constexpr T k = limit / T{13};
    return V{T{12} * k, T{5} * k};
  } else {
    constexpr T k = limit / T{6361};
    return V{T{5520} * k, T{3161} * k};
  }
}

template <typename T, Q Qualifier>
void geometric_limits() {
  using V2 = m3::Vec<2, T, Qualifier>;
  using V3 = m3::Vec<3, T, Qualifier>;
  using V4 = m3::Vec<4, T, Qualifier>;
  const T tiny = std::numeric_limits<T>::denorm_min();
  const V4 small{tiny};
  runner.truth(m3::length(small) == T{2} * tiny &&
                   m3::distance(small, V4{}) == T{2} * tiny,
               "four minimum subnormals have norm two subnormal units");
  const auto normalized = m3::normalize(small);
  for (int i = 0; i < 4; ++i) {
    runner.truth(normalized[i] == T{0.5}, "subnormal unit direction");
  }
  // The sum of squares is exactly 37. Scaling first can change the last bit.
  volatile T six = T{6};
  const V2 ordinary{T{1}, static_cast<T>(six)};
  const T norm = std::sqrt(T{37});
  runner.truth(m3::length(ordinary) == norm &&
                   m3::distance(ordinary, V2{}) == norm &&
                   m3::normalize(ordinary) == ordinary / norm,
               "ordinary norms use the unscaled sum of squares");

  constexpr int exponent = (std::numeric_limits<T>::digits + 1) / 2;
  volatile T coordinate = std::ldexp(T{1}, exponent) + T{1};
  const V3 u{static_cast<T>(coordinate), static_cast<T>(coordinate), T{0}};
  const V3 v{static_cast<T>(coordinate), static_cast<T>(coordinate), T{0}};
  for (const V3 &parallel : {v, v * T{2}, v * T{-1}}) {
    const auto normal = m3::cross(u, parallel);
    runner.truth(normal[0] == T{0} && normal[1] == T{0} && normal[2] == T{0} &&
                     m3::cross(parallel, u)[2] == T{0} &&
                     m3::normalize(normal)[2] == T{0},
                 "parallel vectors have no spurious normal");
  }
  constexpr T eps = std::numeric_limits<T>::epsilon();
  const V3 a{T{1}, T{1}, T{0}}, b{T{1}, T{1} + eps, T{0}};
  runner.truth(m3::cross(a, b)[2] == eps && m3::cross(b, a)[2] == -eps,
               "small nonzero cross products preserve orientation");

  constexpr T largest = std::numeric_limits<T>::max();
  constexpr auto top = maximum_norm_vector<T, Qualifier>();
  volatile T first = top[0];
  const T x = first;
  // The first leg exceeds half the hypotenuse and has the same spacing.
  // Changing it by one ulp moves the norm past the rounding midpoint.
  const V2 exact{x, top[1]}, lower{std::nextafter(x, T{0}), top[1]},
      higher{std::nextafter(x, largest), top[1]};
  const T below = std::nextafter(largest, T{0});
  runner.truth(m3::length(exact) == largest &&
                   m3::distance(exact, V2{}) == largest,
               "Pythagorean norm at the largest finite value");
  runner.truth(m3::length(lower) == below && m3::distance(V2{}, lower) == below,
               "Pythagorean norm just below the limit");
  runner.truth(std::isinf(m3::length(higher)) &&
                   std::isinf(m3::distance(higher, V2{})),
               "norm beyond the overflow midpoint");
  runner.truth(m3::length(V4{largest / T{2}}) == largest &&
                   std::isinf(m3::length(V4{largest})),
               "four large components distinguish the limit from overflow");
  if constexpr (std::same_as<T, double>) {
    // In units of the final ulp, the sum of the two squares falls short
    // of (2^53-1)^2 by 5599323855482337, less than a half-ulp norm step.
    const V2 near{0x1.f6f74523b4494p1023, 0x1.7f06a466cc5d0p1021};
    runner.truth(m3::length(near) == largest &&
                     m3::distance(near, V2{}) == largest,
                 "double norm below the limit rounds to the limit");
  }
  const V2 n{T{0}, T{1}};
  const auto reflected = m3::reflect(V2{T{0}, largest}, n);
  runner.truth(reflected[0] == T{0} && reflected[1] == -largest,
               "reflection does not double a maximum projection");
  const V2 oblique{T{3} / T{5}, T{4} / T{5}};
  runner.vector(m3::reflect(V2{T{1}, T{0}}, oblique),
                test::GVec<2, T>{T{7} / T{25}, T{-24} / T{25}},
                "reflection about a slanted normal");

  const V2 grazing = m3::normalize(V2{T{1}, T{-1} / T{10000}});
  const auto front = m3::refract(grazing, n, T{1});
  const auto back = m3::refract(-grazing, n, T{1});
  runner.truth(front[0] == grazing[0] && front[1] == grazing[1] &&
                   back[0] == -grazing[0] && back[1] == grazing[1],
               "equal refractive indices preserve the front-facing normal");
  const T ratio = std::ldexp(T{1}, 60);
  runner.truth(m3::refract(-n, n, ratio) == -n &&
                   m3::refract(-oblique, oblique, ratio) == -oblique,
               "normal incidence with a large refractive index ratio");
  const auto tangent = m3::refract(V2{T{1}, T{0}}, n, T{1});
  runner.truth(tangent[0] == T{1} && tangent[1] == T{0},
               "zero discriminant gives a tangent ray");
}

void transmission_angles() {
  using V = m3::vec3;
  const V normal{0.f, 1.f, 0.f};
  for (float eta : {0.5f, 2.f / 3.f, 1.5f, 2.f}) {
    for (float cosine : {0.1f, 0.5f, 0.74f, 0.75f, 0.9f, 0.999f}) {
      const float sine = std::sqrt(1.f - cosine * cosine);
      const V incident{sine, -cosine, 0.f};
      const auto ray = m3::refract(incident, normal, eta);
      const double k = 1. - double(eta) * eta * (1. - double(cosine) * cosine);
      if (k < 0.) {
        runner.truth(ray == V{}, "total reflection across index ratios");
      } else {
        runner.check(ray.x(), double(eta) * sine, "transmitted tangent");
        runner.check(ray.y(), -std::sqrt(k), "transmitted normal");
        runner.check(m3::length(ray), 1.f, "transmitted unit direction");
      }
    }
  }
}

void critical_angle() {
  const m3::vec2 incident{0.6f, -0.8f}, normal{0.f, 1.f};
  volatile float above = 1.6666667461395264f;
  const float below = std::nextafter(static_cast<float>(above), 1.f);
  const auto transmitted = m3::refract(incident, normal, below);
  const double d = incident[1];
  const double k = 1.0 - static_cast<double>(below) * below * (1.0 - d * d);
  runner.truth(transmitted[0] == 1.f && transmitted[1] < 0.f,
               "transmission just below the critical angle");
  runner.relative(transmitted[1], -std::sqrt(k),
                  "normal component near the critical angle");
  const auto total = m3::refract(incident, normal, static_cast<float>(above));
  runner.truth(total[0] == 0.f && total[1] == 0.f,
               "total reflection at the next representable ratio");
  const auto nearly_normal = m3::normalize(m3::vec2{0x1p-13f, -1.f});
  runner.truth(m3::refract(nearly_normal, normal, 0x1p14f) == m3::vec2{},
               "a rounded unit cosine can hide total internal reflection");
  runner.truth(m3::refract(nearly_normal, normal, 0x1p13f) ==
                   m3::vec2{1.f, 0.f},
               "a rounded unit cosine can still give a tangent ray");
}

template <int L, typename T, Q Qualifier>
void extremes() {
  if constexpr (std::numeric_limits<long double>::max_exponent >
                2 * std::numeric_limits<T>::max_exponent) {
    using V = m3::Vec<L, T, Qualifier>;
    const V large{std::numeric_limits<T>::max() / T{4}};
    const V small{std::numeric_limits<T>::min() * T{4}};
    const V overflowing{std::numeric_limits<T>::max()};
    const auto wide_large = test::as_glm<long double>(large);
    const auto wide_small = test::as_glm<long double>(small);
    const auto wide_overflowing = test::as_glm<long double>(overflowing);
    const test::GVec<L, long double> wide_zero{0.0L};
    runner.relative(m3::length(large), glm::length(wide_large),
                    "large length GLM widened");
    runner.relative(m3::length(small), glm::length(wide_small),
                    "small length GLM widened");
    runner.relative(m3::distance(large, V{}),
                    glm::distance(wide_large, wide_zero),
                    "large distance GLM widened");
    runner.relative(m3::distance(small, V{}),
                    glm::distance(wide_small, wide_zero),
                    "small distance GLM widened");
    runner.vector(m3::normalize(large), glm::normalize(wide_large),
                  "large normalize GLM widened");
    runner.vector(m3::normalize(small), glm::normalize(wide_small),
                  "small normalize GLM widened");
    runner.vector(m3::normalize(overflowing), glm::normalize(wide_overflowing),
                  "overflowing raw norm GLM widened");
    V subnormal;
    subnormal[0] = std::numeric_limits<T>::denorm_min();
    const auto wide_subnormal = test::as_glm<long double>(subnormal);
    runner.relative(m3::length(subnormal), glm::length(wide_subnormal),
                    "subnormal length GLM widened");
    runner.vector(m3::normalize(subnormal), glm::normalize(wide_subnormal),
                  "subnormal normalize GLM widened");
  } else if constexpr (L == 1 && Qualifier == Q::aligned_none) {
    std::println("SKIP wide norms: long double exponent range is insufficient");
  }
}

template <typename T, Q Qualifier>
void span(const m3::Vec<1, T, Qualifier> &a, const m3::Vec<1, T, Qualifier> &b,
          std::string_view name) {
  const auto wa = test::as_glm<long double>(a),
             wb = test::as_glm<long double>(b);
  runner.check(m3::distance(a, b), glm::distance(wa, wb), name);
  runner.check(m3::distance(b, a), glm::distance(wb, wa), name);
}

template <Q Qualifier>
void integral_extremes() {
  const m3::Vec<2, int, Qualifier> large{50000, 0};
  runner.check(m3::length(large), glm::length(test::as_glm<long double>(large)),
               "int length range GLM");
  span(m3::Vec<1, int, Qualifier>{std::numeric_limits<int>::lowest()},
       m3::Vec<1, int, Qualifier>{std::numeric_limits<int>::max()},
       "signed span GLM");
  span(m3::Vec<1, unsigned, Qualifier>{0u},
       m3::Vec<1, unsigned, Qualifier>{65536u}, "unsigned span GLM");
  span(
      m3::Vec<1, signed char, Qualifier>{
          std::numeric_limits<signed char>::lowest()},
      m3::Vec<1, signed char, Qualifier>{
          std::numeric_limits<signed char>::max()},
      "signed narrow span GLM");
  span(m3::Vec<1, unsigned char, Qualifier>{static_cast<unsigned char>(0)},
       m3::Vec<1, unsigned char, Qualifier>{
           std::numeric_limits<unsigned char>::max()},
       "unsigned narrow span GLM");
  const auto maximum = std::numeric_limits<std::uint64_t>::max();
  const m3::Vec<1, std::uint64_t, Qualifier> last{maximum},
      previous{maximum - 1};
  runner.truth(m3::distance(last, previous) == 1.0 &&
                   m3::distance(previous, last) == 1.0,
               "unit distance between adjacent largest uint64 values");
  if constexpr (std::numeric_limits<long double>::digits >= 64) {
    span(
        m3::Vec<1, std::int64_t, Qualifier>{
            std::numeric_limits<std::int64_t>::lowest()},
        m3::Vec<1, std::int64_t, Qualifier>{
            std::numeric_limits<std::int64_t>::max()},
        "signed64 span GLM");
  } else if constexpr (Qualifier == Q::aligned_none) {
    std::println("SKIP signed64 span GLM: long double has fewer than 64 "
                 "significand bits");
  }
  const m3::Vec<4, bool, Qualifier> a{true, true, false, true},
      b{false, true, true, false};
  runner.check(m3::length(a), glm::length(test::as_glm<long double>(a)),
               "bool length extension GLM widened");
  runner.check(
      m3::distance(a, b),
      glm::distance(test::as_glm<long double>(a), test::as_glm<long double>(b)),
      "bool distance extension GLM widened");
}

template <typename T, Q Qualifier>
void transforms() {
  test::GMat<4, T> gm{T{1}};
  gm[0][0] = T{2};
  gm[1][1] = T{3};
  gm[2][2] = T{4};
  gm[3][0] = T{10};
  gm[3][1] = T{20};
  gm[3][2] = T{30};
  const test::GVec<3, T> gp{T{1}, T{2}, T{3}};
  const auto p = test::as_m3<Qualifier>(gp);
  auto matrix = test::as_m3<Qualifier>(gm);
  const auto homogeneous = gm * test::GVec<4, T>{gp, T{1}};
  runner.vector(m3::transform_point(matrix, p),
                test::GVec<3, T>{homogeneous} / homogeneous.w,
                "affine transform GLM");
  runner.vector(m3::transform_direction(matrix, p),
                test::GVec<3, T>{gm * test::GVec<4, T>{gp, T{0}}},
                "direction transform GLM");
  gm[2][3] = T{1};
  matrix = test::as_m3<Qualifier>(gm);
  const auto projected = gm * test::GVec<4, T>{gp, T{1}};
  runner.vector(m3::transform_point(matrix, p),
                test::GVec<3, T>{projected} / projected.w,
                "projective divide GLM");
  gm[3][3] = T{-3};
  matrix = test::as_m3<Qualifier>(gm);
  runner.vector(m3::transform_point(matrix, p),
                test::GVec<3, T>{gm * test::GVec<4, T>{gp, T{1}}},
                "M3 policy: zero w returns xyz");
  const T scale = std::ldexp(T{1}, std::numeric_limits<T>::max_exponent - 3);
  const m3::Mat4<T, Qualifier> scaled_identity{scale};
  runner.truth(m3::transform_point(scaled_identity, p) == p,
               "projection cancels a representable common scale");
  const m3::Mat4<T, Qualifier> tiny{std::numeric_limits<T>::denorm_min()};
  runner.truth(m3::transform_point(tiny, p) == p,
               "a nonzero subnormal w still divides the coordinates");
  if constexpr (std::numeric_limits<long double>::max_exponent >
                2 * std::numeric_limits<T>::max_exponent + 2) {
    const T huge = std::ldexp(T{1}, std::numeric_limits<T>::max_exponent - 1);
    const m3::Mat4<T, Qualifier> extreme{huge};
    runner.truth(m3::transform_point(extreme, p) == p,
                 "retry a non-finite homogeneous product");
    using V = m3::Vec<3, T, Qualifier>;
    auto overflow_w = extreme;
    overflow_w(1, 3) = huge;
    runner.truth(m3::transform_point(overflow_w, V{T{1}}) == V{T{0.5}},
                 "retry when only w overflows");
    m3::Mat4<T, Qualifier> cancel{T{1}};
    cancel(0, 0) = huge;
    cancel(1, 0) = -huge;
    runner.truth(m3::transform_point(cancel, V{T{2}}) == V{T{0}, T{2}, T{2}},
                 "retry cancelling overflowing products even for w = 1");
  }
}

template <typename T, Q Qualifier>
void type() {
  vectors<1, T, Qualifier>();
  vectors<2, T, Qualifier>();
  vectors<3, T, Qualifier>();
  vectors<4, T, Qualifier>();
  cross<T, Qualifier>();
  if constexpr (std::is_floating_point_v<T>) {
    geometric_limits<T, Qualifier>();
    extremes<1, T, Qualifier>();
    extremes<2, T, Qualifier>();
    extremes<3, T, Qualifier>();
    extremes<4, T, Qualifier>();
    transforms<T, Qualifier>();
  }
}

template <Q Qualifier>
void qualifier() {
  type<int, Qualifier>();
  type<float, Qualifier>();
  type<double, Qualifier>();
  integral_extremes<Qualifier>();
}

template <typename T>
void constant_norms() {
  constexpr bool has_sqrt =
      requires { typename std::bool_constant<(std::sqrt(T{4}) == T{2})>; };
  constexpr bool has_abs =
      requires { typename std::bool_constant<(std::abs(T{-1}) == T{1})>; };
  constexpr bool has_isfinite =
      requires { typename std::bool_constant<std::isfinite(T{1})>; };
  if constexpr (has_sqrt && has_abs && has_isfinite) {
    using V2 = m3::Vec<2, T>;
    using V4 = m3::Vec<4, T>;
    constexpr T tiny = std::numeric_limits<T>::denorm_min();
    constexpr V4 v{tiny};
    static_assert(m3::length(v) == T{2} * tiny);
    static_assert(m3::normalize(v)[0] == T{0.5});
    constexpr T largest = std::numeric_limits<T>::max();
    static_assert(m3::normalize(V4{largest})[0] == T{0.5});
    constexpr auto top = maximum_norm_vector<T, Q::aligned_none>();
    static_assert(m3::length(top) == largest);
    static_assert(m3::distance(top, V2{}) == largest);
    static_assert(m3::length(V4{largest}) ==
                  std::numeric_limits<T>::infinity());
    // Each square fits but their sum would overflow in constant evaluation.
    constexpr V4 large{std::sqrt(largest) * T{0.75}};
    static_assert(m3::normalize(large)[0] == T{0.5});
    constexpr V2 ordinary{T{1}, T{6}};
    constexpr T norm = std::sqrt(T{37});
    static_assert(m3::length(ordinary) == norm);
    static_assert(m3::distance(ordinary, V2{}) == norm);
    static_assert(m3::normalize(ordinary) == ordinary / norm);
  } else {
    std::println("SKIP constexpr norms ({}): 10 assertions, sqrt={}, abs={}, "
                 "isfinite={}",
                 std::same_as<T, float> ? "float" : "double", has_sqrt, has_abs,
                 has_isfinite);
  }
}

void constant_results() {
  constant_norms<float>();
  constant_norms<double>();
  const auto integer_length = m3::length(m3::Vec<2, int>{50000, 0});
  runner.check(integer_length,
               glm::length(test::GVec<2, long double>{50000.0L, 0.0L}),
               "constant input length GLM");
  const auto normal =
      m3::normalize(m3::Vec<4, float>{std::numeric_limits<float>::max()});
  for (int i = 0; i < 4; ++i)
    runner.truth(normal[i] == 0.5f, "normalize four maximum float components");
  const float tiny = std::numeric_limits<float>::denorm_min();
  runner.truth(m3::length(m3::Vec<1, float>{tiny}) == tiny,
               "length of minimum subnormal float");
}

} // namespace

int main() {
  qualifier<Q::aligned_none>();
  qualifier<Q::aligned_low>();
  qualifier<Q::aligned_medium>();
  qualifier<Q::aligned_high>();
  constant_results();
  transmission_angles();
  critical_angle();
  return runner.finish("Geometry GLM reference");
}
