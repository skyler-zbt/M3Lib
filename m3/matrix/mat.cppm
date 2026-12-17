export module m3.matrix.mat;

import std;

import m3.detail.concepts;
import m3.detail.qualifier;
import m3.matrix.base;
import m3.vector.vec;

export namespace m3 {

template <int C, int R, c_Arithmetic T, Qualifier Q = Qualifier::aligned_none>
  requires c_ValidMatrixSize<C, R>
class Mat : public detail::MatrixBase<C, R, T, Q> {
  using base_type = detail::MatrixBase<C, R, T, Q>;
  using base_type::base_type;

public:
  static constexpr int columns = C;
  static constexpr int rows = R;
  using value_type = T;
  using column_type = Vec<R, T, Q>;
  using qualifier_type = Qualifier;

  Mat() = default;
};

template <c_Arithmetic T, Qualifier Q = Qualifier::aligned_none>
using Mat2 = Mat<2, 2, T, Q>;

template <c_Arithmetic T, Qualifier Q = Qualifier::aligned_none>
using Mat3 = Mat<3, 3, T, Q>;

template <c_Arithmetic T, Qualifier Q = Qualifier::aligned_none>
using Mat4 = Mat<4, 4, T, Q>;

} // namespace m3
