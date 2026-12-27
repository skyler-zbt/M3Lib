export module m3.vector:std_support;

import std;

import m3.detail.concepts;
import m3.detail.qualifier;
import :vec;

namespace std
{

template <int L, m3::c_Arithmetic T, m3::Qualifier Q>
struct tuple_size<m3::Vec<L, T, Q>> : integral_constant<std::size_t, static_cast<std::size_t>(L)>
{
};

template <std::size_t I, int L, m3::c_Arithmetic T, m3::Qualifier Q>
requires(I < static_cast<std::size_t>(L))
struct tuple_element<I, m3::Vec<L, T, Q>>
{
  using type = T;
};

template <int L, m3::c_Arithmetic T, m3::Qualifier Q>
requires std::formattable<T, char>
struct formatter<m3::Vec<L, T, Q>, char> : range_formatter<T, char>
{
  template <typename FormatContext>
  auto format(const m3::Vec<L, T, Q> &v, FormatContext &ctx) const
  {
    return range_formatter<T, char>::format(span<const T, L>{v.value_ptr(), L}, ctx);
  }
};

} // namespace std
