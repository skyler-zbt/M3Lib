#pragma once

#include <signal.h>

import std;

namespace test {
// Each fixture runs in its own process. Only SIGABRT indicates that the
// precondition fired; falling through, an unknown option or a crash must fail.
template <typename F>
int expect_abort(F fixture) {
    if (::signal(SIGABRT, [](int) { std::_Exit(0); }) == SIG_ERR)
        return 1;
    fixture();
    return 1;
}

template <typename Actual, typename Expected>
bool scalar_matches(Actual actual, Expected expected, bool signed_zero, bool relative_only) {
    if constexpr (std::is_integral_v<Actual> && std::is_integral_v<Expected>)
        return std::cmp_equal(+actual, +expected);
    const long double a = static_cast<long double>(actual);
    const long double e = static_cast<long double>(expected);
    if (std::isnan(e)) return std::isnan(a);
    if (std::isinf(e)) return a == e;
    if (!std::isfinite(a)) return false;
    if (signed_zero && e == 0)
        return a == 0 && std::signbit(a) == std::signbit(e);
    if constexpr (std::is_integral_v<Actual>) return a == e;
    const long double scale = relative_only ? std::abs(e) : std::max(1.0L, std::abs(e));
    return std::abs(a - e) <= 64.0L * std::numeric_limits<Actual>::epsilon() * scale;
}

struct ScalarChecks {
    std::uint64_t checks = 0;
    std::uint64_t failures = 0;
    template <typename Actual, typename Expected>
    void check(Actual actual, Expected expected, std::string_view name, bool signed_zero = false,
               bool relative_only = false) {
        ++checks;
        const long double a = static_cast<long double>(actual);
        const long double e = static_cast<long double>(expected);
        if (scalar_matches(actual, expected, signed_zero, relative_only))
            return;
        ++failures;
        if (failures <= 20)
            std::println(std::cerr, "{}: reference={}, M3={}", name, e, a);
    }

    template <typename Actual, typename Expected>
    void relative(Actual actual, Expected expected, std::string_view name) {
        check(actual, expected, name, false, true);
    }


    void truth(bool condition, std::string_view name) {
        check(condition, true, name);
    }
    int finish(std::string_view name, std::string_view reference) const {
        std::println("{} ({}): {} checks, {} failures", name, reference, checks, failures);
        return failures == 0 ? 0 : 1;
    }
};
}
