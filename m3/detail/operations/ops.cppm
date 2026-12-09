
export module m3.detail.operations.ops;

import std;

export namespace m3::detail {

// Unsigned intermediates preserve the low result bits through cancellation.
// +value accounts for integral promotions of the smaller component types.
template <typename T>
constexpr auto arithmetic_operand(T value) noexcept {
    if constexpr (std::is_integral_v<T>)
        return static_cast<std::make_unsigned_t<decltype(+value)>>(value);
    else
        return value;
}

struct Add {
    template <typename T>
    constexpr T operator()(T a, T b) const noexcept {
        return a + b;
    }
};
struct Sub {
    template <typename T>
    constexpr T operator()(T a, T b) const noexcept {
        return a - b;
    }
};
struct Mul {
    template <typename T>
    constexpr T operator()(T a, T b) const noexcept {
        return static_cast<T>(arithmetic_operand(a) * arithmetic_operand(b));
    }
};
struct Div {
    template <std::floating_point T>
    constexpr T operator()(T a, T b) const noexcept {
        return a / b;
    }
};

struct Neg {
    template <typename T>
    constexpr T operator()(T a) const noexcept {

        if constexpr (std::is_integral_v<T> && std::is_signed_v<T>) {
            if (a == std::numeric_limits<T>::lowest()) [[unlikely]] {
                std::abort();
            }
        }
        return -a;
    }
};

}
