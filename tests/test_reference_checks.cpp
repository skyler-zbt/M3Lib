#include "support/reference_checks.hpp"

int main() {
  test::ScalarChecks runner;
  runner.truth(test::scalar_matches(-0.0f, -0.0f, true, false),
               "negative zero matches");
  runner.truth(!test::scalar_matches(+0.0f, -0.0f, true, false),
               "opposite zero signs");
  runner.truth(!test::scalar_matches(1e-8f, -0.0f, true, false),
               "nonzero within absolute tolerance");
  runner.truth(!test::scalar_matches(std::numeric_limits<float>::quiet_NaN(),
                                     0.0f, false, false),
               "unexpected NaN");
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
