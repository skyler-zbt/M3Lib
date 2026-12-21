# M3Lib API reference

[Home](../README.md) · [简体中文](API.zh-CN.md)

## Synopsis

```cpp
import std;
import m3;
```

`m3` exports fixed-size CPU math types and functions in namespace `m3`. Use this module as the public entry point. Import `std` explicitly for standard library names, formatting and structured bindings of vectors and returned arrays. The implementation modules, partitions and `m3::detail` names can change independently.

[Errors](#errors) · [Types](#types-access-and-lifetime) · [Matrices](#matrix-products-and-storage) · [Division](#division-and-write-back) · [Inverse](#matrix-inverse) · [Rotations](#quaternion-rotations) · [Math functions](#numerical-domains)

**Reading an entry** Each link opens a declaration or expression table with its requirements. Adjacent overloads share parameter and return descriptions. Short declarations omit diagnostic attributes and template parameters deduced from `V` and `M`. Complete examples start with `import`.

## Choosing between ordinary and `try_` functions

For a floating-point square matrix `m`, use [`inverse(m)`](api/matrix.md#inverse) if subsequent calculations can tolerate NaNs on failure. Use [`try_inverse(m)`](api/matrix.md#try_inverse) to skip an object or report why the operation failed.

A `try_` function performs the full operation and returns a `std::expected`. Use the result directly on success or read `.error()` on failure. [`try_divide_into`](api/division.md#try_divide_into) writes to its output only when every quotient is valid. On failure the output stays unchanged.

The available forms depend on the input type. For example, [integer division](api/division.md) offers only the `try_` form.

## Errors

### InverseError

[`try_inverse`](api/matrix.md#try_inverse) reports one of the following errors on failure.

| Error | Meaning | Common cause | Suggested action |
| --- | --- | --- | --- |
| `non_finite_input` | A matrix entry is NaN or infinite | An earlier calculation overflowed | Check the source of the matrix |
| `singular` | The stored matrix has no inverse | Zero scale along an axis | Check the scale or skip the object |
| `result_overflow` | An entry of the exact inverse rounds to infinity | Very small scale | Use a type with a wider exponent range |
| `numerical_failure` | Computation or classification was inconclusive | Exponents may span too wide a range | Change units or precision |
| `unreliable_result` | The candidate failed verification | Rounding may have reduced its rank | Discard the result or increase precision |

### DivideError

[Integer division](api/division.md#divideerror-dividereason) reports the first error in `reason` (`DivideReason`) and `component`. The zero-based index is the vector component or `column * R + row` for a matrix.

| Reason | Meaning | Common cause | Suggested action |
| --- | --- | --- | --- |
| `zero_divisor` | The divisor is zero | A divisor vector contains a zero | Check the corresponding divisor |
| `quotient_out_of_range` | The quotient exceeds the element range | Signed minimum divided by −1 | Convert to a wider integer type first |

### RotationError

[`try_normalize`](api/rotation.md#try_normalize) and [`try_quat_from_axis_angle`](api/rotation.md#try_quat_from_axis_angle) report the following errors.

| Error | Meaning | Common cause | Suggested action |
| --- | --- | --- | --- |
| `zero_axis` | The rotation axis is zero | Two endpoints coincide | Supply a nonzero axis |
| `zero_norm` | All quaternion coefficients are zero | Using zero for no rotation | Use the identity quaternion for no rotation |
| `non_finite_input` | An angle, axis or quaternion contains NaN or infinity | Input calculation may have overflowed | Check the angle and components |

## Types, access and lifetime

| Name | Description |
| --- | --- |
| [`Qualifier`](api/types.md#qualifier) | Alignment of vectors, matrix columns and quaternions |
| [`c_Arithmetic`](api/types.md#c_arithmetic-c_floatingpoint-c_divisioninteger) [`c_FloatingPoint`](api/types.md#c_arithmetic-c_floatingpoint-c_divisioninteger) [`c_DivisionInteger`](api/types.md#c_arithmetic-c_floatingpoint-c_divisioninteger) | Scalar constraints |
| [`c_ValidVecDimension`](api/types.md#c_validvecdimension-c_validmatrixsize) [`c_ValidMatrixSize`](api/types.md#c_validvecdimension-c_validmatrixsize) | Supported dimensions |
| [`c_VectorLike`](api/types.md#c_vectorlike-c_matrixlike) [`c_MatrixLike`](api/types.md#c_vectorlike-c_matrixlike) | Structural requirements for fixed-size types |
| [`Vec`](api/vector.md#vec) [`vec2`](api/vector.md#vec) [`vec3`](api/vector.md#vec) [`vec4`](api/vector.md#vec) [`ivec2`](api/vector.md#vec) [`ivec3`](api/vector.md#vec) [`ivec4`](api/vector.md#vec) | One to four components and convenience aliases |
| [`Vec::Vec`](api/vector.md#vecvec) | Zero initialization, broadcast, components or a copied range |
| [`operator[]`](api/vector.md#element-access) [`x/y/z/w`](api/vector.md#element-access) [`r/g/b/a`](api/vector.md#element-access) [`s/t/p/q`](api/vector.md#element-access) | Access by index or name |
| [`value_ptr`](api/vector.md#value_ptr) | Borrow contiguous components from an lvalue |
| [`get`](api/vector.md#get) [`std::tuple_size`](api/vector.md#get) [`std::tuple_element`](api/vector.md#get) | Compile-time indexing and structured bindings |
| [`operator+`](api/vector.md#operators) [`operator-`](api/vector.md#operators) [`operator*`](api/vector.md#operators) [`operator/`](api/vector.md#operators) [`operator==`](api/vector.md#operators) [`operator!=`](api/vector.md#operators) | Component arithmetic, compound assignment and equality |
| [`std::formatter`](api/vector.md#stdformatter) | Default vector format |

## Matrix products and storage

| Name | Description |
| --- | --- |
| [`Mat`](api/matrix.md#mat) [`Mat2`](api/matrix.md#mat) [`Mat3`](api/matrix.md#mat) [`Mat4`](api/matrix.md#mat) | Square matrix types, orders 2–4 |
| [`Mat::Mat`](api/matrix.md#matmat) | Zero, diagonal or column-major construction |
| [`operator[]`](api/matrix.md#operator-operator) [`operator()`](api/matrix.md#operator-operator) | Select a column or an entry by column and row |
| [`column_span`](api/matrix.md#column_span) | Borrow a single column |
| [`to_column_major_array`](api/matrix.md#to_column_major_array) | Pack coefficients into an owning array |
| [`operator*`](api/matrix.md#products) [`operator*=`](api/matrix.md#products) | Matrix products and left or right vector multiplication |
| [`component_multiply`](api/matrix.md#component_multiply-component_divide) [`component_divide`](api/matrix.md#component_multiply-component_divide) | Entrywise operations, scalar arithmetic and comparisons |

## Division and write-back

| Name | Description |
| --- | --- |
| [`DivideError`](api/division.md#divideerror-dividereason) [`DivideReason`](api/division.md#divideerror-dividereason) | Reason and index of the first invalid quotient |
| [`try_divide`](api/division.md#try_divide) | Divide integer vectors component by component, or an integer vector or matrix by an integer scalar |
| [`try_component_divide`](api/division.md#try_component_divide) | Checked integer matrix quotients |
| [`try_divide_into`](api/division.md#try_divide_into) | Write only if every integer quotient is valid |
| [`add_into`](api/division.md#add_into-subtract_into-multiply_into-divide_into) [`subtract_into`](api/division.md#add_into-subtract_into-multiply_into-divide_into) [`multiply_into`](api/division.md#add_into-subtract_into-multiply_into-divide_into) [`divide_into`](api/division.md#add_into-subtract_into-multiply_into-divide_into) | Write a vector and return it by reference |

## Matrix inverse

| Name | Description |
| --- | --- |
| [`try_inverse`](api/matrix.md#try_inverse) [`InverseError`](api/matrix.md#try_inverse) | Return a checked approximate inverse or an error |
| [`inverse`](api/matrix.md#inverse) | Return an all-NaN matrix on failure |

## Quaternion rotations

| Name | Description |
| --- | --- |
| [`Quat`](api/rotation.md#quat) [`quat`](api/rotation.md#quat) | Quaternion type and single-precision alias |
| [`from_xyzw`](api/rotation.md#from_xyzw) [`to_xyzw`](api/rotation.md#to_xyzw) [`x/y/z/w`](api/rotation.md#components) | Raw coefficients and accessors |
| [`operator*`](api/rotation.md#product) [`conjugate`](api/rotation.md#conjugate) | Hamilton product and conjugation |
| [`RotationError`](api/rotation.md#rotationerror) | Errors in quaternion normalization and axis-angle construction |
| [`try_normalize`](api/rotation.md#try_normalize) | Return a normalized quaternion or an error |
| [`try_quat_from_axis_angle`](api/rotation.md#try_quat_from_axis_angle) | Construct a unit quaternion from an axis and an angle in radians |
| [`rotate`](api/rotation.md#rotate) [`to_mat3`](api/rotation.md#to_mat3) [`to_mat4`](api/rotation.md#to_mat4) | Rotate a vector or obtain a rotation matrix |
| [`transform_point`](api/rotation.md#transform_point) [`transform_direction`](api/rotation.md#transform_direction) | Apply a homogeneous matrix to a point or direction |

## Numerical domains

The functions below include scalar and vector overloads where specified. Each entry lists its accepted types and input domain. `constexpr` permits constant evaluation when the selected path and standard library support it. Run-time handling of exceptional floating-point inputs assumes IEEE arithmetic with traps disabled and no fast-math.

Use the [GLSL built-in functions chapter](https://docs.vulkan.org/glsl/latest/chapters/builtinfunctions.html) as a formula reference. The tables here list the overloads M3Lib implements. For example, [`clamp`](api/common.md#clamp) takes scalar bounds, and [`mix`](api/common.md#mix) takes a scalar weight. M3Lib's input checks, tie rules and rounding can differ from shader operations. A documented NaN result specifies its category only. Its sign and payload may vary across builds.

### Common functions

| Name | Description |
| --- | --- |
| [`mix`](api/common.md#mix) [`lerp`](api/common.md#lerp) | Linear interpolation and extrapolation |
| [`clamp`](api/common.md#clamp) | Restrict a value to an interval |
| [`abs`](api/common.md#abs) [`sign`](api/common.md#sign) | Absolute value and sign |
| [`floor`](api/common.md#floor) [`ceil`](api/common.md#ceil) [`fract`](api/common.md#fract) | Round down, round up or extract a fractional part |
| [`mod`](api/common.md#mod) | Floating remainder using a floored quotient |
| [`min`](api/common.md#min) [`max`](api/common.md#max) | Smaller and larger values |
| [`step`](api/common.md#step) [`smoothstep`](api/common.md#smoothstep) | Threshold and smooth cubic transition |

### Powers and logarithms

| Name | Description |
| --- | --- |
| [`pow`](api/transcendental.md#pow) | Raise a base to an exponent |
| [`exp`](api/transcendental.md#exp) [`exp2`](api/transcendental.md#exp2) | Base-e and base-2 exponentials |
| [`log`](api/transcendental.md#log) [`log2`](api/transcendental.md#log2) | Natural and binary logarithms |
| [`sqrt`](api/transcendental.md#sqrt) [`inversesqrt`](api/transcendental.md#inversesqrt) | Square root and reciprocal square root |

### Angles and trigonometry

| Name | Description |
| --- | --- |
| [`radians`](api/transcendental.md#radians) [`degrees`](api/transcendental.md#degrees) | Convert between degrees and radians |
| [`sin`](api/transcendental.md#sin) [`cos`](api/transcendental.md#cos) [`tan`](api/transcendental.md#tan) | Trigonometric functions of radians |
| [`asin`](api/transcendental.md#asin) [`acos`](api/transcendental.md#acos) [`atan`](api/transcendental.md#atan) [`atan2`](api/transcendental.md#atan2) | Inverse functions and quadrant-aware angle |

### Geometry

| Name | Description |
| --- | --- |
| [`dot`](api/geometry.md#dot) [`cross`](api/geometry.md#cross) | Inner product and 3D cross product |
| [`length`](api/geometry.md#length) [`distance`](api/geometry.md#distance) [`normalize`](api/geometry.md#normalize) | Euclidean length, distance and normalization |
| [`reflect`](api/geometry.md#reflect) [`refract`](api/geometry.md#refract) | Reflection and refraction at a surface |

## Error handling

- Test a named `std::expected` result before dereferencing it. Keep it alive while borrowing a pointer or span from its value. Use `error()` only on failure.
- Invalid indices, typed null pointers, reversed `clamp` bounds and signed-minimum negation or `abs` call `std::abort`. Validate external input before calling.
- Formatting can throw. The library does not promise a complete build with exceptions disabled.
