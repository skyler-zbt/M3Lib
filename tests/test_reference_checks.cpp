import std;
import m3.test.checks;

template <typename T>
concept HasContext =
    requires(T &&checks) { std::forward<T>(checks).with_context("scope"); };

static_assert(HasContext<test::ScalarChecks &> &&
              !HasContext<test::ScalarChecks>);
static_assert(!std::movable<test::ScalarChecks::Context>);

int main() {
  test::ScalarChecks runner;
  std::string description = "base";
  {
    test::ScalarChecks::Context outer{description, "outer"};
    {
      test::ScalarChecks::Context inner{description, "inner"};
      runner.truth(description == "inner", "nested context");
    }
    runner.truth(description == "outer", "restore outer context");
  }
  runner.truth(description == "base", "restore original context");
  runner.truth(test::scalar_matches(-0.0f, -0.0f, true, false),
               "negative zero matches");
  runner.truth(!test::scalar_matches(+0.0f, -0.0f, true, false),
               "opposite zero signs");
  runner.truth(!test::scalar_matches(1e-8f, -0.0f, true, false),
               "nonzero within absolute tolerance");
  runner.truth(!test::scalar_matches(std::numeric_limits<float>::quiet_NaN(),
                                     0.0f, false, false),
               "unexpected NaN");
  constexpr auto nan = std::numeric_limits<float>::quiet_NaN();
  constexpr auto inf = std::numeric_limits<float>::infinity();
  constexpr auto limit = 64 * std::numeric_limits<float>::epsilon();
  runner.truth(test::scalar_matches(nan, nan, false, false), "expected NaN");
  runner.truth(!test::scalar_matches(1.f, nan, false, false), "finite vs NaN");
  for (const auto infinity : {inf, -inf}) {
    runner.truth(test::scalar_matches(infinity, infinity, false, false),
                 "same infinity");
    runner.truth(!test::scalar_matches(-infinity, infinity, false, false),
                 "opposite infinity");
    runner.truth(!test::scalar_matches(infinity, 0.f, false, false),
                 "unexpected infinity");
  }
  runner.truth(test::scalar_matches(limit, 0.f, false, false),
               "inclusive tolerance");
  runner.truth(
      !test::scalar_matches(std::nextafter(limit, inf), 0.f, false, false),
      "outside tolerance");
  constexpr auto largest = std::numeric_limits<std::uint64_t>::max();
  runner.truth(!test::scalar_matches(-1, largest, false, false),
               "signed vs unsigned");
  runner.truth(!test::scalar_matches(largest - 1, largest, false, false),
               "adjacent 64-bit integers");
  for (const float expected : {0x1p-30f, -0x1p-30f}) {
    runner.truth(test::scalar_matches(expected, expected, false, true),
                 "relative match for tiny input");
    runner.truth(!test::scalar_matches(0.0f, expected, false, true),
                 "relative check rejects a lost tiny result");
    runner.truth(!test::scalar_matches(-expected, expected, false, true),
                 "relative check rejects the wrong sign");
  }
  return runner.finish("Reference comparison controls", "known results");
}
