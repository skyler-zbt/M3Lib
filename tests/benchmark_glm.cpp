import std;
import m3;
import m3.test.glm;

#include "support/benchmark_common.hpp"

int main(int argc, char *argv[]) {
  try {
#ifndef NDEBUG
    throw std::runtime_error("Run this performance target in Release mode");
#endif
    Config config;
    for (int i = 1; i < argc; i += 2) {
      if (i + 1 >= argc)
        throw std::runtime_error("Missing benchmark option value");
      const std::string_view option{argv[i]};
      if (option == "--count")
        config.count = std::stoull(argv[i + 1]);
      else if (option == "--samples")
        config.samples = std::stoi(argv[i + 1]);
      else if (option == "--min-ms")
        config.min_sample_ms = std::stod(argv[i + 1]);
      else if (option == "--cpu")
        config.cpu = std::stoi(argv[i + 1]);
      else if (option == "--raw-output") {
        config.raw.open(argv[i + 1]);
        if (!config.raw)
          throw std::runtime_error("Cannot open raw sample output");
        std::println(config.raw, "case,sample,order,m3_ns,glm_ns");
      } else
        throw std::runtime_error("Unknown benchmark option");
    }
    if (config.count < 64 || config.count > 1048576 || config.samples < 3 ||
        config.samples > 15 || config.samples % 2 == 0 ||
        config.min_sample_ms < 1 || config.min_sample_ms > 200)
      throw std::runtime_error("Invalid count/samples/min-ms");
    const int selected_cpu = benchmark_pin_cpu(config.cpu);
    if (selected_cpu < 0)
      throw std::runtime_error(
          "Could not pin the benchmark thread to an allowed CPU");
    std::println(std::cerr,
                 "compiler={}\nGLM={}.{}.{}\npinned_cpu={}\nobjects={}"
                 "\nsamples={}\nminimum_sample_ms={}",
                 compiler_version(), test::glm_ref::version_major,
                 test::glm_ref::version_minor, test::glm_ref::version_patch,
                 selected_cpu, config.count, config.samples,
                 config.min_sample_ms);
    std::println(
        std::cerr,
        "layout=packed float; "
        "GLM_FORCE_PURE\nGLM_CONFIG_SIMD={}\nGLM_CONFIG_ALIGNED_GENTYPES={}",
        test::glm_ref::config_simd, test::glm_ref::config_aligned_gentypes);
    std::println(std::cerr,
                 "inverse_inputs=strictly diagonally dominant; inverse() timed "
                 "separately\nprecomputed_inverse_inputs=GLM inverse computed "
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
    std::println("case,objects,repetitions,samples,m3_median_ns,glm_median_ns,"
                 "m3_over_glm,"
                 "m3_min_ns,m3_max_ns,glm_min_ns,glm_max_ns,max_relative_error,"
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
    return 0;
  } catch (const std::exception &error) {
    std::println(std::cerr, "{}", error.what());
    return 1;
  }
}
