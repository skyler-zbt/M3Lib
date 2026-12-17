export module m3.detail.concepts;

import std;

export namespace m3 {

template <typename T>
concept c_Arithmetic =
    std::is_arithmetic_v<T> && std::same_as<T, std::remove_cv_t<T>>;

template <typename T>
concept c_FloatingPoint = std::floating_point<T>;

template <int L>
concept c_ValidVecDimension = (L >= 1 && L <= 4);

template <int C, int R>
concept c_ValidMatrixSize = C == R && C >= 2 && C <= 4;

/// @brief Recognizes a fixed-size vector shape. Algorithms may require Vec.
template <typename V>
concept c_VectorLike = requires {
  typename V::value_type;
  typename V::qualifier_type;
  typename std::integral_constant<int, V::dimension>;
  requires c_ValidVecDimension<V::dimension>;
  requires c_Arithmetic<typename V::value_type>;
  requires std::default_initializable<V>;
  requires requires(V &v, const V &cv, std::size_t i) {
    { v[i] } -> std::same_as<typename V::value_type &>;
    { cv[i] } -> std::same_as<const typename V::value_type &>;
  };
};

template <typename M>
concept c_MatrixLike = requires {
  typename M::value_type;
  requires c_VectorLike<typename M::column_type>;
  typename std::integral_constant<int, M::columns>;
  typename std::integral_constant<int, M::rows>;
  requires c_ValidMatrixSize<M::columns, M::rows>;
  requires(M::column_type::dimension == M::rows);
  requires std::same_as<typename M::column_type::value_type,
                        typename M::value_type>;
  typename M::qualifier_type;
  requires std::same_as<decltype(M::columns), const int>;
  requires std::same_as<decltype(M::rows), const int>;
  requires std::default_initializable<M>;
  requires c_Arithmetic<typename M::value_type>;
  requires requires(M &m, const M &cm, std::size_t i) {
    { m[i] } -> std::same_as<typename M::column_type &>;
    { cm[i] } -> std::same_as<const typename M::column_type &>;
  };
};

} // namespace m3

export namespace m3::detail {

template <typename P>
concept c_PointerArgument = std::is_pointer_v<std::remove_cvref_t<P>> ||
                            std::is_member_pointer_v<std::remove_cvref_t<P>> ||
                            std::is_null_pointer_v<std::remove_cvref_t<P>> ||
                            std::is_function_v<std::remove_reference_t<P>>;

} // namespace m3::detail
