#include "support/reference_checks.hpp"

int main() {
    test::ScalarChecks runner;
    runner.truth(test::scalar_matches(-0.0f, -0.0f, true, false), "negative zero matches");
    runner.truth(!test::scalar_matches(+0.0f, -0.0f, true, false), "opposite zero signs");
    runner.truth(!test::scalar_matches(1e-8f, -0.0f, true, false), "nonzero within absolute tolerance");
    runner.truth(!test::scalar_matches(std::numeric_limits<float>::quiet_NaN(), 0.0f, false, false),
                 "unexpected NaN");
    return runner.finish("Reference comparison controls", "known results");
}
