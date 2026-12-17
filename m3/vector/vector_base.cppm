export module m3.vector.base;

import std;

import m3.detail.concepts;
import m3.detail.qualifier;
import m3.vector.storage;

export namespace m3::detail {

template <int L, c_Arithmetic T, Qualifier Q>
  requires c_ValidVecDimension<L>
class VectorBase {
public:
  VectorBase() = default;

  template <int M>
    requires(M != L)
  explicit VectorBase(const VectorBase<M, T, Q> &) = delete;

  constexpr explicit VectorBase(T scalar) noexcept {
    m_storage.m_data.fill(scalar);
  }

  /// @brief Copies L elements into the object.
  /// @pre ptr points to at least L elements of one scalar array.
  /// @note A null pointer calls std::abort. The length is unchecked.
  template <typename P>
    requires(std::is_pointer_v<std::remove_cvref_t<P>> &&
             std::convertible_to<P, const T *>)
  constexpr explicit VectorBase(P &&ptr) noexcept {
    if (ptr == nullptr) [[unlikely]]
      std::abort();
    std::copy_n(ptr, L, m_storage.m_data.begin());
  }

  /// @brief Prevents a mismatched pointer from selecting the bool constructor.
  template <typename P>
    requires(std::same_as<T, bool> && c_PointerArgument<P> &&
             !std::convertible_to<P, const T *>)
  explicit VectorBase(P &&) = delete;

  template <std::size_t N>
    requires(N >= L)
  constexpr explicit VectorBase(const T (&values)[N]) noexcept
      : VectorBase(std::data(values)) {}

  template <typename U, std::size_t N>
    requires(N < L || !std::same_as<U, T>)
  explicit VectorBase(const U (&)[N]) = delete;

  template <typename A>
    requires std::is_unbounded_array_v<std::remove_reference_t<A>>
  explicit VectorBase(A &&) = delete;

  template <typename U, std::size_t N>
    requires(N != std::dynamic_extent && N >= L &&
             std::convertible_to<U (*)[], const T (*)[]>)
  constexpr explicit VectorBase(std::span<U, N> values) noexcept
      : VectorBase(values.data()) {}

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

protected:
  detail::VectorStorage<L, T, Q> m_storage;
};

} // namespace m3::detail
