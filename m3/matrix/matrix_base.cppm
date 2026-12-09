export module m3.matrix.base;

import std;

import m3.detail;
import m3.matrix.storage;
import m3.vector.vec;

export namespace m3::detail {

template <int C, int R, typename T, Qualifier Q>
  requires c_ValidMatrixSize<C, R>
class MatrixBase {
public:
  MatrixBase() = default;
  MatrixBase(const MatrixBase &) = default;

  constexpr explicit MatrixBase(T scalar) noexcept {
    for (std::size_t c = 0; c < static_cast<std::size_t>(C); ++c) {
      for (std::size_t r = 0; r < static_cast<std::size_t>(R); ++r)
        m_storage.m_columns[c][r] = (c == r) ? scalar : T{0};
    }
  }

  // The input points into one array of at least C * R column-major scalars.
  template <typename P>
    requires(std::is_pointer_v<std::remove_cvref_t<P>> &&
             std::convertible_to<P, const T *>)
  constexpr explicit MatrixBase(P &&ptr) noexcept {
    if (ptr == nullptr) [[unlikely]]
      std::abort();
    for (std::size_t c = 0; c < static_cast<std::size_t>(C); ++c)
      std::copy_n(ptr + c * R, R, m_storage.m_columns[c].value_ptr());
  }

  template <std::size_t N>
    requires(N >= C * R)
  constexpr explicit MatrixBase(const T (&values)[N]) noexcept
      : MatrixBase(std::data(values)) {}

  template <typename U, std::size_t N>
    requires(N < C * R || !std::same_as<U, T>)
  explicit MatrixBase(const U (&)[N]) = delete;

  template <typename A>
    requires std::is_unbounded_array_v<std::remove_reference_t<A>>
  explicit MatrixBase(A &&) = delete;

  template <typename U, std::size_t N>
    requires(N != std::dynamic_extent && N >= C * R &&
             std::convertible_to<U (*)[], const T (*)[]>)
  constexpr explicit MatrixBase(std::span<U, N> values) noexcept
      : MatrixBase(values.data()) {}

  constexpr decltype(auto) operator[](this auto &&self, std::size_t c) noexcept
  /* pre(c < static_cast<std::size_t>(C)) */ {
    if (c >= static_cast<std::size_t>(C)) [[unlikely]]
      std::abort();
    if constexpr (std::is_lvalue_reference_v<decltype(self)>)
      return (self.m_storage.m_columns[c]);
    else
      return Vec<R, T, Q>(self.m_storage.m_columns[c]);
  }

  constexpr decltype(auto) operator()(this auto &&self, std::size_t c,
                                      std::size_t r) noexcept
  /* pre(c < static_cast<std::size_t>(C) && r < static_cast<std::size_t>(R)) */
  {
    if constexpr (std::is_lvalue_reference_v<decltype(self)>)
      return (self[c][r]);
    else
      return T(self[c][r]);
  }

  [[nodiscard]] constexpr std::span<T, R>
  column_span(std::size_t c) & noexcept {
    return std::span<T, R>{(*this)[c].value_ptr(), R};
  }

  [[nodiscard]] constexpr std::span<const T, R>
  column_span(std::size_t c) const & noexcept {
    return std::span<const T, R>{(*this)[c].value_ptr(), R};
  }

  std::span<const T, R> column_span(std::size_t) const && = delete;

  [[nodiscard]] constexpr std::array<T, C * R>
  to_column_major_array() const noexcept {
    std::array<T, C * R> scalars;
    for (std::size_t c = 0; c < static_cast<std::size_t>(C); ++c)
      std::copy_n(m_storage.m_columns[c].value_ptr(), R,
                  scalars.begin() + c * R);
    return scalars;
  }

protected:
  detail::MatrixStorage<C, R, T, Q> m_storage;
};

} // namespace m3::detail
