# Quaternion Development History

## Key changes

### 2026-05-10 to 2026-08-12 · Plan quaternion support for 3D transforms

The May README listed quaternion support as a planned feature. The June roadmap placed `Quat` alongside 3D transforms and listed axis-angle construction, look rotation, Euler angles, and spherical interpolation. The August roadmap proposed a `m3.math:quaternion` partition for operations including interpolation, conjugation, vector rotation, and angle extraction. These entries establish the original scope of the proposal. [May README](https://github.com/skyler-zbt/M3Lib/blob/cc9b08243c7f9acfdb81253251763eda6fbbd39a/README.zh-CN.md#L39-L44) · [June roadmap](https://github.com/skyler-zbt/M3Lib/blob/7805d0595da34e5d337402a6969235638a1f439d/ROADMAP.md#L53-L60) · [August roadmap](https://github.com/skyler-zbt/M3Lib/blob/97bf807ab7e7338b13bcb5109b5c013de70a6986/ROADMAP.md#L133-L138)

### 2026-11-21 · Schedule implementation after the review fixes

The maintainer scheduled quaternion implementation after all issues confirmed in the current project review have been fixed and their regression tests pass. The proposed first increment covers identity, axis-angle construction, composition, rotating a vector, and conversion to a rotation matrix. Interpolation is proposed for a later increment. [Project decision](../../docs/DEV_HISTORY.md#2026-11-21--prioritize-repairs-to-the-cpu-math-api)

The rotation convention, multiplication order, treatment of non-unit inputs, and external component order still need a decision. To check composition, the review proposed two rotations about different axes. Under a right-handed active rotation convention, rotating `+Y` first about X by +90° and then about Y by +90° yields `+X`. Reversing the two rotations yields `+Z`. Both the quaternion and the converted matrix should reproduce the hand-calculated directions. A separate import/export check with four distinct components can detect ordering mistakes that an identity quaternion would hide.
