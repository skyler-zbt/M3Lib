#ifndef M3_TESTS_BENCHMARK_COMMON_HPP
#define M3_TESTS_BENCHMARK_COMMON_HPP

#include "benchmark_run.hpp"

namespace {

enum class VectorOp {
  add,
  subtract,
  multiply,
  divide,
  scalar_divide,
  add_into,
  dot,
  length,
  distance,
  normalize,
  cross,
  reflect,
  refract,
  chain,
  mix,
  clamp,
  mod,
  smoothstep,
  sin,
  atan2,
  pow,
  exp,
  log,
  sqrt
};
enum class MatrixOp {
  add,
  multiply,
  component_multiply,
  component_divide,
  inverse,
  try_inverse,
  multiply_inverse_right,
  multiply_inverse_left,
  mat_vec,
  vec_mat,
  point,
  direction
};

template <bool M3, int L>
using Vector = std::conditional_t<M3, m3::Vec<L, float>,
                                  glm::vec<L, float, glm::defaultp>>;
template <bool M3, int N>
using Matrix = std::conditional_t<M3, m3::Mat<N, N, float>,
                                  glm::mat<N, N, float, glm::defaultp>>;
template <VectorOp Op>
constexpr bool scalar_output =
    Op == VectorOp::dot || Op == VectorOp::length || Op == VectorOp::distance;

template <bool M3, VectorOp Op, int L>
void vector_kernel(
    const Vector<M3, L> *a, const Vector<M3, L> *b,
    std::conditional_t<scalar_output<Op>, float, Vector<M3, L>> *out,
    std::size_t count) {
  for (std::size_t i = 0; i < count; ++i) {
    if constexpr (Op == VectorOp::add)
      out[i] = a[i] + b[i];
    else if constexpr (Op == VectorOp::subtract)
      out[i] = a[i] - b[i];
    else if constexpr (Op == VectorOp::multiply)
      out[i] = a[i] * b[i];
    else if constexpr (Op == VectorOp::divide)
      out[i] = a[i] / b[i];
    else if constexpr (Op == VectorOp::scalar_divide)
      out[i] = a[i] / b[i][0];
    else if constexpr (Op == VectorOp::chain)
      out[i] = (a[i] + b[i]) * 0.375f - a[i] * 0.125f;
    else if constexpr (Op == VectorOp::add_into) {
      if constexpr (M3)
        m3::add_into(out[i], a[i], b[i]);
      else
        out[i] = a[i] + b[i];
    } else if constexpr (M3) {
      if constexpr (Op == VectorOp::dot)
        out[i] = m3::dot(a[i], b[i]);
      else if constexpr (Op == VectorOp::length)
        out[i] = m3::length(a[i]);
      else if constexpr (Op == VectorOp::distance)
        out[i] = m3::distance(a[i], b[i]);
      else if constexpr (Op == VectorOp::normalize)
        out[i] = m3::normalize(a[i]);
      else if constexpr (Op == VectorOp::cross)
        out[i] = m3::cross(a[i], b[i]);
      else if constexpr (Op == VectorOp::reflect)
        out[i] = m3::reflect(a[i], b[i]);
      else if constexpr (Op == VectorOp::refract)
        out[i] = m3::refract(a[i], b[i], 0.5f);
      else if constexpr (Op == VectorOp::mix)
        out[i] = m3::mix(a[i], b[i], 0.375f);
      else if constexpr (Op == VectorOp::clamp)
        out[i] = m3::clamp(a[i], 0.5f, 1.5f);
      else if constexpr (Op == VectorOp::mod)
        out[i] = m3::mod(a[i], b[i]);
      else if constexpr (Op == VectorOp::smoothstep)
        out[i] = m3::smoothstep(0.0f, 3.0f, a[i]);
      else if constexpr (Op == VectorOp::sin)
        out[i] = m3::sin(a[i]);
      else if constexpr (Op == VectorOp::atan2)
        out[i] = m3::atan2(a[i], b[i]);
      else if constexpr (Op == VectorOp::pow)
        out[i] = m3::pow(a[i], b[i]);
      else if constexpr (Op == VectorOp::exp)
        out[i] = m3::exp(a[i]);
      else if constexpr (Op == VectorOp::log)
        out[i] = m3::log(a[i]);
      else if constexpr (Op == VectorOp::sqrt)
        out[i] = m3::sqrt(a[i]);
    } else {
      if constexpr (Op == VectorOp::dot)
        out[i] = glm::dot(a[i], b[i]);
      else if constexpr (Op == VectorOp::length)
        out[i] = glm::length(a[i]);
      else if constexpr (Op == VectorOp::distance)
        out[i] = glm::distance(a[i], b[i]);
      else if constexpr (Op == VectorOp::normalize)
        out[i] = glm::normalize(a[i]);
      else if constexpr (Op == VectorOp::cross)
        out[i] = glm::cross(a[i], b[i]);
      else if constexpr (Op == VectorOp::reflect)
        out[i] = glm::reflect(a[i], b[i]);
      else if constexpr (Op == VectorOp::refract)
        out[i] = glm::refract(a[i], b[i], 0.5f);
      else if constexpr (Op == VectorOp::mix)
        out[i] = glm::mix(a[i], b[i], 0.375f);
      else if constexpr (Op == VectorOp::clamp)
        out[i] = glm::clamp(a[i], 0.5f, 1.5f);
      else if constexpr (Op == VectorOp::mod)
        out[i] = glm::mod(a[i], b[i]);
      else if constexpr (Op == VectorOp::smoothstep)
        out[i] = glm::smoothstep(0.0f, 3.0f, a[i]);
      else if constexpr (Op == VectorOp::sin)
        out[i] = glm::sin(a[i]);
      else if constexpr (Op == VectorOp::atan2)
        out[i] = glm::atan(a[i], b[i]);
      else if constexpr (Op == VectorOp::pow)
        out[i] = glm::pow(a[i], b[i]);
      else if constexpr (Op == VectorOp::exp)
        out[i] = glm::exp(a[i]);
      else if constexpr (Op == VectorOp::log)
        out[i] = glm::log(a[i]);
      else if constexpr (Op == VectorOp::sqrt)
        out[i] = glm::sqrt(a[i]);
    }
  }
}

template <MatrixOp Op>
constexpr bool transform_op =
    Op == MatrixOp::point || Op == MatrixOp::direction;
template <MatrixOp Op>
constexpr bool inverse_op =
    Op == MatrixOp::inverse || Op == MatrixOp::try_inverse;
template <bool M3, MatrixOp Op, int N>
using MatrixInputB = std::conditional_t<
    transform_op<Op>, Vector<M3, 3>,
    std::conditional_t<Op == MatrixOp::mat_vec || Op == MatrixOp::vec_mat,
                       Vector<M3, N>, Matrix<M3, N>>>;
template <bool M3, MatrixOp Op, int N>
using MatrixOutput = std::conditional_t<
    transform_op<Op>, Vector<M3, 3>,
    std::conditional_t<Op == MatrixOp::mat_vec || Op == MatrixOp::vec_mat,
                       Vector<M3, N>, Matrix<M3, N>>>;

template <bool M3, MatrixOp Op, int N>
void matrix_kernel(const Matrix<M3, N> *a, const MatrixInputB<M3, Op, N> *b,
                   MatrixOutput<M3, Op, N> *out, std::size_t count) {
  for (std::size_t i = 0; i < count; ++i) {
    if constexpr (Op == MatrixOp::add)
      out[i] = a[i] + b[i];
    else if constexpr (Op == MatrixOp::multiply)
      out[i] = a[i] * b[i];
    else if constexpr (Op == MatrixOp::component_multiply) {
      if constexpr (M3)
        out[i] = m3::component_multiply(a[i], b[i]);
      else
        out[i] = glm::matrixCompMult(a[i], b[i]);
    } else if constexpr (Op == MatrixOp::component_divide) {
      if constexpr (M3)
        out[i] = m3::component_divide(a[i], b[i]);
      else
        out[i] = test::component_divide(a[i], b[i]);
    } else if constexpr (inverse_op<Op>) {
      if constexpr (!M3)
        out[i] = glm::inverse(a[i]);
      else if constexpr (Op == MatrixOp::inverse)
        out[i] = m3::inverse(a[i]);
      else {
        const auto result = m3::try_inverse(a[i]);
        if (!result)
          throw std::runtime_error("try_inverse rejected a benchmark input");
        out[i] = *result;
      }
    } else if constexpr (Op == MatrixOp::multiply_inverse_right)
      out[i] = a[i] * b[i];
    else if constexpr (Op == MatrixOp::multiply_inverse_left)
      out[i] = b[i] * a[i];
    else if constexpr (Op == MatrixOp::mat_vec)
      out[i] = a[i] * b[i];
    else if constexpr (Op == MatrixOp::vec_mat)
      out[i] = b[i] * a[i];
    else if constexpr (M3) {
      if constexpr (Op == MatrixOp::point)
        out[i] = m3::transform_point(a[i], b[i]);
      else
        out[i] = m3::transform_direction(a[i], b[i]);
    } else {
      const auto homogeneous =
          a[i] * glm::vec4{b[i], Op == MatrixOp::point ? 1.0f : 0.0f};
      if constexpr (Op == MatrixOp::point)
        out[i] = glm::vec3{homogeneous} / homogeneous.w;
      else
        out[i] = glm::vec3{homogeneous};
    }
  }
}

template <typename V>
constexpr int components() {
  if constexpr (std::is_arithmetic_v<V>)
    return 1;
  else if constexpr (requires { V::columns; })
    return V::columns * V::rows;
  else if constexpr (requires { V::dimension; })
    return V::dimension;
  else if constexpr (requires { typename V::col_type; })
    return V::length() * V::col_type::length();
  else
    return V::length();
}

template <typename V>
decltype(auto) element(V &value, int index) {
  using Plain = std::remove_cv_t<V>;
  if constexpr (std::is_arithmetic_v<Plain>)
    return (value);
  else if constexpr (requires { Plain::columns; })
    return (value(index / Plain::rows, index % Plain::rows));
  else if constexpr (requires { typename Plain::col_type; })
    return (value[index / Plain::col_type::length()]
                 [index % Plain::col_type::length()]);
  else
    return (value[index]);
}

float next_value(std::uint32_t &state) {
  state = state * 1664525u + 1013904223u;
  return 0.25f + static_cast<float>(state >> 8) / 8388608.0f;
}

template <typename V>
V input_value(std::uint32_t &state) {
  V value{};
  for (int i = 0; i < components<V>(); ++i)
    element(value, i) = next_value(state);
  return value;
}

template <typename MA, typename MB, typename GA, typename GB, typename MO,
          typename GO>
void run_pair(Config &config, const std::string &name,
              const std::vector<MA> &ma, const std::vector<MB> &mb,
              const std::vector<GA> &ga, const std::vector<GB> &gb,
              void (*m3_kernel)(const MA *, const MB *, MO *, std::size_t),
              void (*glm_kernel)(const GA *, const GB *, GO *, std::size_t)) {
  std::vector<MO> mo(config.count);
  std::vector<GO> go(config.count);
  const std::array calls{make_measure(config.count, ma, mb, mo, m3_kernel),
                         make_measure(config.count, ga, gb, go, glm_kernel)};
  const auto verify = [&] {
    double max_error = 0;
    for (std::size_t i = 0; i < config.count; ++i)
      for (int lane = 0; lane < components<MO>(); ++lane)
        max_error = std::max(max_error, checked_error(name, "M3", i, lane,
                                                      element(mo[i], lane),
                                                      element(go[i], lane)));
    return max_error;
  };
  for (const auto &call : calls)
    call(1);
  verify();
  const auto [reps, times] = sample(config, name, calls);
  const double max_error = verify();
  double m3_sum = 0, glm_sum = 0;
  for (std::size_t i = 0; i < config.count; ++i)
    for (int lane = 0; lane < components<MO>(); ++lane) {
      m3_sum += element(mo[i], lane);
      glm_sum += element(go[i], lane);
    }
  const auto &[m3, glm] = times;
  std::println(std::cout, "{},{},{},{},{},{},{},{},{},{},{},{},{},{}", name,
               config.count, reps, config.samples, m3.median(), glm.median(),
               m3.median() / glm.median(), m3.ns.front(), m3.ns.back(),
               glm.ns.front(), glm.ns.back(), max_error, m3_sum, glm_sum);
}

template <VectorOp Op, int L>
void vector_case(Config &config, std::string_view operation) {
  using MV = Vector<true, L>;
  using GV = Vector<false, L>;
  std::vector<MV> ma(config.count), mb(config.count);
  std::vector<GV> ga(config.count), gb(config.count);
  std::uint32_t state = 0x4d33474cU + L;
  for (std::size_t i = 0; i < config.count; ++i) {
    ga[i] = input_value<GV>(state);
    gb[i] = input_value<GV>(state);
    if constexpr (Op == VectorOp::reflect || Op == VectorOp::refract) {
      ga[i] = glm::normalize(ga[i]);
      gb[i] = glm::normalize(gb[i]);
      if constexpr (Op == VectorOp::refract)
        ga[i] = -ga[i];
    }
    ma[i] = test::as_m3(ga[i]);
    mb[i] = test::as_m3(gb[i]);
  }
  run_pair(config, "vec" + std::to_string(L) + "/" + std::string{operation}, ma,
           mb, ga, gb, vector_kernel<true, Op, L>, vector_kernel<false, Op, L>);
}

template <int L>
void vector_core(Config &config) {
  vector_case<VectorOp::add, L>(config, "add");
  vector_case<VectorOp::subtract, L>(config, "subtract");
  vector_case<VectorOp::multiply, L>(config, "multiply");
  vector_case<VectorOp::divide, L>(config, "divide");
  vector_case<VectorOp::scalar_divide, L>(config, "scalar_divide");
  vector_case<VectorOp::dot, L>(config, "dot");
  vector_case<VectorOp::length, L>(config, "length");
  vector_case<VectorOp::distance, L>(config, "distance");
  vector_case<VectorOp::normalize, L>(config, "normalize");
}

template <MatrixOp Op, int N>
void matrix_case(Config &config, std::string_view operation) {
  std::vector<Matrix<true, N>> ma(config.count);
  std::vector<Matrix<false, N>> ga(config.count);
  std::vector<MatrixInputB<true, Op, N>> mb(config.count);
  std::vector<MatrixInputB<false, Op, N>> gb(config.count);
  std::uint32_t state = 0x4d415452U + N;
  for (std::size_t i = 0; i < config.count; ++i) {
    ga[i] = input_value<Matrix<false, N>>(state);
    gb[i] = input_value<MatrixInputB<false, Op, N>>(state);
    if constexpr (inverse_op<Op>) {
      // The diagonal is larger than the sum of all off-diagonal terms.
      // Input construction is outside the timed kernels, not an inverse oracle.
      ga[i] *= 0.125f;
      for (int diagonal = 0; diagonal < N; ++diagonal)
        ga[i][diagonal][diagonal] += static_cast<float>(N);
    } else if constexpr (Op == MatrixOp::multiply_inverse_right ||
                         Op == MatrixOp::multiply_inverse_left) {
      gb[i] *= 0.125f;
      for (int diagonal = 0; diagonal < N; ++diagonal)
        gb[i][diagonal][diagonal] += static_cast<float>(N);
      // These cases time only reuse of an inverse. Generate it once with
      // GLM and share its exact float bits with M3.
      gb[i] = glm::inverse(gb[i]);
    }
    ma[i] = test::as_m3(ga[i]);
    mb[i] = test::as_m3(gb[i]);
  }
  run_pair(config, "mat" + std::to_string(N) + "/" + std::string{operation}, ma,
           mb, ga, gb, matrix_kernel<true, Op, N>, matrix_kernel<false, Op, N>);
}

template <int N>
void matrix_core(Config &config) {
  matrix_case<MatrixOp::add, N>(config, "add");
  matrix_case<MatrixOp::multiply, N>(config, "multiply");
  matrix_case<MatrixOp::component_multiply, N>(config, "component_multiply");
  matrix_case<MatrixOp::component_divide, N>(config, "component_divide");
  matrix_case<MatrixOp::inverse, N>(config, "inverse");
  matrix_case<MatrixOp::try_inverse, N>(config, "try_inverse");
  matrix_case<MatrixOp::multiply_inverse_right, N>(
      config, "multiply_precomputed_inverse_right");
  matrix_case<MatrixOp::multiply_inverse_left, N>(
      config, "multiply_precomputed_inverse_left");
  matrix_case<MatrixOp::mat_vec, N>(config, "matrix_vector");
  matrix_case<MatrixOp::vec_mat, N>(config, "vector_matrix");
}

} // namespace

#endif
