module;
#include <signal.h>

export module m3.test.checks;

import std;
import m3;

export namespace test {

template <typename T>
std::string case_type(int dimension, m3::Qualifier qualifier) {
  constexpr std::array qualifiers{"aligned_none", "aligned_low",
                                  "aligned_medium", "aligned_high"};
  const char *type = typeid(T).name();
  if constexpr (std::same_as<T, float>)
    type = "float";
  if constexpr (std::same_as<T, double>)
    type = "double";
  if constexpr (std::same_as<T, long double>)
    type = "long double";
  if constexpr (std::same_as<T, int>)
    type = "int";
  return std::format("type={} dimension={} qualifier={}", type, dimension,
                     qualifiers.at(static_cast<std::size_t>(qualifier)));
}

// Each fixture runs in its own process. Only SIGABRT indicates that the
// precondition fired; falling through, an unknown option or a crash must fail.
template <typename F>
[[nodiscard]]
int expect_abort(F fixture) {
  std::set_terminate([] [[noreturn]] { std::_Exit(3); });
  if (::signal(SIGABRT, [] [[noreturn]] (int) { std::_Exit(0); }) == SIG_ERR)
    return 1;
  fixture();
  return 1;
}

template <typename Actual, typename Expected>
[[nodiscard]]
bool scalar_matches(Actual actual, Expected expected, bool signed_zero,
                    bool relative_only) {
  if constexpr (std::is_integral_v<Actual> && std::is_integral_v<Expected>)
    return std::cmp_equal(+actual, +expected);
  const long double a = static_cast<long double>(actual);
  const long double e = static_cast<long double>(expected);
  if (std::isnan(e))
    return std::isnan(a);
  if (std::isinf(e))
    return a == e;
  if (!std::isfinite(a))
    return false;
  if (signed_zero && e == 0)
    return a == 0 && std::signbit(a) == std::signbit(e);
  if constexpr (std::is_integral_v<Actual>)
    return a == e;
  const long double scale =
      relative_only ? std::abs(e) : std::max(1.0L, std::abs(e));
  return std::abs(a - e) <=
         64.0L * std::numeric_limits<Actual>::epsilon() * scale;
}

struct ScalarChecks {
  std::uint64_t checks = 0;
  std::uint64_t failures = 0;

  class Context {
  public:
    Context(std::string &current, std::string description)
        : m_current(current),
          m_previous(std::exchange(current, std::move(description))) {}

    Context(const Context &) = delete;
    Context(Context &&) = delete;
    Context &operator=(const Context &) = delete;
    Context &operator=(Context &&) = delete;

    ~Context() { m_current = std::move(m_previous); }

  private:
    std::string &m_current;
    std::string m_previous;
  };

  [[nodiscard]]
  Context with_context(std::string description) & {
    return Context{m_context, std::move(description)};
  }

  template <typename Actual, typename Expected>
  void check(Actual actual, Expected expected, std::string_view name,
             bool signed_zero = false, bool relative_only = false) {
    ++checks;
    if (scalar_matches(actual, expected, signed_zero, relative_only))
      return;
    ++failures;
    if (failures <= 20) {
      std::println(std::cerr, "{}: reference={}, M3={}{}{}", name, +expected,
                   +actual, m_context.empty() ? "" : " | ", m_context);
    }
  }

  template <typename Actual, typename Expected>
  void relative(Actual actual, Expected expected, std::string_view name) {
    check(actual, expected, name, false, true);
  }

  void truth(bool condition, std::string_view name) {
    check(condition, true, name);
  }

  [[nodiscard]]
  int finish(std::string_view name, std::string_view reference) const {
    std::println("{} ({}): {} checks, {} failures", name, reference, checks,
                 failures);
    return failures == 0 ? 0 : 1;
  }

private:
  std::string m_context;
};

} // namespace test
