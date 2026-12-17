export module m3.vector.vec;

import std;

import m3.detail.concepts;
import m3.detail.qualifier;
import m3.vector.base;

export namespace m3 {

template <int L, c_Arithmetic T, Qualifier Q = Qualifier::aligned_none>
  requires c_ValidVecDimension<L>
class Vec : public detail::VectorBase<L, T, Q> {
  using base_type = detail::VectorBase<L, T, Q>;

  template <typename... U>
  static constexpr bool invalid_boolean_components =
      std::same_as<T, bool> && ((detail::c_PointerArgument<U> ||
                                 std::is_array_v<std::remove_reference_t<U>>) ||
                                ...);

public:
  using base_type::base_type;
  static constexpr int dimension = L;
  using value_type = T;
  using qualifier_type = Qualifier;

  Vec() = default;

  /// @brief Requires an explicit boolean expression for pointer components.
  template <typename X = T, typename Y = T>
    requires(L == 2 && invalid_boolean_components<X, Y>)
  Vec(X &&, Y &&) = delete;

  template <typename X = T, typename Y = T, typename Z = T>
    requires(L == 3 && invalid_boolean_components<X, Y, Z>)
  Vec(X &&, Y &&, Z &&) = delete;

  template <typename X = T, typename Y = T, typename Z = T, typename W = T>
    requires(L == 4 && invalid_boolean_components<X, Y, Z, W>)
  Vec(X &&, Y &&, Z &&, W &&) = delete;

  constexpr Vec(const T &x, const T &y) noexcept
    requires(L == 2)
  {
    this->m_storage.m_data = {x, y};
  }

  constexpr Vec(const T &x, const T &y, const T &z) noexcept
    requires(L == 3)
  {
    this->m_storage.m_data = {x, y, z};
  }

  constexpr Vec(const T &x, const T &y, const T &z, const T &w) noexcept
    requires(L == 4)
  {
    this->m_storage.m_data = {x, y, z, w};
  }

  [[nodiscard]]
  constexpr decltype(auto) x(this auto &&self) noexcept {
    return std::forward<decltype(self)>(self)[0];
  }

  [[nodiscard]]
  constexpr decltype(auto) y(this auto &&self) noexcept
    requires(L >= 2)
  {
    return std::forward<decltype(self)>(self)[1];
  }

  [[nodiscard]]
  constexpr decltype(auto) z(this auto &&self) noexcept
    requires(L >= 3)
  {
    return std::forward<decltype(self)>(self)[2];
  }

  [[nodiscard]]
  constexpr decltype(auto) w(this auto &&self) noexcept
    requires(L >= 4)
  {
    return std::forward<decltype(self)>(self)[3];
  }

  [[nodiscard]]
  constexpr decltype(auto) r(this auto &&self) noexcept {
    return std::forward<decltype(self)>(self)[0];
  }

  [[nodiscard]]
  constexpr decltype(auto) g(this auto &&self) noexcept
    requires(L >= 2)
  {
    return std::forward<decltype(self)>(self)[1];
  }

  [[nodiscard]]
  constexpr decltype(auto) b(this auto &&self) noexcept
    requires(L >= 3)
  {
    return std::forward<decltype(self)>(self)[2];
  }

  [[nodiscard]]
  constexpr decltype(auto) a(this auto &&self) noexcept
    requires(L >= 4)
  {
    return std::forward<decltype(self)>(self)[3];
  }

  [[nodiscard]]
  constexpr decltype(auto) s(this auto &&self) noexcept {
    return std::forward<decltype(self)>(self)[0];
  }

  [[nodiscard]]
  constexpr decltype(auto) t(this auto &&self) noexcept
    requires(L >= 2)
  {
    return std::forward<decltype(self)>(self)[1];
  }

  [[nodiscard]]
  constexpr decltype(auto) p(this auto &&self) noexcept
    requires(L >= 3)
  {
    return std::forward<decltype(self)>(self)[2];
  }

  [[nodiscard]]
  constexpr decltype(auto) q(this auto &&self) noexcept
    requires(L >= 4)
  {
    return std::forward<decltype(self)>(self)[3];
  }
};

using vec2 = Vec<2, float>;
using vec3 = Vec<3, float>;
using vec4 = Vec<4, float>;

using ivec2 = Vec<2, int>;
using ivec3 = Vec<3, int>;
using ivec4 = Vec<4, int>;

} // namespace m3

export namespace std {

template <int L, m3::c_Arithmetic T, m3::Qualifier Q>
struct tuple_size<m3::Vec<L, T, Q>>
    : integral_constant<std::size_t, static_cast<std::size_t>(L)> {};

template <std::size_t I, int L, m3::c_Arithmetic T, m3::Qualifier Q>
  requires(I < static_cast<std::size_t>(L))
struct tuple_element<I, m3::Vec<L, T, Q>> {
  using type = T;
};

} // namespace std

export namespace std {

template <int L, m3::c_Arithmetic T, m3::Qualifier Q>
  requires std::formattable<T, char>
struct formatter<m3::Vec<L, T, Q>> {
  constexpr auto parse(format_parse_context &ctx) {
    auto it = ctx.begin();
    if (it != ctx.end() && *it != '}') {
      throw format_error("Vec formatter only supports {} (default)");
    }
    return it;
  }

  template <typename FormatContext>
  auto format(const m3::Vec<L, T, Q> &v, FormatContext &ctx) const {
    auto out = ctx.out();
    *out++ = '[';
    for (int i = 0; i < L; ++i) {
      if (i > 0) {
        *out++ = ',';
        *out++ = ' ';
      }
      out = std::format_to(out, "{}", v[i]);
    }
    *out++ = ']';
    return out;
  }
};

} // namespace std

export namespace m3 {

template <std::size_t I, int L, c_Arithmetic T, Qualifier Q>
  requires(I < static_cast<std::size_t>(L))
[[nodiscard]]
constexpr T &get(Vec<L, T, Q> &v) noexcept {
  return v[static_cast<std::size_t>(I)];
}

template <std::size_t I, int L, c_Arithmetic T, Qualifier Q>
  requires(I < static_cast<std::size_t>(L))
[[nodiscard]]
constexpr const T &get(const Vec<L, T, Q> &v) noexcept {
  return v[static_cast<std::size_t>(I)];
}

template <std::size_t I, int L, c_Arithmetic T, Qualifier Q>
  requires(I < static_cast<std::size_t>(L))
[[nodiscard]]
constexpr T &&get(Vec<L, T, Q> &&v) noexcept {
  return std::move(v[static_cast<std::size_t>(I)]);
}

template <std::size_t I, int L, c_Arithmetic T, Qualifier Q>
  requires(I < static_cast<std::size_t>(L))
[[nodiscard]]
constexpr const T &&get(const Vec<L, T, Q> &&v) noexcept {
  return std::move(v[static_cast<std::size_t>(I)]);
}

} // namespace m3
