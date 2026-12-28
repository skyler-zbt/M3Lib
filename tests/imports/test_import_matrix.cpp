import std;
import m3.matrix;

using M = m3::Mat2<int, m3::Qualifier::aligned_none>;
static_assert(m3::c_MatrixLike<M> && m3::c_VectorLike<M::column_type>);
static_assert(m3::c_DivisionInteger<int> && m3::c_ValidMatrixSize<2, 2>);
static_assert(std::tuple_size_v<M::column_type> == 2);
static_assert(std::same_as<std::tuple_element_t<1, M::column_type>, int>);

constexpr bool check()
{
  const int values[]{1, 2, 3, 4};
  const int *ptr = values;
  M matrix{ptr, std::size(values)};
  M::column_type &column = matrix[1];
  auto &[x, y] = column;
  x = 5;
  if (&x != &column.x() || &y != &column.y())
    return false;
  const auto product = matrix * M::column_type{1, 1};
  auto result = m3::try_divide(matrix, 0);
  if (result || matrix / 0 != M{} || m3::component_divide(matrix, matrix)(1, 0) != 1)
    return false;
  const m3::DivideError error = result.error();
  return product[0] == 6 && product[1] == 6 && matrix.to_column_major_array()[2] == 5 &&
         matrix.column_span(1)[0] == 5 && error.reason == m3::DivideReason::zero_divisor;
}

static_assert(check());

int main()
{
  const int values[]{1, 2, 3, 4};
  const M matrix{values};
  return !check() || std::format("{}", matrix[1]) != "[3, 4]" ||
         std::format("{}", matrix) != "cols[[1, 2], [3, 4]]";
}
