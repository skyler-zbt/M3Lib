import std;
import m3.quaternion;

static_assert(m3::c_FloatingPoint<float>);
constexpr auto q = m3::Quat<float, m3::Qualifier::aligned_none>::from_xyzw(1.f, 0.f, 0.f, 0.f);
static_assert((q * m3::conjugate(q)).w() == 1.f);

int main()
{
  return (q * m3::quat{}).x() != 1.f || std::format("{}", q) != "xyzw[1, 0, 0, 0]";
}
