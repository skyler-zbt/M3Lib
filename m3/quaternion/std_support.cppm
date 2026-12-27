export module m3.quaternion:std_support;

import std;

import m3.detail.concepts;
import m3.detail.qualifier;
import :quat;

namespace std
{

template <m3::c_FloatingPoint T, m3::Qualifier Q>
requires std::formattable<T, char>
struct formatter<m3::Quat<T, Q>, char> : range_formatter<T, char>
{
  constexpr formatter()
  {
    this->set_brackets("xyzw[", "]");
  }

  template <typename FormatContext>
  auto format(const m3::Quat<T, Q> &q, FormatContext &ctx) const
  {
    return range_formatter<T, char>::format(q.to_xyzw(), ctx);
  }
};

} // namespace std
