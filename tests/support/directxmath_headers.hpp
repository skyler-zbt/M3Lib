#pragma once

// Include standard headers before SAL annotations (see DirectXMath's GCC
// guidance).
#include <algorithm>
#include <format>
#include <iterator>
#include <utility>
// Use the scalar reference on every compiler while M3 has no explicit SIMD
// backend.
#ifndef _XM_NO_INTRINSICS_
#define _XM_NO_INTRINSICS_
#endif
#include <DirectXMath.h>
