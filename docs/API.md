# M3Lib API reference

[Home](../README.md) · [简体中文](API.zh-CN.md)

M3Lib provides fixed-size vectors, matrices, quaternions and mathematical operations for the CPU. Use `import m3;` for the public interface. All names below belong to namespace `m3` except for standard library specializations.

## Contents

1. [Types](#types)
2. [Concepts](#concepts)
3. [Functions](#functions)
   1. [Vectors](#vectors)
   2. [Matrix products and storage](#matrix-products-and-storage)
   3. [Division and write-back](#division-and-write-back)
   4. [Common functions](#common-functions)
   5. [Powers and logarithms](#powers-and-logarithms)
   6. [Angles and trigonometry](#angles-and-trigonometry)
   7. [Geometry](#geometry)
   8. [Matrix inverse](#matrix-inverse)
   9. [Quaternion rotations](#quaternion-rotations)
   10. [Homogeneous transforms](#homogeneous-transforms)
4. [Helper classes](#helper-classes)
5. [Notes](#notes)
   1. [Numerical domains](#numerical-domains)
   2. [Choosing between ordinary and `try_` functions](#choosing-between-ordinary-and-try_-functions)
6. [Errors](#errors)
   1. [Error types](#error-types)
   2. [InverseError](#inverseerror)
   3. [DivideError](#divideerror)
   4. [RotationError](#rotationerror)
   5. [Error handling](#error-handling)
7. [Synopsis](#synopsis)

## Types

Exported by module `m3` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`Vec`](api/vector.md#vec) | Vector of one to four components (class template) |
| [`vec2`](api/vector.md#type-aliases) [`vec3`](api/vector.md#type-aliases) [`vec4`](api/vector.md#type-aliases) | Single-precision vectors |
| [`ivec2`](api/vector.md#type-aliases) [`ivec3`](api/vector.md#type-aliases) [`ivec4`](api/vector.md#type-aliases) | Integer vectors |
| [`Mat`](api/matrix.md#mat) | Column-major square matrix of order two to four (class template) |
| [`Mat2`](api/matrix.md#type-aliases) [`Mat3`](api/matrix.md#type-aliases) [`Mat4`](api/matrix.md#type-aliases) | Alias templates for square matrices of order two to four |
| [`Quat`](api/rotation.md#quat) [`quat`](api/rotation.md#quat) | Quaternion class template and its single-precision alias |
| [`Qualifier`](api/types.md#qualifier) | Alignment of vectors, matrix columns and quaternions (enumeration) |

## Concepts

Exported by module `m3` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`c_Arithmetic`](api/types.md#c_arithmetic-c_floatingpoint-c_divisioninteger) | CV-unqualified arithmetic type |
| [`c_FloatingPoint`](api/types.md#c_arithmetic-c_floatingpoint-c_divisioninteger) | Floating-point type |
| [`c_DivisionInteger`](api/types.md#c_arithmetic-c_floatingpoint-c_divisioninteger) | Integer type other than `bool` or cv-qualified `bool` |
| [`c_ValidVecDimension`](api/types.md#c_validvecdimension-c_validmatrixsize) | Supported vector dimensions |
| [`c_ValidMatrixSize`](api/types.md#c_validvecdimension-c_validmatrixsize) | Supported matrix sizes |
| [`c_VectorLike`](api/types.md#c_vectorlike-c_matrixlike) | Type requirements for a fixed-size vector |
| [`c_MatrixLike`](api/types.md#c_vectorlike-c_matrixlike) | Type requirements for a fixed-size matrix |

## Functions

### Vectors

Exported by module `m3.vector` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`Vec::Vec`](api/vector.md#vecvec) | Constructs a vector |
| [`operator[]`](api/vector.md#element-access) | Accesses a component by index |
| [`x, y, z, w`](api/vector.md#element-access) [`r, g, b, a`](api/vector.md#element-access) [`s, t, p, q`](api/vector.md#element-access) | Accesses position, color or texture components by name |
| [`value_ptr`](api/vector.md#value_ptr) | Returns a pointer to the first component |
| [`get`](api/vector.md#get) | Accesses a component by compile-time index |
| [`operator+`](api/vector.md#operators) [`operator-`](api/vector.md#operators) [`operator*`](api/vector.md#operators) [`operator/`](api/vector.md#operators) | Performs component-wise arithmetic. Division excludes `bool`. |
| [`operator+=`](api/vector.md#operators) [`operator-=`](api/vector.md#operators) [`operator*=`](api/vector.md#operators) [`operator/=`](api/vector.md#operators) | Stores the result in the left operand |
| [`operator==`](api/vector.md#operators) [`operator!=`](api/vector.md#operators) | Compares two vectors for equality |

### Matrix products and storage

Exported by module `m3.matrix` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`Mat::Mat`](api/matrix.md#matmat) | Constructs a square matrix |
| [`operator[]`](api/matrix.md#operator-operator) [`operator()`](api/matrix.md#operator-operator) | Accesses a column or an element by column and row |
| [`column_span`](api/matrix.md#column_span) | Returns a view of one column |
| [`to_column_major_array`](api/matrix.md#to_column_major_array) | Copies all entries into a packed column-major array |
| [`operator*`](api/matrix.md#products) | Multiplies matrices or a matrix and a vector |
| [`operator*=`](api/matrix.md#products) | Stores the matrix product in the left operand |
| [`component_multiply`](api/matrix.md#component_multiply-component_divide) [`component_divide`](api/matrix.md#component_multiply-component_divide) | Multiplies or divides corresponding entries. Division excludes `bool`. |
| [`operator+`](api/matrix.md#other-operators) [`operator-`](api/matrix.md#other-operators) [`operator*`](api/matrix.md#other-operators) [`operator/`](api/matrix.md#other-operators) | Performs entrywise addition, subtraction, negation and scalar arithmetic |
| [`operator+=`](api/matrix.md#other-operators) [`operator-=`](api/matrix.md#other-operators) [`operator*=`](api/matrix.md#other-operators) [`operator/=`](api/matrix.md#other-operators) | Assigns sums, differences or the result of scalar arithmetic |
| [`operator==`](api/matrix.md#other-operators) [`operator!=`](api/matrix.md#other-operators) | Compares two matrices for equality |

### Division and write-back

Exported by module `m3.vector` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`try_divide`](api/division.md#try_divide) | Divides an integer vector by another vector or by a scalar |
| [`try_divide_into`](api/division.md#try_divide_into) | Writes the integer vector quotient if every component succeeds |
| [`add_into`](api/division.md#add_into-subtract_into-multiply_into-divide_into) [`subtract_into`](api/division.md#add_into-subtract_into-multiply_into-divide_into) | Writes a vector sum or difference |
| [`multiply_into`](api/division.md#add_into-subtract_into-multiply_into-divide_into) [`divide_into`](api/division.md#add_into-subtract_into-multiply_into-divide_into) | Writes a component-wise product or quotient |

Exported by module `m3.matrix` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`try_divide`](api/division.md#try_divide) | Divides an integer matrix by a scalar |
| [`try_component_divide`](api/division.md#try_component_divide) | Divides integer matrices entry by entry |

### Common functions

Exported by module `m3.math` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`mix`](api/common.md#mix) | Linear interpolation and extrapolation |
| [`lerp`](api/common.md#lerp) | Equivalent to `mix` |
| [`clamp`](api/common.md#clamp) | Restricts a value to a closed interval |
| [`abs`](api/common.md#abs) | Absolute value |
| [`sign`](api/common.md#sign) | Sign of a value |
| [`floor`](api/common.md#floor) | Rounds toward negative infinity |
| [`ceil`](api/common.md#ceil) | Rounds toward positive infinity |
| [`fract`](api/common.md#fract) | Fractional part relative to `floor` |
| [`mod`](api/common.md#mod) | Floating-point remainder using a floored quotient |
| [`min`](api/common.md#min) | Smaller of two values |
| [`max`](api/common.md#max) | Larger of two values |
| [`step`](api/common.md#step) | Threshold function |
| [`smoothstep`](api/common.md#smoothstep) | Cubic interpolation from a start value to an end value |

### Powers and logarithms

Exported by module `m3.math` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`pow`](api/transcendental.md#pow) | Raises a base to a power |
| [`sqrt`](api/transcendental.md#sqrt) | Square root |
| [`inversesqrt`](api/transcendental.md#inversesqrt) | Reciprocal square root |
| [`exp`](api/transcendental.md#exp) | Natural exponential |
| [`exp2`](api/transcendental.md#exp2) | Base-2 exponential |
| [`log`](api/transcendental.md#log) | Natural logarithm |
| [`log2`](api/transcendental.md#log2) | Base-2 logarithm |

### Angles and trigonometry

Exported by module `m3.math` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`sin`](api/transcendental.md#sin) | Sine |
| [`cos`](api/transcendental.md#cos) | Cosine |
| [`tan`](api/transcendental.md#tan) | Tangent |
| [`asin`](api/transcendental.md#asin) | Inverse sine |
| [`acos`](api/transcendental.md#acos) | Inverse cosine |
| [`atan`](api/transcendental.md#atan) | Inverse tangent |
| [`atan2`](api/transcendental.md#atan2) | Polar angle from two coordinates |
| [`radians`](api/transcendental.md#radians) | Converts degrees to radians |
| [`degrees`](api/transcendental.md#degrees) | Converts radians to degrees |

### Geometry

Exported by module `m3.math` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`dot`](api/geometry.md#dot) | Dot product |
| [`cross`](api/geometry.md#cross) | Three-dimensional cross product |
| [`length`](api/geometry.md#length) | Euclidean norm |
| [`distance`](api/geometry.md#distance) | Euclidean distance between points |
| [`normalize`](api/geometry.md#normalize) | Unit vector in the same direction |
| [`reflect`](api/geometry.md#reflect) | Reflection at a surface |
| [`refract`](api/geometry.md#refract) | Refraction or total internal reflection |

### Matrix inverse

Exported by module `m3.math` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`inverse`](api/matrix.md#inverse) | Returns an approximate inverse or a matrix of NaNs on failure |
| [`try_inverse`](api/matrix.md#try_inverse) | Returns a verified approximate inverse or an error |

### Quaternion rotations

Exported by module `m3.quaternion` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`Quat::Quat`](api/rotation.md#quatquat) | Constructs the identity quaternion |
| [`Quat::from_xyzw`](api/rotation.md#from_xyzw) | Constructs from raw coefficients |
| [`Quat::to_xyzw`](api/rotation.md#to_xyzw) | Copies the coefficients into an array |
| [`Quat::x, y, z, w`](api/rotation.md#x-y-z-w) | Reads individual coefficients |
| [`operator*`](api/rotation.md#operator) | Hamilton product and rotation composition |
| [`conjugate`](api/rotation.md#conjugate) | Quaternion conjugate |

Exported by module `m3.math` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`try_normalize`](api/rotation.md#try_normalize) | Checks and normalizes a quaternion |
| [`try_quat_from_axis_angle`](api/rotation.md#try_quat_from_axis_angle) | Constructs a unit quaternion from an axis and an angle |
| [`rotate`](api/rotation.md#rotate) | Rotates a three-dimensional vector |
| [`to_mat3`](api/rotation.md#to_mat3) | Converts a rotation to a 3×3 matrix |
| [`to_mat4`](api/rotation.md#to_mat4) | Embeds a rotation in a 4×4 matrix |

### Homogeneous transforms

Exported by module `m3.math` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`transform_point`](api/rotation.md#transform_point) | Transforms a point and divides by the homogeneous coordinate when nonzero |
| [`transform_direction`](api/rotation.md#transform_direction) | Transforms a direction without translation |

## Helper classes

Available through `m3.vector` · Namespace `std`

| Name | Description |
| --- | --- |
| [`std::tuple_size`](api/vector.md#stdtuple_size-stdtuple_element) [`std::tuple_element`](api/vector.md#stdtuple_size-stdtuple_element) | Enables structured bindings for vectors |
| [`std::formatter`](api/vector.md#stdformatter) | Formats a vector using standard range and component format specifications |

Available through `m3.matrix` · Namespace `std`

| Name | Description |
| --- | --- |
| [`std::formatter`](api/matrix.md#stdformatter) | Formats a matrix as a sequence of columns with the prefix `cols` |

Available through `m3.quaternion` · Namespace `std`

| Name | Description |
| --- | --- |
| [`std::formatter`](api/rotation.md#stdformatter) | Formats raw quaternion coefficients with the prefix `xyzw` |

## Notes

### Numerical domains

Each function entry lists the overloads, accepted types and input domain. A `constexpr` call can be evaluated at compile time when its arguments, execution path and standard library permit it. Some inputs with defined run-time results cannot be used in constant expressions.

Floating-point results assume IEEE 754 arithmetic, round-to-nearest with ties to even, gradual underflow and disabled traps. Preserve subnormal inputs and results (disable DAZ and FTZ), signed zeros, infinities and NaNs. Avoid fast-math and optimizations that allow arbitrary reassociation. M3Lib leaves the calling thread’s floating-point modes unchanged. Operations may change status flags.

For integer elements other than `bool`, M3Lib addition, subtraction, multiplication and negation retain the low `N` bits of the exact result, where `N` is the width of `T` including any sign bit. This also applies to dot, cross and matrix products. A representable final result is exact even when intermediate terms exceed the range of `T` and cancel. Negating the signed minimum leaves it unchanged. [`abs`](api/common.md#abs) returns the signed maximum for that input.

Use the [GLSL built-in functions chapter](https://docs.vulkan.org/glsl/latest/chapters/builtinfunctions.html) as a formula reference. The tables here list the overloads M3Lib implements. For example, [`clamp`](api/common.md#clamp) takes scalar bounds, and [`mix`](api/common.md#mix) takes a scalar weight. M3Lib's input checks, tie rules and rounding can differ from shader operations. A documented NaN result specifies its category only. Its sign and payload may vary across builds.

### Choosing between ordinary and `try_` functions

The ordinary form produces the result directly. Use the checked form, which returns `std::expected`, to detect failure or distinguish its causes. Each function specifies its success criteria. On success, use the result directly.

| Operation | Ordinary form | Checked form |
| --- | --- | --- |
| [Integer division](api/division.md#division-operators) | Computes each quotient independently. Zero and the signed maximum can be valid quotients or substitutes. | [`try_divide`](api/division.md#try_divide) and [`try_component_divide`](api/division.md#try_component_divide) report the cause and position of the first error. |
| Integer division into a vector | [`divide_into`](api/division.md#add_into-subtract_into-multiply_into-divide_into) writes every component, including substitutes. | [`try_divide_into`](api/division.md#try_divide_into) writes only if every quotient is valid. |
| Floating-point square matrix inversion | [`inverse`](api/matrix.md#inverse) returns a matrix of NaNs on failure. | [`try_inverse`](api/matrix.md#try_inverse) returns a verified approximate inverse or an [`InverseError`](#inverseerror). |

## Errors

### Error types

Exported by module `m3` · Namespace `m3`

| Name | Description |
| --- | --- |
| [`InverseError`](#inverseerror) | Matrix inversion errors (enumeration) |
| [`DivideError`](#divideerror) | Cause and component index of the first invalid quotient (class) |
| [`DivideReason`](#divideerror) | Integer division errors (enumeration) |
| [`RotationError`](#rotationerror) | Quaternion normalization and axis-angle construction errors (enumeration) |

### InverseError

On failure, [`try_inverse`](api/matrix.md#try_inverse) returns one of the following [`InverseError`](api/matrix.md#inverseerror) values.

| Error | Meaning | Common cause | Suggested action |
| --- | --- | --- | --- |
| `InverseError::non_finite_input` | A matrix entry is NaN or infinite | An earlier calculation overflowed | Check the source of the matrix |
| `InverseError::singular` | The stored matrix has no inverse | Zero scale along an axis | Check the scale or skip the object |
| `InverseError::result_overflow` | An entry of the exact inverse rounds to infinity | Very small scale | Use a type with a wider exponent range |
| `InverseError::numerical_failure` | Computation or classification was inconclusive | Exponents may span too wide a range | Change units or precision |
| `InverseError::unreliable_result` | The candidate failed a quality or rank check | Rounding may have reduced its rank | Increase component precision or skip the operation |

### DivideError

[`try_divide`](api/division.md#try_divide) · [`try_component_divide`](api/division.md#try_component_divide) · [`try_divide_into`](api/division.md#try_divide_into)

In [`DivideError`](api/division.md#divideerror-dividereason), `reason` identifies the cause and `component` gives the zero-based index of the first failing component. Matrix division visits entries in column-major order. The index is `column * R + row`, where `R` is the row count.

| Reason | Meaning | Common cause | Suggested action |
| --- | --- | --- | --- |
| `DivideReason::zero_divisor` | The divisor is zero | A divisor vector contains a zero | Check the corresponding divisor |
| `DivideReason::quotient_out_of_range` | The quotient exceeds the element range | Signed minimum divided by −1 | Convert to a wider integer type first |

### RotationError

[`try_normalize`](api/rotation.md#try_normalize) and [`try_quat_from_axis_angle`](api/rotation.md#try_quat_from_axis_angle) report failures through [`RotationError`](api/rotation.md#rotationerror).

| Error | Meaning | Common cause | Suggested action |
| --- | --- | --- | --- |
| `RotationError::zero_axis` | The rotation axis is zero | Two endpoints coincide | Supply a nonzero axis |
| `RotationError::zero_norm` | All quaternion coefficients are zero | Using zero for no rotation | Use the identity quaternion for no rotation |
| `RotationError::non_finite_input` | An angle, axis or quaternion contains NaN or infinity | Input calculation may have overflowed | Check the angle and components |

### Error handling

- Check `std::expected` for success. On success, dereference it to obtain the result or, for [`try_divide_into`](api/division.md#try_divide_into), read `out`. On failure, use `error()` to get the cause. Keep the result alive while using a pointer or view into it.
- An out-of-range vector or matrix index calls `std::abort`. Check external indices before use.
- When formatting a [vector](api/vector.md#stdformatter), [matrix](api/matrix.md#stdformatter) or [quaternion](api/rotation.md#stdformatter) with a runtime format string, handle `std::format_error` from the standard library at the call site. The library does not promise a complete build with exceptions disabled.

## Synopsis

```cpp
import std;
import m3;
```

Import `std` explicitly for standard library names, formatting and structured bindings. The following synopses omit some deduced template parameters and diagnostic attributes.

| Category | Declarations | Exporting modules |
| --- | --- | --- |
| [Type requirements and alignment](api/types.md) | [Synopsis](api/types.md#synopsis) | `m3` |
| [Vectors](api/vector.md) | [Synopsis](api/vector.md#synopsis) | `m3.vector` |
| [Square matrices and inversion](api/matrix.md) | [Synopsis](api/matrix.md#synopsis) | `m3.matrix` `m3.math` |
| [Division and output parameters](api/division.md) | [Synopsis](api/division.md#synopsis) | `m3.division` `m3.vector` `m3.matrix` |
| [Common mathematical functions](api/common.md) | [Synopsis](api/common.md#synopsis) | `m3.math` |
| [Powers, logarithms and trigonometric functions](api/transcendental.md) | [Synopsis](api/transcendental.md#synopsis) | `m3.math` |
| [Vector geometry](api/geometry.md) | [Synopsis](api/geometry.md#synopsis) | `m3.math` |
| [Quaternions, rotations and homogeneous transforms](api/rotation.md) | [Synopsis](api/rotation.md#synopsis) | `m3.quaternion` `m3.math` |

Implementation partitions and names in `m3::detail` may change between versions.
