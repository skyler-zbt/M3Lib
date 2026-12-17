module;

// mcpp builds all test modules even when only one suite is selected.
#if __has_include("../third_party/glm/glm/glm.hpp")
#define M3_TEST_HAS_GLM
#ifndef GLM_FORCE_PURE
#define GLM_FORCE_PURE
#endif
#include "../third_party/glm/glm/glm.hpp"

#include "../third_party/glm/glm/ext/matrix_integer.hpp"
#include "../third_party/glm/glm/gtc/quaternion.hpp"
#elif !defined(MCPP_FEATURE_TEST_SUPPORT)
#error "GLM is required for this target. Run python tests/clone_glm.py."
#endif

export module m3.test.glm;

import std;
import m3;

export import m3.test.checks;

#ifdef M3_TEST_HAS_GLM
// Keep GLM's native overloads, including operators found through ADL.
export namespace glm {

using ::glm::abs;
using ::glm::acos;
using ::glm::angleAxis;
using ::glm::asin;
using ::glm::atan;
using ::glm::ceil;
using ::glm::clamp;
using ::glm::cos;
using ::glm::cross;
using ::glm::defaultp;
using ::glm::degrees;
using ::glm::distance;
using ::glm::dot;
using ::glm::dvec3;
using ::glm::exp;
using ::glm::exp2;
using ::glm::floor;
using ::glm::fract;
using ::glm::inverse;
using ::glm::inversesqrt;
using ::glm::length;
using ::glm::log;
using ::glm::log2;
using ::glm::mat;
using ::glm::mat3_cast;
using ::glm::mat4;
using ::glm::matrixCompMult;
using ::glm::max;
using ::glm::min;
using ::glm::mix;
using ::glm::mod;
using ::glm::normalize;
using ::glm::operator+;
using ::glm::operator-;
using ::glm::operator*;
using ::glm::operator/;
using ::glm::operator==;
using ::glm::operator!=;
using ::glm::packed_highp;
using ::glm::pow;
using ::glm::radians;
using ::glm::reflect;
using ::glm::refract;
using ::glm::sign;
using ::glm::sin;
using ::glm::smoothstep;
using ::glm::sqrt;
using ::glm::step;
using ::glm::tan;
using ::glm::vec;
using ::glm::vec2;
using ::glm::vec3;
using ::glm::vec4;

} // namespace glm

export namespace test::glm_ref {

inline constexpr int version_major = GLM_VERSION_MAJOR;
inline constexpr int version_minor = GLM_VERSION_MINOR;
inline constexpr int version_patch = GLM_VERSION_PATCH;
inline constexpr int config_simd = GLM_CONFIG_SIMD;
inline constexpr int config_aligned_gentypes = GLM_CONFIG_ALIGNED_GENTYPES;
static_assert(config_simd == 0,
              "GLM reference tests require the scalar backend");

} // namespace test::glm_ref

export namespace test {

using Q = m3::Qualifier;
template <int L, typename T>
using GVec = glm::vec<L, T, glm::defaultp>;
template <int N, typename T>
using GMat = glm::mat<N, N, T, glm::defaultp>;

template <typename R = void, int L, typename T, Q Qualifier>
constexpr auto as_glm(const m3::Vec<L, T, Qualifier> &value) {
  using Result = std::conditional_t<std::is_void_v<R>, T, R>;
  GVec<L, Result> result{Result{0}};
  for (int i = 0; i < L; ++i)
    result[i] = static_cast<Result>(value[i]);
  return result;
}

template <typename R = void, int C, int Rows, typename T, Q Qualifier>
constexpr auto as_glm(const m3::Mat<C, Rows, T, Qualifier> &value) {
  using Result = std::conditional_t<std::is_void_v<R>, T, R>;
  glm::mat<C, Rows, Result, glm::defaultp> result{Result{0}};
  for (int c = 0; c < C; ++c)
    for (int r = 0; r < Rows; ++r)
      result[c][r] = static_cast<Result>(value(c, r));
  return result;
}

template <Q Qualifier = Q::aligned_none, int L, typename T,
          glm::qualifier GQualifier>
constexpr auto as_m3(const glm::vec<L, T, GQualifier> &value) {
  m3::Vec<L, T, Qualifier> result;
  for (int i = 0; i < L; ++i)
    result[i] = value[i];
  return result;
}

template <Q Qualifier = Q::aligned_none, int C, int Rows, typename T,
          glm::qualifier GQualifier>
constexpr auto as_m3(const glm::mat<C, Rows, T, GQualifier> &value) {
  m3::Mat<C, Rows, T, Qualifier> result;
  for (int c = 0; c < C; ++c)
    for (int r = 0; r < Rows; ++r)
      result(c, r) = value[c][r];
  return result;
}

// GLM matrix/matrix division multiplies by an inverse. For M3's named
// component_divide function, ask GLM to divide corresponding column vectors.
template <int C, int Rows, typename T, glm::qualifier GQualifier>
constexpr auto component_divide(const glm::mat<C, Rows, T, GQualifier> &a,
                                const glm::mat<C, Rows, T, GQualifier> &b) {
  glm::mat<C, Rows, T, GQualifier> result{T{0}};
  for (int c = 0; c < C; ++c)
    result[c] = a[c] / b[c];
  return result;
}

struct Runner : ScalarChecks {
  template <int L, typename Actual, Q Qualifier, typename Expected,
            glm::qualifier GQualifier>
  void vector(const m3::Vec<L, Actual, Qualifier> &actual,
              const glm::vec<L, Expected, GQualifier> &expected,
              std::string_view name, bool signed_zero = false) {
    for (int i = 0; i < L; ++i)
      check(actual[i], expected[i],
            std::string{name} + "[" + std::to_string(i) + "]", signed_zero);
  }

  template <int C, int Rows, typename Actual, Q Qualifier, typename Expected,
            glm::qualifier GQualifier>
  void matrix(const m3::Mat<C, Rows, Actual, Qualifier> &actual,
              const glm::mat<C, Rows, Expected, GQualifier> &expected,
              std::string_view name) {
    for (int c = 0; c < C; ++c)
      for (int r = 0; r < Rows; ++r)
        check(actual(c, r), expected[c][r],
              std::string{name} + "[" + std::to_string(c) + "][" +
                  std::to_string(r) + "]");
  }

  template <typename Value, typename Reference>
  void quotient(const std::expected<Value, m3::DivideError> &actual,
                const Reference &expected, std::string_view name) {
    if (!actual) {
      const auto [reason, component] = actual.error();
      std::string_view reason_name = "unknown";
      switch (reason) {
      case m3::DivideReason::zero_divisor:
        reason_name = "zero_divisor";
        break;
      case m3::DivideReason::quotient_out_of_range:
        reason_name = "quotient_out_of_range";
        break;
      }
      truth(false, std::format("{} unexpectedly failed: reason={} component={}",
                               name, reason_name, component));
      return;
    }
    if constexpr (m3::c_VectorLike<Value>)
      vector(*actual, expected, name);
    else
      matrix(*actual, expected, name);
  }

  [[nodiscard]]
  int finish(std::string_view name) const {
    return ScalarChecks::finish(
        name, std::format("GLM {}.{}.{}", glm_ref::version_major,
                          glm_ref::version_minor, glm_ref::version_patch));
  }
};

} // namespace test
#endif
