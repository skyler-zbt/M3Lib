import std;
import m3;
import m3.test.glm;

#include "support/benchmark_common.hpp"

int main(int argc, char *argv[]) {
  try {
    auto config = parse_options(argc, argv, Comparison::pair);
    start_benchmark(config);
    std::println(std::cerr, "GLM={}.{}.{}\nfirst={}",
                 test::glm_ref::version_major, test::glm_ref::version_minor,
                 test::glm_ref::version_patch, config.glm_first ? "glm" : "m3");
    std::println(
        std::cerr,
        "layout=packed float; "
        "GLM_FORCE_PURE\nGLM_CONFIG_SIMD={}\nGLM_CONFIG_ALIGNED_GENTYPES={}",
        test::glm_ref::config_simd, test::glm_ref::config_aligned_gentypes);
    std::println(std::cerr, "inverse_inputs=strictly diagonally dominant\n"
                            "try_inverse=M3 checked, GLM ordinary inverse\n"
                            "precomputed_inverse_inputs=GLM inverse computed "
                            "before timing; identical bits shared with M3");
    std::println(std::cerr,
                 "M3_vec2_size_align={}/{}\nGLM_vec2_size_align={}/"
                 "{}\nM3_vec3_size_align={}/{}\nGLM_vec3_size_align={}/"
                 "{}\nM3_vec4_size_align={}/{}\nGLM_vec4_size_align={}/{}",
                 sizeof(Vector<true, 2>), alignof(Vector<true, 2>),
                 sizeof(Vector<false, 2>), alignof(Vector<false, 2>),
                 sizeof(Vector<true, 3>), alignof(Vector<true, 3>),
                 sizeof(Vector<false, 3>), alignof(Vector<false, 3>),
                 sizeof(Vector<true, 4>), alignof(Vector<true, 4>),
                 sizeof(Vector<false, 4>), alignof(Vector<false, 4>));
    std::println(
        std::cout,
        "case,objects,repetitions,samples,m3_median_ns,glm_median_ns,"
        "m3_over_glm,"
        "m3_min_ns,m3_max_ns,glm_min_ns,glm_max_ns,m3_max_scaled_error,"
        "m3_checksum,glm_checksum");
    vector_core<2>(config);
    vector_core<3>(config);
    vector_core<4>(config);
    vector_case<VectorOp::add_into, 3>(config, "add_into");
    vector_case<VectorOp::cross, 3>(config, "cross");
    vector_case<VectorOp::reflect, 3>(config, "reflect");
    vector_case<VectorOp::refract, 3>(config, "refract");
    vector_case<VectorOp::chain, 4>(config, "chain");
    vector_case<VectorOp::mix, 4>(config, "mix");
    vector_case<VectorOp::clamp, 4>(config, "clamp");
    vector_case<VectorOp::mod, 4>(config, "mod");
    vector_case<VectorOp::smoothstep, 4>(config, "smoothstep");
    vector_case<VectorOp::sin, 4>(config, "sin");
    vector_case<VectorOp::atan2, 4>(config, "atan2");
    vector_case<VectorOp::pow, 4>(config, "pow");
    vector_case<VectorOp::exp, 4>(config, "exp");
    vector_case<VectorOp::log, 4>(config, "log");
    vector_case<VectorOp::sqrt, 4>(config, "sqrt");
    matrix_core<2>(config);
    matrix_core<3>(config);
    matrix_core<4>(config);
    matrix_case<MatrixOp::point, 4>(config, "projective_point");
    matrix_case<MatrixOp::direction, 4>(config, "direction");
    finish_benchmark(config);
    return 0;
  } catch (const std::exception &error) {
    std::println(std::cerr, "{}", error.what());
    return 1;
  }
}
