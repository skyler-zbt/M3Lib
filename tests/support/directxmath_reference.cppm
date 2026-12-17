module;

// MinGW also ships a partial DirectXMath.h without the vector implementation.
#if __has_include("../third_party/DirectXMath/Inc/DirectXMath.h") &&           \
                  __has_include(                                               \
                      "../third_party/DirectXMath/Inc/DirectXMathVector.inl")
#define M3_TEST_HAS_DIRECTXMATH
// Include standard headers before the SAL annotations in DirectXMath.
#include <algorithm>
#include <format>
#include <iterator>
#include <utility>

#ifndef _XM_NO_INTRINSICS_
#define _XM_NO_INTRINSICS_
#endif
#include "../third_party/DirectXMath/Inc/DirectXMath.h"
#elif !defined(MCPP_FEATURE_TEST_SUPPORT)
#error                                                                         \
    "DirectXMath is required for this target. Run python tests/clone_directxmath.py."
#endif

export module m3.test.directx;

import std;
import m3;
export import m3.test.checks;

#ifdef M3_TEST_HAS_DIRECTXMATH
export namespace test::dx_ref {

inline constexpr int version = DIRECTX_MATH_VERSION;
inline constexpr float half_pi = std::numbers::pi_v<float> / 2;

using DirectX::XMMATRIX;
using DirectX::XMMatrixInverse;
using DirectX::XMMatrixMultiply;
using DirectX::XMMatrixRotationQuaternion;
using DirectX::XMMatrixTranspose;
using DirectX::XMQuaternionMultiply;
using DirectX::XMQuaternionRotationAxis;
using DirectX::XMVECTOR;
using DirectX::XMVector2Dot;
using DirectX::XMVector2Length;
using DirectX::XMVector2Normalize;
using DirectX::XMVector3Cross;
using DirectX::XMVector3Dot;
using DirectX::XMVector3Length;
using DirectX::XMVector3Normalize;
using DirectX::XMVector3Reflect;
using DirectX::XMVector3Refract;
using DirectX::XMVector3Rotate;
using DirectX::XMVector3TransformCoord;
using DirectX::XMVector3TransformNormal;
using DirectX::XMVector4Dot;
using DirectX::XMVector4Length;
using DirectX::XMVector4Normalize;
using DirectX::XMVector4Transform;
using DirectX::XMVectorAdd;
using DirectX::XMVectorClamp;
using DirectX::XMVectorDivide;
using DirectX::XMVectorGetByIndex;
using DirectX::XMVectorGetX;
using DirectX::XMVectorLerp;
using DirectX::XMVectorMultiply;
using DirectX::XMVectorReplicate;
using DirectX::XMVectorSelect;
using DirectX::XMVectorSelectControl;
using DirectX::XMVectorSetW;
using DirectX::XMVectorSetZ;
using DirectX::XMVectorSplatX;
using DirectX::XMVectorSqrt;
using DirectX::XMVectorSubtract;

} // namespace test::dx_ref

export namespace test::directx {

using Q = m3::Qualifier;

template <int L, Q Qualifier>
DirectX::XMVECTOR as_dx(const m3::Vec<L, float, Qualifier> &v) {
  DirectX::XMFLOAT4 storage{};
  float lanes[4]{};
  for (int i = 0; i < L; ++i)
    lanes[i] = v[i];
  storage = {lanes[0], lanes[1], lanes[2], lanes[3]};
  return DirectX::XMLoadFloat4(&storage);
}

// Preserve mathematical coefficients: M3 indexes (column, row), XMFLOAT4X4
// [row][column]. This is not a raw layout cast, and it does not transpose the
// mathematical matrix.
template <Q Qualifier>
DirectX::XMMATRIX as_dx(const m3::Mat4<float, Qualifier> &m) {
  DirectX::XMFLOAT4X4 stored;
  for (int row = 0; row < 4; ++row)
    for (int column = 0; column < 4; ++column)
      stored.m[row][column] = m(column, row);
  return DirectX::XMLoadFloat4x4(&stored);
}

struct Runner : ScalarChecks {
  template <int L, Q Qualifier>
  void vector(const m3::Vec<L, float, Qualifier> &actual,
              DirectX::FXMVECTOR expected, std::string_view name) {
    DirectX::XMFLOAT4 stored;
    DirectX::XMStoreFloat4(&stored, expected);
    const float lanes[]{stored.x, stored.y, stored.z, stored.w};
    for (int i = 0; i < L; ++i)
      check(actual[i], lanes[i], std::format("{}[{}]", name, i));
  }

  template <Q Qualifier>
  void matrix(const m3::Mat4<float, Qualifier> &actual,
              DirectX::FXMMATRIX expected, std::string_view name) {
    DirectX::XMFLOAT4X4 stored;
    DirectX::XMStoreFloat4x4(&stored, expected);
    for (int row = 0; row < 4; ++row)
      for (int column = 0; column < 4; ++column)
        check(actual(column, row), stored.m[row][column],
              std::format("{}[{}][{}]", name, column, row));
  }

  [[nodiscard]]
  int finish() const {
    return ScalarChecks::finish(
        "DirectXMath reference",
        std::format("version {}; scalar", dx_ref::version));
  }
};

} // namespace test::directx
#endif
