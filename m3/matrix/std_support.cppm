export module m3.matrix:std_support;

import std;

import m3.detail.concepts;
import m3.detail.qualifier;
import m3.vector;
import :mat;

namespace std
{

template <int C, int R, m3::c_Arithmetic T, m3::Qualifier Q>
requires std::formattable<m3::Vec<R, T, Q>, char>
struct formatter<m3::Mat<C, R, T, Q>, char> : range_formatter<m3::Vec<R, T, Q>, char>
{
  constexpr formatter()
  {
    this->set_brackets("cols[", "]");
  }

  template <typename FormatContext>
  auto format(const m3::Mat<C, R, T, Q> &m, FormatContext &ctx) const
  {
    using Column = m3::Vec<R, T, Q>;
    return range_formatter<Column, char>::format(span<const Column, C>{&m[0], C}, ctx);
  }
};

} // namespace std
