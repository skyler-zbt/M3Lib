import std;
import m3;
import m3.test.glm;
import m3.test.directx;

#include "support/benchmark_common.hpp"

namespace {
namespace dx = test::dx_ref;

template <VectorOp Op, int L>
using DXVectorOutput =
    std::conditional_t<scalar_output<Op>, float, dx::XMVECTOR>;

template <VectorOp Op, int L>
void dx_vector_kernel(const dx::XMVECTOR *a, const dx::XMVECTOR *b,
                      DXVectorOutput<Op, L> *out, std::size_t count) {
  for (std::size_t i = 0; i < count; ++i) {
    if constexpr (Op == VectorOp::add || Op == VectorOp::add_into)
      out[i] = dx::XMVectorAdd(a[i], b[i]);
    else if constexpr (Op == VectorOp::subtract)
      out[i] = dx::XMVectorSubtract(a[i], b[i]);
    else if constexpr (Op == VectorOp::multiply)
      out[i] = dx::XMVectorMultiply(a[i], b[i]);
    else if constexpr (Op == VectorOp::divide)
      out[i] = dx::XMVectorDivide(a[i], b[i]);
    else if constexpr (Op == VectorOp::scalar_divide)
      out[i] = dx::XMVectorDivide(a[i], dx::XMVectorSplatX(b[i]));
    else if constexpr (Op == VectorOp::mix)
      out[i] = dx::XMVectorLerp(a[i], b[i], 0.375f);
    else if constexpr (Op == VectorOp::clamp)
      out[i] = dx::XMVectorClamp(a[i], dx::XMVectorReplicate(0.5f),
                                 dx::XMVectorReplicate(1.5f));
    else if constexpr (Op == VectorOp::sqrt)
      out[i] = dx::XMVectorSqrt(a[i]);
    else if constexpr (Op == VectorOp::cross)
      out[i] = dx::XMVector3Cross(a[i], b[i]);
    else if constexpr (Op == VectorOp::reflect)
      out[i] = dx::XMVector3Reflect(a[i], b[i]);
    else if constexpr (Op == VectorOp::refract)
      out[i] = dx::XMVector3Refract(a[i], b[i], 0.5f);
    else {
      const auto v =
          Op == VectorOp::distance ? dx::XMVectorSubtract(a[i], b[i]) : a[i];
      dx::XMVECTOR result;
      if constexpr (L == 2) {
        if constexpr (Op == VectorOp::dot)
          result = dx::XMVector2Dot(a[i], b[i]);
        else if constexpr (Op == VectorOp::normalize)
          result = dx::XMVector2Normalize(v);
        else
          result = dx::XMVector2Length(v);
      } else if constexpr (L == 3) {
        if constexpr (Op == VectorOp::dot)
          result = dx::XMVector3Dot(a[i], b[i]);
        else if constexpr (Op == VectorOp::normalize)
          result = dx::XMVector3Normalize(v);
        else
          result = dx::XMVector3Length(v);
      } else {
        if constexpr (Op == VectorOp::dot)
          result = dx::XMVector4Dot(a[i], b[i]);
        else if constexpr (Op == VectorOp::normalize)
          result = dx::XMVector4Normalize(v);
        else
          result = dx::XMVector4Length(v);
      }
      if constexpr (scalar_output<Op>)
        out[i] = dx::XMVectorGetX(result);
      else
        out[i] = result;
    }
  }
}

template <MatrixOp Op>
using DXMatrixB =
    std::conditional_t<transform_op<Op> || Op == MatrixOp::mat_vec ||
                           Op == MatrixOp::vec_mat,
                       dx::XMVECTOR, dx::XMMATRIX>;

template <MatrixOp Op>
void dx_matrix_kernel(const dx::XMMATRIX *a, const DXMatrixB<Op> *b,
                      DXMatrixB<Op> *out, std::size_t count) {
  for (std::size_t i = 0; i < count; ++i) {
    // Inputs are transposed before timing to express M3's column-vector
    // convention.
    if constexpr (Op == MatrixOp::multiply ||
                  Op == MatrixOp::multiply_inverse_right)
      out[i] = dx::XMMatrixMultiply(b[i], a[i]);
    else if constexpr (Op == MatrixOp::multiply_inverse_left)
      out[i] = dx::XMMatrixMultiply(a[i], b[i]);
    else if constexpr (inverse_op<Op>)
      out[i] = dx::XMMatrixInverse(nullptr, a[i]);
    else if constexpr (Op == MatrixOp::mat_vec || Op == MatrixOp::vec_mat)
      out[i] = dx::XMVector4Transform(b[i], a[i]);
    else if constexpr (Op == MatrixOp::point)
      out[i] = dx::XMVector3TransformCoord(b[i], a[i]);
    else if constexpr (Op == MatrixOp::direction)
      out[i] = dx::XMVector3TransformNormal(b[i], a[i]);
    else
      for (int row = 0; row < 4; ++row) {
        if constexpr (Op == MatrixOp::add)
          out[i].r[row] = dx::XMVectorAdd(a[i].r[row], b[i].r[row]);
        else if constexpr (Op == MatrixOp::component_multiply)
          out[i].r[row] = dx::XMVectorMultiply(a[i].r[row], b[i].r[row]);
        else
          out[i].r[row] = dx::XMVectorDivide(a[i].r[row], b[i].r[row]);
      }
  }
}

float dx_element(float value, int) { return value; }

float dx_element(const dx::XMVECTOR &value, int lane) {
  return dx::XMVectorGetByIndex(value, lane);
}

float dx_element(const dx::XMMATRIX &value, int lane) {
  return dx::XMVectorGetByIndex(value.r[lane / 4], lane % 4);
}

template <typename MA, typename MB, typename GA, typename GB, typename DA,
          typename DB, typename MO, typename GO, typename DO>
void triple(Config &config, std::string_view name, const std::vector<MA> &ma,
            const std::vector<MB> &mb, const std::vector<GA> &ga,
            const std::vector<GB> &gb, const std::vector<DA> &da,
            const std::vector<DB> &db,
            void (*mk)(const MA *, const MB *, MO *, std::size_t),
            void (*gk)(const GA *, const GB *, GO *, std::size_t),
            void (*dk)(const DA *, const DB *, DO *, std::size_t)) {
  std::vector<MO> mo(config.count);
  std::vector<GO> go(config.count);
  std::vector<DO> dout(config.count);
  const std::array calls{make_measure(config.count, ma, mb, mo, mk),
                         make_measure(config.count, ga, gb, go, gk),
                         make_measure(config.count, da, db, dout, dk)};
  const auto verify = [&] {
    std::array<double, 2> errors{};
    for (std::size_t i = 0; i < config.count; ++i)
      for (int lane = 0; lane < components<MO>(); ++lane) {
        const double reference = element(go[i], lane);
        errors[0] =
            std::max(errors[0], checked_error(name, "M3", i, lane,
                                              element(mo[i], lane), reference));
        errors[1] = std::max(
            errors[1], checked_error(name, "DirectXMath", i, lane,
                                     dx_element(dout[i], lane), reference));
      }
    return errors;
  };
  for (const auto &call : calls)
    call(1);
  verify();
  const auto [reps, times] = sample(config, name, calls);
  const auto errors = verify();
  std::array<double, 3> sums{};
  for (std::size_t i = 0; i < config.count; ++i)
    for (int lane = 0; lane < components<MO>(); ++lane) {
      sums[0] += element(mo[i], lane);
      sums[1] += element(go[i], lane);
      sums[2] += dx_element(dout[i], lane);
    }
  const auto &[m3, glm, directx] = times;
  std::println(
      std::cout, "{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}",
      name, config.count, reps, config.samples, m3.median(), glm.median(),
      directx.median(), m3.median() / glm.median(),
      m3.median() / directx.median(), m3.ns.front(), m3.ns.back(),
      glm.ns.front(), glm.ns.back(), directx.ns.front(), directx.ns.back(),
      errors[0], errors[1], sums[0], sums[1], sums[2]);
}

template <VectorOp Op, int L>
void vector_threeway(Config &config, std::string_view operation) {
  std::vector<Vector<true, L>> ma(config.count), mb(config.count);
  std::vector<Vector<false, L>> ga(config.count), gb(config.count);
  std::vector<dx::XMVECTOR> da(config.count), db(config.count);
  std::uint32_t state = 0x4d33474cU + L;
  for (std::size_t i = 0; i < config.count; ++i) {
    ga[i] = input_value<Vector<false, L>>(state);
    gb[i] = input_value<Vector<false, L>>(state);
    if constexpr (Op == VectorOp::reflect || Op == VectorOp::refract) {
      ga[i] = glm::normalize(ga[i]);
      gb[i] = glm::normalize(gb[i]);
      if constexpr (Op == VectorOp::refract)
        ga[i] = -ga[i];
    }
    ma[i] = test::as_m3(ga[i]);
    mb[i] = test::as_m3(gb[i]);
    da[i] = test::directx::as_dx(ma[i]);
    db[i] = test::directx::as_dx(mb[i]);
    if constexpr (L < 4)
      db[i] = dx::XMVectorSetW(db[i], 1);
    if constexpr (L < 3)
      db[i] = dx::XMVectorSetZ(db[i], 1);
  }
  triple(config, std::format("vec{}/{}", L, operation), ma, mb, ga, gb, da, db,
         vector_kernel<true, Op, L>, vector_kernel<false, Op, L>,
         dx_vector_kernel<Op, L>);
}

template <int L>
void vectors_threeway(Config &config) {
  vector_threeway<VectorOp::add, L>(config, "add");
  vector_threeway<VectorOp::subtract, L>(config, "subtract");
  vector_threeway<VectorOp::multiply, L>(config, "multiply");
  vector_threeway<VectorOp::divide, L>(config, "divide");
  vector_threeway<VectorOp::scalar_divide, L>(config, "scalar_divide");
  vector_threeway<VectorOp::dot, L>(config, "dot");
  vector_threeway<VectorOp::length, L>(config, "length");
  vector_threeway<VectorOp::distance, L>(config, "distance");
  vector_threeway<VectorOp::normalize, L>(config, "normalize");
}

template <MatrixOp Op>
void matrix_threeway(Config &config, std::string_view operation) {
  std::vector<Matrix<true, 4>> ma(config.count);
  std::vector<Matrix<false, 4>> ga(config.count);
  std::vector<MatrixInputB<true, Op, 4>> mb(config.count);
  std::vector<MatrixInputB<false, Op, 4>> gb(config.count);
  std::vector<dx::XMMATRIX> da(config.count);
  std::vector<DXMatrixB<Op>> db(config.count);
  std::uint32_t state = 0x4d415452U + 4;
  for (std::size_t i = 0; i < config.count; ++i) {
    ga[i] = input_value<Matrix<false, 4>>(state);
    gb[i] = input_value<MatrixInputB<false, Op, 4>>(state);
    if constexpr (inverse_op<Op>) {
      ga[i] *= 0.125f;
      for (int d = 0; d < 4; ++d)
        ga[i][d][d] += 4;
    } else if constexpr (Op == MatrixOp::multiply_inverse_right ||
                         Op == MatrixOp::multiply_inverse_left) {
      gb[i] *= 0.125f;
      for (int d = 0; d < 4; ++d)
        gb[i][d][d] += 4;
      gb[i] = glm::inverse(gb[i]);
    }
    ma[i] = test::as_m3(ga[i]);
    mb[i] = test::as_m3(gb[i]);
    da[i] = test::directx::as_dx(ma[i]);
    if constexpr (Op != MatrixOp::vec_mat)
      da[i] = dx::XMMatrixTranspose(da[i]);
    db[i] = test::directx::as_dx(mb[i]);
    if constexpr (std::is_same_v<DXMatrixB<Op>, dx::XMMATRIX>)
      db[i] = dx::XMMatrixTranspose(db[i]);
  }
  triple(config, std::format("mat4/{}", operation), ma, mb, ga, gb, da, db,
         matrix_kernel<true, Op, 4>, matrix_kernel<false, Op, 4>,
         dx_matrix_kernel<Op>);
}

} // namespace

