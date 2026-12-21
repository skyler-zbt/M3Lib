import std;
import m3;
import m3.test.directx;

namespace {

using namespace test::directx;
namespace dx = test::dx_ref;
Runner runner;

template <int L, Q Qualifier>
void vectors() {
  using V = m3::Vec<L, float, Qualifier>;
  constexpr auto seed = 0x44584dU + L;
  std::mt19937 generator{seed};
  std::uniform_int_distribution<int> values{-24, 24};
  for (int sample = 0; sample < 128; ++sample) {
    V a, b;
    for (int i = 0; i < L; ++i) {
      a[i] = values(generator) / 8.0f;
      const int n = values(generator);
      b[i] = (n == 0 ? 1 : n) / 8.0f;
    }
    const auto da = as_dx(a), db = as_dx(b);
    const auto context = runner.with_context(
        std::format("{} seed={:#x} sample={} a={} b={}",
                    test::case_type<float>(L, Qualifier), seed, sample, a, b));
    runner.vector(a + b, dx::XMVectorAdd(da, db), "add");
    runner.vector(a - b, dx::XMVectorSubtract(da, db), "subtract");
    runner.vector(a * b, dx::XMVectorMultiply(da, db), "multiply");
    // Unused lanes must have nonzero denominators as well.
    const auto divisor =
        dx::XMVectorSelect(dx::XMVectorReplicate(1), db,
                           dx::XMVectorSelectControl(1, 1, L >= 3, L >= 4));
    runner.vector(a / b, dx::XMVectorDivide(da, divisor), "divide");
    runner.vector(m3::lerp(a, b, 0.25f), dx::XMVectorLerp(da, db, 0.25f),
                  "lerp");
    if constexpr (L == 2) {
      runner.check(m3::dot(a, b), dx::XMVectorGetX(dx::XMVector2Dot(da, db)),
                   "dot2");
      runner.check(m3::length(a), dx::XMVectorGetX(dx::XMVector2Length(da)),
                   "length2");
      runner.vector(m3::normalize(b), dx::XMVector2Normalize(db), "normalize2");
    } else if constexpr (L == 3) {
      runner.check(m3::dot(a, b), dx::XMVectorGetX(dx::XMVector3Dot(da, db)),
                   "dot3");
      runner.check(m3::length(a), dx::XMVectorGetX(dx::XMVector3Length(da)),
                   "length3");
      runner.vector(m3::normalize(b), dx::XMVector3Normalize(db), "normalize3");
      runner.vector(m3::cross(a, b), dx::XMVector3Cross(da, db), "cross3");
      const auto normal = m3::normalize(b);
      runner.vector(m3::reflect(a, normal),
                    dx::XMVector3Reflect(da, as_dx(normal)), "reflect3");
    } else {
      runner.check(m3::dot(a, b), dx::XMVectorGetX(dx::XMVector4Dot(da, db)),
                   "dot4");
      runner.check(m3::length(a), dx::XMVectorGetX(dx::XMVector4Length(da)),
                   "length4");
      runner.vector(m3::normalize(b), dx::XMVector4Normalize(db), "normalize4");
    }
  }
}

template <Q Qualifier>
void matrices() {
  using M = m3::Mat4<float, Qualifier>;
  using V = m3::Vec<4, float, Qualifier>;
  constexpr auto seed = 0x444d4154U;
  std::mt19937 generator{seed};
  std::uniform_int_distribution<int> values{-8, 8};
  for (int sample = 0; sample < 64; ++sample) {
    M a, b;
    for (int c = 0; c < 4; ++c)
      for (int r = 0; r < 4; ++r) {
        a(c, r) = values(generator) / 16.0f + (c == r ? 4.0f : 0.0f);
        b(c, r) = values(generator) / 16.0f + (c == r ? 4.0f : 0.0f);
      }
    const auto da = as_dx(a), db = as_dx(b);
    const auto context = runner.with_context(
        std::format("{} seed={:#x} sample={} columns(a)={} columns(b)={}",
                    test::case_type<float>(4, Qualifier), seed, sample,
                    a.to_column_major_array(), b.to_column_major_array()));
    runner.matrix(a * b, dx::XMMatrixMultiply(da, db), "A * B");
    runner.matrix(b * a, dx::XMMatrixMultiply(db, da), "B * A");
    auto compound = a;
    compound *= b;
    runner.matrix(compound, dx::XMMatrixMultiply(da, db), "A *= B");
    const auto reference = dx::XMMatrixInverse(nullptr, da);
    runner.matrix(m3::inverse(a), reference, "inverse");
    const auto checked = m3::try_inverse(a);
    runner.truth(checked.has_value(), "try_inverse succeeds");
    if (checked)
      runner.matrix(*checked, reference, "try_inverse");
    const V v{1, -2, 3, 1};
    // DirectXMath transforms row vectors; transpose for M3's column-vector
    // product.
    runner.vector(a * v,
                  dx::XMVector4Transform(as_dx(v), dx::XMMatrixTranspose(da)),
                  "M * v");
    runner.vector(v * a, dx::XMVector4Transform(as_dx(v), da), "v * M");
    const m3::Vec<3, float, Qualifier> point{1, -2, 3};
    runner.vector(
        m3::transform_point(a, point),
        dx::XMVector3TransformCoord(as_dx(point), dx::XMMatrixTranspose(da)),
        "point");
    runner.vector(
        m3::transform_direction(a, point),
        dx::XMVector3TransformNormal(as_dx(point), dx::XMMatrixTranspose(da)),
        "direction");
  }
}

template <Q Qualifier>
void qualifier() {
  vectors<2, Qualifier>();
  vectors<3, Qualifier>();
  vectors<4, Qualifier>();
  matrices<Qualifier>();
}

} // namespace

int main() {
  std::println("DirectXMath backend: scalar");
  qualifier<Q::aligned_none>();
  qualifier<Q::aligned_low>();
  qualifier<Q::aligned_medium>();
  qualifier<Q::aligned_high>();
  return runner.finish();
}
