#ifndef M3_TESTS_BENCHMARK_RUN_HPP
#define M3_TESTS_BENCHMARK_RUN_HPP

[[nodiscard]]
int benchmark_pin_cpu(int preferred);

namespace {

enum class Comparison { pair, threeway };

struct Config {
  std::size_t count = 4096;
  int samples = 7;
  double min_sample_ms = 12;
  int cpu = 2;
  bool glm_first = false;
  std::string raw_output;
  std::ostringstream raw;
};

template <typename T>
void parse_number(std::string_view option, std::string_view value, T &out) {
  const auto end = value.data() + value.size();
  const auto result = std::from_chars(value.data(), end, out);
  if (result.ec != std::errc{} || result.ptr != end)
    throw std::invalid_argument(std::format("Invalid {}: {}", option, value));
}

[[nodiscard]]
Config parse_options(int argc, char **argv, Comparison kind) {
#ifndef NDEBUG
  throw std::runtime_error("Use Release mode for performance measurements");
#endif
  Config config;
  const bool pair = kind == Comparison::pair;
  config.samples = pair ? 7 : 12;
  std::set<std::string_view> seen;
  for (int i = 1; i < argc; i += 2) {
    const std::string_view option{argv[i]};
    if (!seen.insert(option).second)
      throw std::invalid_argument(std::format("Duplicate option: {}", option));
    if (i + 1 == argc || !argv[i + 1][0])
      throw std::invalid_argument(std::format("Missing value for {}", option));
    const std::string_view value{argv[i + 1]};
    if (option == "--count")
      parse_number(option, value, config.count);
    else if (option == "--samples")
      parse_number(option, value, config.samples);
    else if (option == "--min-ms")
      parse_number(option, value, config.min_sample_ms);
    else if (option == "--cpu")
      parse_number(option, value, config.cpu);
    else if (option == "--first" && pair) {
      if (value != "m3" && value != "glm")
        throw std::invalid_argument("--first must be m3 or glm");
      config.glm_first = value == "glm";
    } else if (option == "--raw-output" && !value.starts_with("--"))
      config.raw_output = value;
    else
      throw std::invalid_argument(std::format("Invalid option: {}", option));
  }
  if (config.count < 64 || config.count > 1048576)
    throw std::invalid_argument("--count must be in [64, 1048576]");
  if (!std::isfinite(config.min_sample_ms) || config.min_sample_ms < 1 ||
      config.min_sample_ms > 200)
    throw std::invalid_argument("--min-ms must be finite and in [1, 200]");
  if (config.cpu < 0)
    throw std::invalid_argument("--cpu must be nonnegative");
  if (pair &&
      (config.samples < 3 || config.samples > 15 || config.samples % 2 == 0))
    throw std::invalid_argument("--samples must be odd and in [3, 15]");
  if (!pair &&
      (config.samples < 6 || config.samples > 60 || config.samples % 6 != 0))
    throw std::invalid_argument("--samples must be a multiple of 6 in [6, 60]");
  if (!config.raw_output.empty()) {
    const std::filesystem::path path{config.raw_output};
    if (!path.has_filename() ||
        std::filesystem::exists(std::filesystem::symlink_status(path)) ||
        (path.has_parent_path() &&
         !std::filesystem::is_directory(path.parent_path())))
      throw std::invalid_argument(
          "--raw-output must name a new file in an existing directory");
    config.raw.exceptions(std::ios::badbit | std::ios::failbit);
    config.raw << (pair ? "case,sample,order,m3_ns,glm_ns\n"
                        : "case,sample,order_0_M3_1_GLM_2_DX,m3_ns,glm_ns,"
                          "directxmath_ns\n");
  }
  return config;
}

void start_benchmark(const Config &config) {
  const int cpu = benchmark_pin_cpu(config.cpu);
  if (cpu < 0)
    throw std::runtime_error(
        "Cannot pin the benchmark thread to an allowed CPU");
#ifdef M3_BENCH_COMPILER
  constexpr std::string_view compiler = M3_BENCH_COMPILER;
#else
  constexpr std::string_view compiler = "unknown";
#endif
  std::println(
      std::cerr,
      "compiler={}\npinned_cpu={}\nobjects={}\nsamples={}\nminimum_sample_ms={}"
      "\ndispatch=one volatile function pointer load and call per batch"
      "\nscaled_error=abs(actual-GLM)/(1+abs(GLM))",
      compiler, cpu, config.count, config.samples, config.min_sample_ms);
  std::cout.exceptions(std::ios::badbit | std::ios::failbit);
}

void finish_benchmark(const Config &config) {
  std::cout.flush();
  if (config.raw_output.empty())
    return;
  // Stage all rows in memory. Exclusive creation also protects files written
  // by another process between argument validation and the end of the run.
  std::ofstream file(config.raw_output, std::ios::noreplace);
  if (!file)
    throw std::runtime_error("Cannot create a new sample file");
  try {
    file << config.raw.view();
    file.close();
    if (!file)
      throw std::runtime_error("Cannot write the complete sample file");
  } catch (...) {
    if (file.is_open())
      file.close();
    std::error_code ignored;
    std::filesystem::remove(config.raw_output, ignored);
    throw;
  }
}

using Measure = std::function<double(int)>;

template <typename A, typename B, typename Out>
[[nodiscard]]
Measure make_measure(std::size_t count, const std::vector<A> &a,
                     const std::vector<B> &b, std::vector<Out> &out,
                     void (*kernel)(const A *, const B *, Out *, std::size_t)) {
  if (count == 0 || count > a.size() || count > b.size() || count > out.size())
    throw std::invalid_argument("Invalid benchmark buffer length");
  const void *destination = out.data();
  if (destination == a.data() || destination == b.data())
    throw std::invalid_argument("Benchmark output aliases an input");
  return [=, left = a.data(), right = b.data(), result = out.data()](int reps) {
    // Reload the kernel for every batch. The clock excludes setup, allocation,
    // validation and checksums. Check the optimized loop on each toolchain.
    auto volatile dispatch = kernel;
    const auto start = std::chrono::steady_clock::now();
    for (int repeat = 0; repeat < reps; ++repeat)
      dispatch(left, right, result, count);
    return std::chrono::duration<double, std::nano>(
               std::chrono::steady_clock::now() - start)
        .count();
  };
}

double checked_error(std::string_view name, std::string_view library,
                     std::size_t object, int lane, double actual,
                     double reference) {
  const double error = std::abs(actual - reference) / (1 + std::abs(reference));
  if (!std::isfinite(actual) || !std::isfinite(reference) ||
      error > 64 * std::numeric_limits<float>::epsilon())
    throw std::runtime_error(std::format("{} {} verification failed at object "
                                         "{}, component {} (actual={}, GLM={})",
                                         name, library, object, lane, actual,
                                         reference));
  return error;
}

struct Times {
  std::vector<double> ns;

