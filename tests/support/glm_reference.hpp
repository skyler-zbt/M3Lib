#pragma once

#include "glm_headers.hpp"

import std;
import m3;

#include "reference_checks.hpp"

namespace test {

using Q = m3::Qualifier;
template <int L, typename T> using GVec = glm::vec<L, T, glm::defaultp>;
template <int N, typename T> using GMat = glm::mat<N, N, T, glm::defaultp>;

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

  int finish(std::string_view name) const {
    return ScalarChecks::finish(
        name, std::format("GLM {}.{}.{}", GLM_VERSION_MAJOR, GLM_VERSION_MINOR,
                          GLM_VERSION_PATCH));
  }
};

} // namespace test
