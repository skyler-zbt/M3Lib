#pragma once

#include "directxmath_headers.hpp"

import std;
import m3;

#include "reference_checks.hpp"

namespace test::directx {
namespace dx = DirectX;
using Q = m3::Qualifier;
template <int L, Q Qualifier>
dx::XMVECTOR as_dx(const m3::Vec<L, float, Qualifier> &v) {
  dx::XMFLOAT4 storage{};
  float lanes[4]{};
  for (int i = 0; i < L; ++i)
    lanes[i] = v[i];
  storage = {lanes[0], lanes[1], lanes[2], lanes[3]};
  return dx::XMLoadFloat4(&storage);
}

// Preserve mathematical coefficients: M3 indexes (column, row), XMFLOAT4X4
// [row][column]. This is not a raw layout cast, and it does not transpose the
// mathematical matrix.
template <Q Qualifier> dx::XMMATRIX as_dx(const m3::Mat4<float, Qualifier> &m) {
  dx::XMFLOAT4X4 stored;
  for (int row = 0; row < 4; ++row)
    for (int column = 0; column < 4; ++column)
      stored.m[row][column] = m(column, row);
  return dx::XMLoadFloat4x4(&stored);
}

struct Runner : ScalarChecks {
  template <int L, Q Qualifier>
  void vector(const m3::Vec<L, float, Qualifier> &actual,
              dx::FXMVECTOR expected, std::string_view name) {
    dx::XMFLOAT4 stored;
    dx::XMStoreFloat4(&stored, expected);
    const float lanes[]{stored.x, stored.y, stored.z, stored.w};
    for (int i = 0; i < L; ++i)
      check(actual[i], lanes[i], std::format("{}[{}]", name, i));
  }

  template <Q Qualifier>
  void matrix(const m3::Mat4<float, Qualifier> &actual, dx::FXMMATRIX expected,
              std::string_view name) {
    dx::XMFLOAT4X4 stored;
    dx::XMStoreFloat4x4(&stored, expected);
    for (int row = 0; row < 4; ++row)
      for (int column = 0; column < 4; ++column)
        check(actual(column, row), stored.m[row][column],
              std::format("{}[{}][{}]", name, column, row));
  }

  int finish() const {
    return ScalarChecks::finish(
        "DirectXMath reference",
        std::format("version {}; scalar", DIRECTX_MATH_VERSION));
  }
};
} // namespace test::directx