  [[nodiscard]]
  double median() const {
    return (ns[(ns.size() - 1) / 2] + ns[ns.size() / 2]) * 0.5;
  }
};

template <std::size_t N>
struct Measurement {
  int repetitions = 1;
  std::array<Times, N> times;
};

template <std::size_t N>
[[nodiscard]]
Measurement<N> sample(Config &config, std::string_view name,
                      const std::array<Measure, N> &calls) {
  static_assert(N == 2 || N == 3);
  Measurement<N> result;
  int &reps = result.repetitions;
  for (;;) {
    double fastest = std::numeric_limits<double>::max();
    for (const auto &measure : calls)
      fastest = std::min(fastest, measure(reps));
    if (fastest >= config.min_sample_ms * 1e6)
      break;
    if (reps == (1 << 24))
      throw std::runtime_error("Calibration could not reach --min-ms");
    reps *= 2;
  }

  constexpr int orders[6][3]{{0, 1, 2}, {1, 2, 0}, {2, 0, 1},
                             {2, 1, 0}, {1, 0, 2}, {0, 2, 1}};
  for (int index = 0; index < config.samples; ++index) {
    const bool glm_first = (index % 2 != 0) != config.glm_first;
    const auto &order = orders[index % 6];
    for (std::size_t position = 0; position < N; ++position) {
      const auto lib = N == 2 ? (position + glm_first) % 2 : order[position];
      const double ns =
          calls[lib](reps) / (static_cast<double>(config.count) * reps);
      if (!std::isfinite(ns) || ns <= 0)
        throw std::runtime_error("Invalid benchmark duration");
      result.times[lib].ns.push_back(ns);
    }
    if (!config.raw_output.empty()) {
      std::print(config.raw, "{},{},", name, index);
      if constexpr (N == 2)
        config.raw << (glm_first ? "GLM-first" : "M3-first");
      else
        config.raw << order[0] << order[1] << order[2];
      for (const auto &time : result.times)
        std::print(config.raw, ",{}", time.ns.back());
      config.raw << '\n';
    }
  }
  for (auto &time : result.times)
    std::sort(time.ns.begin(), time.ns.end());
  return result;
}

} // namespace
#endif
