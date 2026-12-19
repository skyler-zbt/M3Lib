export module m3.matrix:mat;

import std;

import m3.detail.concepts;
import m3.detail.constraints;
import m3.detail.qualifier;
import m3.vector;
export import :storage;

export namespace m3 {

template <int C, int R, c_Arithmetic T, Qualifier Q = Qualifier::aligned_none>
  requires c_ValidMatrixSize<C, R>
class Mat {
public:
  static constexpr int columns = C;
  static constexpr int rows = R;
  using value_type = T;
  using column_type = Vec<R, T, Q>;
  using qualifier_type = Qualifier;

  Mat() = default;

  constexpr explicit Mat(T scalar) noexcept {
    for (std::size_t c = 0; c < static_cast<std::size_t>(C); ++c) {
      for (std::size_t r = 0; r < static_cast<std::size_t>(R); ++r)
        m_storage.m_columns[c][r] = (c == r) ? scalar : T{0};
    }
  }

  /// @brief Copies C * R column-major elements into the object.
  /// @pre ptr points to at least C * R elements of one scalar array.
  /// @note A null pointer calls std::abort. The length is unchecked.
  template <typename P>
    requires(std::is_pointer_v<std::remove_cvref_t<P>> &&
             std::convertible_to<P, const T *>)
  constexpr explicit Mat(P &&ptr) noexcept {
    if (ptr == nullptr) [[unlikely]]
      std::abort();
    for (std::size_t c = 0; c < static_cast<std::size_t>(C); ++c)
      std::copy_n(ptr + c * R, R, m_storage.m_columns[c].value_ptr());
  }

  /// @brief Prevents a mismatched pointer from selecting the bool constructor.
  template <typename P>
    requires(std::same_as<T, bool> && detail::c_PointerArgument<P> &&
             !std::convertible_to<P, const T *>)
  explicit Mat(P &&) = delete;

  template <std::size_t N>
    requires(N >= C * R)
  constexpr explicit Mat(const T (&values)[N]) noexcept
      : Mat(std::data(values)) {}

  template <typename U, std::size_t N>
    requires(N < C * R || !std::same_as<U, T>)
  explicit Mat(const U (&)[N]) = delete;

  template <typename A>
    requires std::is_unbounded_array_v<std::remove_reference_t<A>>
  explicit Mat(A &&) = delete;

  template <typename U, std::size_t N>
    requires(N != std::dynamic_extent && N >= C * R &&
             std::convertible_to<U (*)[], const T (*)[]>)
  constexpr explicit Mat(std::span<U, N> values) noexcept
      : Mat(values.data()) {}

  /// @return A borrowed column reference for lvalues, a copy for rvalues.
  /// @note An out-of-range index calls std::abort.
  [[nodiscard]]
  constexpr decltype(auto) operator[](this auto &&self,
                                      std::size_t c) noexcept {
    if (c >= static_cast<std::size_t>(C)) [[unlikely]]
      std::abort();
    if constexpr (std::is_lvalue_reference_v<decltype(self)>)
      return (self.m_storage.m_columns[c]);
    else
      return column_type(self.m_storage.m_columns[c]);
  }

  /// @return A borrowed element reference for lvalues, a copy for rvalues.
  /// @note An out-of-range index calls std::abort.
  [[nodiscard]]
  constexpr decltype(auto) operator()(this auto &&self, std::size_t c,
                                      std::size_t r) noexcept {
    if constexpr (std::is_lvalue_reference_v<decltype(self)>)
      return (self[c][r]);
    else
      return T(self[c][r]);
  }

  /// @return A borrowed view of column c. It expires with the matrix.
  /// @note An out-of-range column calls std::abort.
  [[nodiscard]]
  constexpr std::span<T, R> column_span(std::size_t c) & noexcept {
    return std::span<T, R>{(*this)[c].value_ptr(), R};
  }

  [[nodiscard]]
  constexpr std::span<const T, R> column_span(std::size_t c) const & noexcept {
    return std::span<const T, R>{(*this)[c].value_ptr(), R};
  }

  std::span<const T, R> column_span(std::size_t) const && = delete;

  /// @return A packed copy of the columns without inter-column padding.
  [[nodiscard]]
  constexpr std::array<T, C * R> to_column_major_array() const noexcept {
    std::array<T, C * R> scalars;
    for (std::size_t c = 0; c < static_cast<std::size_t>(C); ++c)
      std::copy_n(m_storage.m_columns[c].value_ptr(), R,
                  scalars.begin() + c * R);
    return scalars;
  }

private:
  detail::MatrixStorage<C, R, T, Q> m_storage;
};

template <c_Arithmetic T, Qualifier Q = Qualifier::aligned_none>
using Mat2 = Mat<2, 2, T, Q>;

template <c_Arithmetic T, Qualifier Q = Qualifier::aligned_none>
using Mat3 = Mat<3, 3, T, Q>;

template <c_Arithmetic T, Qualifier Q = Qualifier::aligned_none>
using Mat4 = Mat<4, 4, T, Q>;

} // namespace m3
