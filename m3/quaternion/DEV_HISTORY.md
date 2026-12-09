# Quaternion Development History

## Key changes

### 2026-05-10 to 2026-08-12 · Plan quaternion support for 3D transforms

The May README listed quaternion support as a planned feature. The June roadmap placed `Quat` alongside 3D transforms and listed axis-angle construction, look rotation, Euler angles, and spherical interpolation. The August roadmap proposed a `m3.math:quaternion` partition for operations including interpolation, conjugation, vector rotation, and angle extraction. These entries establish the original scope of the proposal. [May README](https://github.com/skyler-zbt/M3Lib/blob/cc9b08243c7f9acfdb81253251763eda6fbbd39a/README.zh-CN.md#L39-L44) · [June roadmap](https://github.com/skyler-zbt/M3Lib/blob/7805d0595da34e5d337402a6969235638a1f439d/ROADMAP.md#L53-L60) · [August roadmap](https://github.com/skyler-zbt/M3Lib/blob/97bf807ab7e7338b13bcb5109b5c013de70a6986/ROADMAP.md#L133-L138)

### 2026-11-21 · Schedule implementation after the review fixes

The maintainer scheduled quaternion implementation after all issues confirmed in the current project review have been fixed and their regression tests pass. The proposed first increment covers identity, axis-angle construction, composition, rotating a vector, and conversion to a rotation matrix. Interpolation is proposed for a later increment. [Project decision](../../docs/DEV_HISTORY.md#2026-11-21--prioritize-repairs-to-the-cpu-math-api)

The review left the rotation convention, multiplication order, treatment of non-unit inputs, and external component order open. To check composition, it proposed two rotations about different axes. Under a right-handed active rotation convention, rotating `+Y` first about X by +90° and then about Y by +90° yields `+X`. Reversing the two rotations yields `+Z`. Both the quaternion and the converted matrix should reproduce the hand-calculated directions. A separate import/export check with four distinct components can detect ordering mistakes that an identity quaternion would hide.

### 2026-12-09 · Confirm the quaternion conventions and scope

The maintainer chose right-handed active rotation with column vectors. Axis-angle inputs use radians. A rotation of +π/2 about `+Z` takes `+X` to `+Y`. Hamilton multiplication applies the right operand first, so `a * b` applies `b` followed by `a`. Consequently `rotate(a * b, v)` agrees with `rotate(a, rotate(b, v))` and with `to_mat3(a) * to_mat3(b) * v`, up to floating-point rounding.

The first API includes `Quat<T, Q>` and the float alias `quat`. Default construction yields the identity rotation. Raw construction and export use the explicit `(x, y, z, w)` order, with `w` as the scalar component. Component accessors, conjugation, Hamilton products, vector rotation, and conversion to 3×3 and 4×4 rotation matrices complete the first increment. The component order provides a stable mapping for interoperation with other libraries.

Checked normalization accepts finite, nonzero four-component inputs. Checked axis-angle construction accepts a finite angle and a finite, nonzero axis, which it normalizes. Scaling before computing the norm allows both very large and very small finite inputs to be normalized. The vector and matrix rotation functions require a finite unit quaternion within floating-point precision. Hamilton products preserve the algebraic result, so callers accumulating rotations can normalize explicitly to correct drift.

### 2026-12-09 · Confirm quaternion storage for future Transform orientation

A later `Transform` will store its authoritative orientation as a unit quaternion. Euler angles will support input, editing, and display. Changing an Euler angle will update the stored quaternion. Composition and serialization will use that stored orientation. Euler conversion will define the axis order, whether rotations use moving or fixed axes, and how extraction behaves when multiple Euler triples represent the same orientation. Euler conversions and the `Transform` type follow the initial quaternion API.
