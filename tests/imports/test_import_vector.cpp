import std;
import m3.vector;

static_assert(m3::c_VectorLike<m3::ivec2>);
static_assert(m3::c_DivisionInteger<int>);
static_assert(m3::c_Arithmetic<float>);
static_assert(m3::c_ValidVecDimension<3>);

constexpr bool check()
{
  int input[]{1, 3};
  int *ptr = input;
  const m3::ivec2 v{ptr, std::size(input)};
  const auto sum = v * 2 + v;
  const auto &[x, y] = sum;
  if (&x != &m3::get<0>(sum) || &y != &m3::get<1>(sum))
    return false;
  const auto result = m3::try_divide(v, m3::ivec2{1, 0});
  if (result || v / m3::ivec2{1, 0} != m3::ivec2{1, 0})
    return false;
  const m3::DivideError error = result.error();
  return sum.x() == 3 && sum.y() == 9 && error.component == 1 &&
         error.reason == m3::DivideReason::zero_divisor;
}

static_assert(check());

int main()
{
  return !check() || std::format("{}", m3::ivec2{1, 3}) != "[1, 3]";
}
