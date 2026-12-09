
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

template <typename V>
concept c_VectorLike = requires {
  typename V::value_type;
  typename V::qualifier_type;
  { V::dimension } -> std::convertible_to<int>;
  requires std::default_initializable<V>;
  requires requires(V &v, const V &cv, std::size_t i) {
    { v[i] } -> std::same_as<typename V::value_type &>;
    { cv[i] } -> std::same_as<const typename V::value_type &>;
  };
};

template <typename M>
concept c_MatrixLike = requires {
  typename M::value_type;
  typename M::column_type;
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

template <int C, int R>
concept c_ValidMatrixSize = C == R && C >= 2 && C <= 4;
} // namespace m3
