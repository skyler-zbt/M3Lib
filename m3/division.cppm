export module m3.division;

import std;

export namespace m3 {

enum class DivideReason { zero_divisor, quotient_out_of_range };

struct DivideError {
  DivideReason reason;
  // Vector lane or column-major element index (column * rows + row).
  std::size_t component;
};

template <typename T>
concept c_DivisionInteger =
    std::integral<T> && !std::same_as<std::remove_cv_t<T>, bool>;

} // namespace m3
