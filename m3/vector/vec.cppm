export module m3.vector:vec;

import std;

import m3.detail.concepts;
import m3.detail.constraints;
import m3.detail.qualifier;
export import :storage;

export namespace m3 {

template <int L, c_Arithmetic T, Qualifier Q = Qualifier::aligned_none>
  requires c_ValidVecDimension<L>
class Vec {
  template <typename... U>
  static constexpr bool invalid_boolean_components =
      std::same_as<T, bool> && ((detail::c_PointerArgument<U> ||
                                 std::is_array_v<std::remove_reference_t<U>>) ||
                                ...);

public:
  static constexpr int dimension = L;
  using value_type = T;
  using qualifier_type = Qualifier;

  Vec() = default;

  template <int M>
    requires(M != L)
  explicit Vec(const Vec<M, T, Q> &) = delete;

  constexpr explicit Vec(T scalar) noexcept { m_storage.m_data.fill(scalar); }

  /// @brief Copies L elements into the object.
  /// @pre ptr points to at least L elements of one scalar array.
  /// @note A null pointer calls std::abort. The length is unchecked.
  template <typename P>
    requires(std::is_pointer_v<std::remove_cvref_t<P>> &&
             std::convertible_to<P, const T *>)
  constexpr explicit Vec(P &&ptr) noexcept {
    if (ptr == nullptr) [[unlikely]]
      std::abort();
    std::copy_n(ptr, L, m_storage.m_data.begin());
  }

  /// @brief Prevents a mismatched pointer from selecting the bool constructor.
  template <typename P>
    requires(std::same_as<T, bool> && detail::c_PointerArgument<P> &&
             !std::convertible_to<P, const T *>)
  explicit Vec(P &&) = delete;

  template <std::size_t N>
    requires(N >= L)
  constexpr explicit Vec(const T (&values)[N]) noexcept
      : Vec(std::data(values)) {}

  template <typename U, std::size_t N>
    requires(N < L || !std::same_as<U, T>)
  explicit Vec(const U (&)[N]) = delete;

  template <typename A>
    requires std::is_unbounded_array_v<std::remove_reference_t<A>>
  explicit Vec(A &&) = delete;

  template <typename U, std::size_t N>
    requires(N != std::dynamic_extent && N >= L &&
             std::convertible_to<U (*)[], const T (*)[]>)
  constexpr explicit Vec(std::span<U, N> values) noexcept
      : Vec(values.data()) {}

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
    m_storage.m_data = {x, y};
  }

  constexpr Vec(const T &x, const T &y, const T &z) noexcept
    requires(L == 3)
  {
    m_storage.m_data = {x, y, z};
  }

  constexpr Vec(const T &x, const T &y, const T &z, const T &w) noexcept
    requires(L == 4)
  {
    m_storage.m_data = {x, y, z, w};
  }

  /// @return A borrowed pointer to the first of L contiguous elements.
  [[nodiscard]]
  constexpr T *value_ptr() & noexcept {
    return m_storage.m_data.data();
  }

  [[nodiscard]]
  constexpr const T *value_ptr() const & noexcept {
    return m_storage.m_data.data();
  }

  const T *value_ptr() const && = delete;

  /// @return A borrowed component reference for lvalues, a copy for rvalues.
  /// @note An out-of-range index calls std::abort.
  [[nodiscard]]
  constexpr decltype(auto) operator[](this auto &&self,
                                      std::size_t i) noexcept {
    if (i >= static_cast<std::size_t>(L)) [[unlikely]]
      std::abort();
    if constexpr (std::is_lvalue_reference_v<decltype(self)>)
      return (self.m_storage.m_data[i]);
    else
      return T(self.m_storage.m_data[i]);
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

private:
  detail::VectorStorage<L, T, Q> m_storage;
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
