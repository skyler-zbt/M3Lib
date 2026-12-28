# Quaternion Development History

[简体中文](DEV_HISTORY.zh-CN.md) · [Project history](../../docs/DEV_HISTORY.md) · [Quaternion rotations](../../docs/api/rotation.md) · [Rotation tests](../../tests/regression/test_quaternion.cpp)

## Key changes

### 2026-05-10 to 2026-08-12 · Plan quaternion support for 3D transforms

The [May README](https://github.com/skyler-zbt/M3Lib/blob/cc9b08243c7f9acfdb81253251763eda6fbbd39a/README.zh-CN.md#L39-L44) listed quaternion support as a planned feature. The [June proposal](https://github.com/skyler-zbt/M3Lib/blob/7805d0595da34e5d337402a6969235638a1f439d/ROADMAP.md#L53-L60) considered axis-angle construction, look rotation, Euler angles and spherical interpolation. The [August proposal](https://github.com/skyler-zbt/M3Lib/blob/97bf807ab7e7338b13bcb5109b5c013de70a6986/ROADMAP.md#L133-L138) suggested a dedicated `m3.math:quaternion` partition. The [December decision](#2026-12-09--confirm-the-quaternion-conventions-and-scope) narrowed the initial scope.

### 2026-11-21 · Schedule quaternion support after CPU math fixes

The [project plan](../../docs/DEV_HISTORY.md#2026-11-21--prioritize-repairs-to-the-cpu-math-api) prioritized repairs to the CPU math API. The quaternion proposal put basic rotations first and deferred interpolation. Rotation conventions, composition order, handling of non-unit inputs and external coefficient order remained open.

The proposed composition test used two rotations whose order affects the result. Under right-handed active rotation, starting with +Y and rotating +90° about X and then +90° about Y gives +X. Reversing the order gives +Z. The [rotation tests](../../tests/regression/test_quaternion.cpp) check both orders, compare quaternion and matrix results, and use four distinct coefficients to catch ordering errors that the identity quaternion would hide.

### 2026-12-09 · Confirm the quaternion conventions and scope

The design adopted right-handed active rotations, column vectors and radians. A positive quarter-turn about +Z sends +X to +Y. For unit quaternions, the Hamilton product `a * b` applies `b` first, then `a`. Up to floating-point rounding, `rotate(a * b, v)` agrees with `rotate(a, rotate(b, v))` and `to_mat3(a) * to_mat3(b) * v`.

The first implementation, recorded on 2026-12-10 in commit `235bbb2`, included `Quat<T, Q>` and its `float` alias `quat`. Default construction gives the identity rotation. `from_xyzw` and `to_xyzw` use the order `(x, y, z, w)`, with the scalar component last. The [rotation API](../../docs/api/rotation.md) also covers component access, conjugation, composition, checked normalization and axis-angle construction, vector rotation and conversion to 3×3 and 4×4 matrices.

`try_normalize` accepts a finite, nonzero quaternion. `try_from_axis_angle` takes a finite angle and normalizes a finite, nonzero axis. Scaling before computing the norm supports very large finite inputs and, with gradual underflow, nonzero subnormal inputs. Hamilton products preserve the computed coefficients. Callers accumulating rotations can use `try_normalize` to correct drift. `rotate`, `to_mat3` and `to_mat4` require a finite unit quaternion within floating-point precision.

### 2026-12-09 · Confirm quaternion storage for future Transform orientation

The proposed `Transform` design uses a unit quaternion to store orientation for composition and serialization. Euler angles serve as an input, editing and display format. The proposal left the axis order, choice of fixed or moving axes, output ranges and handling of singular orientations open. The initial quaternion API did not include `Transform` or Euler conversions.

### 2026-12-18 · Identify the quaternion in the axis-angle function name

The free function `try_from_axis_angle` became [`try_quat_from_axis_angle`](../../docs/api/rotation.md#try_quat_from_axis_angle). Its name makes the quaternion result clear even when the caller uses `auto`. Axis normalization, angle units and error handling stayed the same.

### 2026-12-27 · Format raw quaternion coefficients

The [`m3.quaternion` interface](quaternion.cppm) re-exports two partitions. [`m3.quaternion:quat`](quat.cppm) defines `Quat`, the `quat` alias, multiplication and conjugation. [`m3.quaternion:std_support`](std_support.cppm) imports the type partition and defines the `std::formatter` specialization.

The quaternion formatter passes the array from `to_xyzw()` to `std::range_formatter`. The `xyzw` prefix identifies the coefficient order. Formatting preserves the original coefficients so that non-unit quaternions can be inspected directly.

### 2026-12-28 · Check the rotation produced by a large axis-angle input

At `21a13f8`, a test rotated the positive X axis about the positive Z axis by 2⁶⁴ radians using `long double` with 64 bits of significand precision. On Windows x64, [`try_quat_from_axis_angle`](../../docs/api/rotation.md#try_quat_from_axis_angle) succeeded in Debug and Release with GCC 16.2.0 and libstdc++, and with Clang 23.1.8 using either libc++ or libstdc++. The squared quaternion norm differed from one by about one machine epsilon.

The first two components of the rotated vector were approximately `(-0.949812, 0.312821)`. An independent high-precision calculation gave approximately `(-0.999722, 0.023599)`. Evaluating the half-angle sine and cosine directly showed the same coefficient errors. Checking unit length alone missed the angular error.
