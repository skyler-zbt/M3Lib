export module m3.detail:ops;

import std;
import m3.division;

export namespace m3::detail
{

// Unsigned intermediates preserve the low result bits through cancellation.
// +value accounts for integral promotions of the smaller component types.
template <typename T>
constexpr auto arithmetic_operand(T value) noexcept
{
  if constexpr (std::is_integral_v<T>)
    return static_cast<std::make_unsigned_t<decltype(+value)>>(value);
  else
    return value;
}

struct Add
{
  template <typename T>
  constexpr T operator()(T a, T b) const noexcept
  {
    return static_cast<T>(arithmetic_operand(a) + arithmetic_operand(b));
  }
};

struct Sub
{
  template <typename T>
  constexpr T operator()(T a, T b) const noexcept
  {
    return static_cast<T>(arithmetic_operand(a) - arithmetic_operand(b));
  }
};

struct Mul
{
  template <typename T>
  constexpr T operator()(T a, T b) const noexcept
  {
    return static_cast<T>(arithmetic_operand(a) * arithmetic_operand(b));
  }
};

template <typename T>
concept c_DivisionScalar = std::floating_point<T> || c_DivisionInteger<T>;

// Check the quotient in the component type, even for operands promoted to int.
template <c_DivisionInteger T>
[[nodiscard]]
constexpr std::expected<T, DivideReason> try_quotient(T a, T b) noexcept
{
  if (b == 0)
    return std::unexpected(DivideReason::zero_divisor);
  if constexpr (std::is_signed_v<T>)
  {
    if (a == std::numeric_limits<T>::lowest() && b == T{-1})
      return std::unexpected(DivideReason::quotient_out_of_range);
  }
  return static_cast<T>(a / b);
}

struct Div
{
  template <c_DivisionInteger T>
  constexpr T operator()(T a, T b) const noexcept
  {
    const auto quotient = try_quotient(a, b);
    if (quotient)
      return *quotient;
    return quotient.error() == DivideReason::zero_divisor ? T{} : std::numeric_limits<T>::max();
  }

  template <std::floating_point T>
  constexpr T operator()(T a, T b) const noexcept
  {
    if (b == T{0}) [[unlikely]]
    {
      if (a == T{0} || std::isnan(a))
        return std::numeric_limits<T>::quiet_NaN();
      constexpr T infinity = std::numeric_limits<T>::infinity();
      return std::signbit(a) != std::signbit(b) ? -infinity : infinity;
    }
    if consteval
    {
      // Generating a new NaN by division is not a constant expression.
      if (std::isinf(a) && std::isinf(b))
        return std::numeric_limits<T>::quiet_NaN();
    }
    return a / b;
  }
};

struct Neg
{
  template <typename T>
  constexpr T operator()(T a) const noexcept
  {
    if constexpr (std::is_integral_v<T>)
      return Sub{}(T{}, a);
    else
      return -a;
  }
};

} // namespace m3::detail