int main(int argc, char **argv) {
  try {
    auto config = parse_options(argc, argv, Comparison::threeway);
    start_benchmark(config);
    std::println(std::cerr, "GLM={}.{}.{}\nDirectXMath={}",
                 test::glm_ref::version_major, test::glm_ref::version_minor,
                 test::glm_ref::version_patch, dx::version);
    std::println(
        std::cerr,
        "backends=GLM_FORCE_PURE; scalar DirectXMath\nGLM_CONFIG_SIMD={}",
        test::glm_ref::config_simd);
    std::println(
        std::cerr,
        "inverse_inputs=strictly diagonally "
        "dominant\ntry_inverse=M3 checked, GLM and DirectXMath "
        "ordinary inverse\nprecomputed_inverse_inputs=shared GLM inverse "
        "outside timing\nmatrix_convention=DX inputs transposed "
        "before timing, except row-vector multiplication");
    std::println(std::cerr,
                 "M3_mat4_size_align={}/{}\nGLM_mat4_size_align={}/"
                 "{}\nDX_matrix_size_align={}/{}",
                 sizeof(m3::Mat4<float>), alignof(m3::Mat4<float>),
                 sizeof(glm::mat4), alignof(glm::mat4), sizeof(dx::XMMATRIX),
                 alignof(dx::XMMATRIX));
    std::println(std::cerr,
                 "M3_vec2_size_align={}/{}\nM3_vec3_size_align={}/"
                 "{}\nM3_vec4_size_align={}/{}\nGLM_vec2_size_align={}/"
                 "{}\nGLM_vec3_size_align={}/{}\nGLM_vec4_size_align={}/"
                 "{}\nDX_vector_size_align={}/{}",
                 sizeof(m3::vec2), alignof(m3::vec2), sizeof(m3::vec3),
                 alignof(m3::vec3), sizeof(m3::vec4), alignof(m3::vec4),
                 sizeof(glm::vec2), alignof(glm::vec2), sizeof(glm::vec3),
                 alignof(glm::vec3), sizeof(glm::vec4), alignof(glm::vec4),
                 sizeof(dx::XMVECTOR), alignof(dx::XMVECTOR));
    std::println(
        std::cout,
        "case,objects,repetitions,samples,m3_median_ns,glm_median_ns,"
        "directxmath_median_ns,m3_over_glm,m3_over_directxmath,m3_min_ns,m3_"
        "max_ns,glm_min_ns,glm_max_ns,directxmath_min_ns,directxmath_max_ns,"
        "m3_max_scaled_error,directxmath_max_scaled_error,m3_checksum,glm_"
        "checksum,directxmath_checksum");
    vectors_threeway<2>(config);
    vectors_threeway<3>(config);
    vectors_threeway<4>(config);
    vector_threeway<VectorOp::cross, 3>(config, "cross");
    vector_threeway<VectorOp::reflect, 3>(config, "reflect");
    vector_threeway<VectorOp::refract, 3>(config, "refract");
    vector_threeway<VectorOp::mix, 4>(config, "mix");
    vector_threeway<VectorOp::clamp, 4>(config, "clamp");
    vector_threeway<VectorOp::sqrt, 4>(config, "sqrt");
    matrix_threeway<MatrixOp::add>(config, "add");
    matrix_threeway<MatrixOp::multiply>(config, "multiply");
    matrix_threeway<MatrixOp::component_multiply>(config, "component_multiply");
    matrix_threeway<MatrixOp::component_divide>(config, "component_divide");
    matrix_threeway<MatrixOp::inverse>(config, "inverse");
    matrix_threeway<MatrixOp::try_inverse>(config, "try_inverse");
    matrix_threeway<MatrixOp::multiply_inverse_right>(
        config, "multiply_precomputed_inverse_right");
    matrix_threeway<MatrixOp::multiply_inverse_left>(
        config, "multiply_precomputed_inverse_left");
    matrix_threeway<MatrixOp::mat_vec>(config, "matrix_vector");
    matrix_threeway<MatrixOp::vec_mat>(config, "vector_matrix");
    matrix_threeway<MatrixOp::point>(config, "projective_point");
    matrix_threeway<MatrixOp::direction>(config, "direction");
    finish_benchmark(config);
    return 0;
  } catch (const std::exception &e) {
    std::println(std::cerr, "{}", e.what());
    return 1;
  }
}
