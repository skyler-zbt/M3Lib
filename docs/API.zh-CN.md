# M3Lib API 参考

[首页](../README.zh-CN.md) · [English](API.md)

## 概要

```cpp
import std;
import m3;
```

`m3` 模块在 `m3` 命名空间中导出面向 CPU 的固定尺寸数学类型与函数。公开入口为 `import m3;`。使用标准库名称、格式化或对向量及返回的数组做结构化绑定时，显式导入 `std`。实现模块、分区和 `m3::detail` 中的名称可能独立变动。

[错误](#错误) · [类型](#类型访问与生命周期) · [矩阵](#矩阵乘法与存储) · [除法](#除法与写回) · [求逆](#矩阵求逆) · [旋转](#四元数旋转) · [数学函数](#数值域)

**查阅方法** 单击名称查看声明或表达式表及其约束。相邻重载共用参数和返回值说明。简写声明省略了从 `V` 和 `M` 推导的模板参数及诊断属性。完整示例均以 `import` 开始。

## 选择普通版或 `try_` 版

以浮点方阵 `m` 为例，常规渲染中若允许求逆失败时传播 NaN，可直接用 [`inverse(m)`](api/matrix.zh-CN.md#inverse)。如果失败时需要跳过当前对象或报告原因，用 [`try_inverse(m)`](api/matrix.zh-CN.md#try_inverse)。

`try_` 函数执行完整运算，返回 `std::expected`。成功时直接使用结果，失败时用 `.error()` 读取原因。带输出参数的 [`try_divide_into`](api/division.zh-CN.md#try_divide_into) 只在全部分量求商成功后写回，失败时输出保持不变。

可用的接口取决于输入类型。例如，[整数除法](api/division.zh-CN.md)只提供 `try_` 版。

## 错误

### InverseError

[`try_inverse`](api/matrix.zh-CN.md#try_inverse) 失败时返回以下错误之一。

| 错误 | 含义 | 常见原因 | 处理建议 |
| --- | --- | --- | --- |
| `non_finite_input` | 矩阵含 NaN 或无穷 | 上游计算溢出 | 检查矩阵来源 |
| `singular` | 存入的矩阵没有逆 | 某个轴的缩放为零 | 检查缩放或跳过该对象 |
| `result_overflow` | 精确逆中有分量舍入为无穷 | 缩放量过小 | 改用指数范围更大的类型 |
| `numerical_failure` | 无法可靠完成计算或分类 | 系数的指数跨度可能过大 | 调整单位或精度 |
| `unreliable_result` | 候选逆未通过验证 | 舍入后可能降秩 | 放弃该结果或提高精度 |

### DivideError

[整数除法](api/division.zh-CN.md#divideerror-dividereason)用 `reason`（`DivideReason`）和 `component` 报告首个错误。下标从零开始，向量使用分量下标，矩阵使用 `列号 * R + 行号`。

| 原因 | 含义 | 常见原因 | 处理建议 |
| --- | --- | --- | --- |
| `zero_divisor` | 除数为零 | 除数向量含零分量 | 检查对应的除数 |
| `quotient_out_of_range` | 商超出元素类型范围 | 有符号最小值除以 −1 | 先转换到更宽的整数类型 |

### RotationError

[`try_normalize`](api/rotation.zh-CN.md#try_normalize) 和 [`try_quat_from_axis_angle`](api/rotation.zh-CN.md#try_quat_from_axis_angle) 报告以下错误。

| 错误 | 含义 | 常见原因 | 处理建议 |
| --- | --- | --- | --- |
| `zero_axis` | 旋转轴为零向量 | 两个端点重合 | 提供非零轴 |
| `zero_norm` | 四元数的四个系数均为零 | 用零值表示无旋转 | 无旋转时使用单位四元数 |
| `non_finite_input` | 角度、轴或四元数含 NaN 或无穷 | 输入计算可能溢出 | 检查角度和各分量 |

## 类型、访问与生命周期

| 名称 | 说明 |
| --- | --- |
| [`Qualifier`](api/types.zh-CN.md#qualifier) | 向量、矩阵列和四元数的对齐方式 |
| [`c_Arithmetic`](api/types.zh-CN.md#c_arithmetic-c_floatingpoint-c_divisioninteger) [`c_FloatingPoint`](api/types.zh-CN.md#c_arithmetic-c_floatingpoint-c_divisioninteger) [`c_DivisionInteger`](api/types.zh-CN.md#c_arithmetic-c_floatingpoint-c_divisioninteger) | 标量约束 |
| [`c_ValidVecDimension`](api/types.zh-CN.md#c_validvecdimension-c_validmatrixsize) [`c_ValidMatrixSize`](api/types.zh-CN.md#c_validvecdimension-c_validmatrixsize) | 支持的维数和阶数 |
| [`c_VectorLike`](api/types.zh-CN.md#c_vectorlike-c_matrixlike) [`c_MatrixLike`](api/types.zh-CN.md#c_vectorlike-c_matrixlike) | 固定尺寸类型的结构要求 |
| [`Vec`](api/vector.zh-CN.md#vec) [`vec2`](api/vector.zh-CN.md#vec) [`vec3`](api/vector.zh-CN.md#vec) [`vec4`](api/vector.zh-CN.md#vec) [`ivec2`](api/vector.zh-CN.md#vec) [`ivec3`](api/vector.zh-CN.md#vec) [`ivec4`](api/vector.zh-CN.md#vec) | 一至四维向量及常用别名 |
| [`Vec::Vec`](api/vector.zh-CN.md#vecvec) | 零初始化、广播、分量构造或复制区间 |
| [`operator[]`](api/vector.zh-CN.md#分量访问) [`x/y/z/w`](api/vector.zh-CN.md#分量访问) [`r/g/b/a`](api/vector.zh-CN.md#分量访问) [`s/t/p/q`](api/vector.zh-CN.md#分量访问) | 下标或具名分量访问 |
| [`value_ptr`](api/vector.zh-CN.md#value_ptr) | 借用左值向量的连续分量 |
| [`get`](api/vector.zh-CN.md#get) [`std::tuple_size`](api/vector.zh-CN.md#get) [`std::tuple_element`](api/vector.zh-CN.md#get) | 编译期下标访问和结构化绑定 |
| [`operator+`](api/vector.zh-CN.md#运算符) [`operator-`](api/vector.zh-CN.md#运算符) [`operator*`](api/vector.zh-CN.md#运算符) [`operator/`](api/vector.zh-CN.md#运算符) [`operator==`](api/vector.zh-CN.md#运算符) [`operator!=`](api/vector.zh-CN.md#运算符) | 逐分量运算、复合赋值和相等比较 |
| [`std::formatter`](api/vector.zh-CN.md#stdformatter) | 向量默认格式 |

## 矩阵乘法与存储

| 名称 | 说明 |
| --- | --- |
| [`Mat`](api/matrix.zh-CN.md#mat) [`Mat2`](api/matrix.zh-CN.md#mat) [`Mat3`](api/matrix.zh-CN.md#mat) [`Mat4`](api/matrix.zh-CN.md#mat) | 二至四阶方阵 |
| [`Mat::Mat`](api/matrix.zh-CN.md#matmat) | 构造零矩阵、对角矩阵或按列复制 |
| [`operator[]`](api/matrix.zh-CN.md#operator-operator) [`operator()`](api/matrix.zh-CN.md#operator-operator) | 选取一列或按列、行访问元素 |
| [`column_span`](api/matrix.zh-CN.md#column_span) | 借用单列 |
| [`to_column_major_array`](api/matrix.zh-CN.md#to_column_major_array) | 导出拥有独立存储的紧凑数组 |
| [`operator*`](api/matrix.zh-CN.md#矩阵乘法) [`operator*=`](api/matrix.zh-CN.md#矩阵乘法) | 矩阵乘法与向量左乘、右乘 |
| [`component_multiply`](api/matrix.zh-CN.md#component_multiply-component_divide) [`component_divide`](api/matrix.zh-CN.md#component_multiply-component_divide) | 逐元素乘除、标量运算和比较 |

## 除法与写回

| 名称 | 说明 |
| --- | --- |
| [`DivideError`](api/division.zh-CN.md#divideerror-dividereason) [`DivideReason`](api/division.zh-CN.md#divideerror-dividereason) | 首个无效商的原因及下标 |
| [`try_divide`](api/division.zh-CN.md#try_divide) | 整数向量逐分量相除，或整数向量、矩阵除以整数标量 |
| [`try_component_divide`](api/division.zh-CN.md#try_component_divide) | 受检的整数矩阵逐元素除法 |
| [`try_divide_into`](api/division.zh-CN.md#try_divide_into) | 整数商全部有效才写回 |
| [`add_into`](api/division.zh-CN.md#add_into-subtract_into-multiply_into-divide_into) [`subtract_into`](api/division.zh-CN.md#add_into-subtract_into-multiply_into-divide_into) [`multiply_into`](api/division.zh-CN.md#add_into-subtract_into-multiply_into-divide_into) [`divide_into`](api/division.zh-CN.md#add_into-subtract_into-multiply_into-divide_into) | 写回向量并返回其引用 |

## 矩阵求逆

| 名称 | 说明 |
| --- | --- |
| [`try_inverse`](api/matrix.zh-CN.md#try_inverse) [`InverseError`](api/matrix.zh-CN.md#try_inverse) | 返回经过验证的近似逆矩阵或错误 |
| [`inverse`](api/matrix.zh-CN.md#inverse) | 失败时返回所有元素均为 NaN 的矩阵 |

## 四元数旋转

| 名称 | 说明 |
| --- | --- |
| [`Quat`](api/rotation.zh-CN.md#quat) [`quat`](api/rotation.zh-CN.md#quat) | 四元数及其单精度别名 |
| [`from_xyzw`](api/rotation.zh-CN.md#from_xyzw) [`to_xyzw`](api/rotation.zh-CN.md#to_xyzw) [`x/y/z/w`](api/rotation.zh-CN.md#components) | 原始系数的构造、导出和访问 |
| [`operator*`](api/rotation.zh-CN.md#product) [`conjugate`](api/rotation.zh-CN.md#conjugate) | 哈密顿积与共轭 |
| [`RotationError`](api/rotation.zh-CN.md#rotationerror) | 四元数归一化和轴角构造的错误原因 |
| [`try_normalize`](api/rotation.zh-CN.md#try_normalize) | 返回归一化后的四元数或错误 |
| [`try_quat_from_axis_angle`](api/rotation.zh-CN.md#try_quat_from_axis_angle) | 由转轴和以弧度表示的角度构造单位四元数 |
| [`rotate`](api/rotation.zh-CN.md#rotate) [`to_mat3`](api/rotation.zh-CN.md#to_mat3) [`to_mat4`](api/rotation.zh-CN.md#to_mat4) | 旋转向量或导出旋转矩阵 |
| [`transform_point`](api/rotation.zh-CN.md#transform_point) [`transform_direction`](api/rotation.zh-CN.md#transform_direction) | 用齐次矩阵变换点或方向 |

## 数值域

下列条目分别列出标量及向量重载、类型限制和定义域。`constexpr` 函数能否常量求值取决于实际路径及标准库支持。运行期异常浮点输入的行为说明以 IEEE 运算、关闭浮点陷阱且未启用快速数学优化为前提。

公式可查阅 [GLSL 规范的内置函数章节](https://docs.vulkan.org/glsl/latest/chapters/builtinfunctions.html)。M3Lib 支持的重载以各条目为准。例如，[`clamp`](api/common.zh-CN.md#clamp) 使用标量上下界，[`mix`](api/common.zh-CN.md#mix) 使用标量权重。输入检查、相等时的选择和舍入结果可能与着色器不同。文档约定返回 NaN 时只保证结果类别，符号位和载荷可能随构建配置而变化。

### 通用函数

| 名称 | 说明 |
| --- | --- |
| [`mix`](api/common.zh-CN.md#mix) [`lerp`](api/common.zh-CN.md#lerp) | 线性插值与外插 |
| [`clamp`](api/common.zh-CN.md#clamp) | 限制到指定区间 |
| [`abs`](api/common.zh-CN.md#abs) [`sign`](api/common.zh-CN.md#sign) | 绝对值和符号 |
| [`floor`](api/common.zh-CN.md#floor) [`ceil`](api/common.zh-CN.md#ceil) [`fract`](api/common.zh-CN.md#fract) | 向下取整、向上取整或提取小数部分 |
| [`mod`](api/common.zh-CN.md#mod) | 基于向下取整商的浮点余数 |
| [`min`](api/common.zh-CN.md#min) [`max`](api/common.zh-CN.md#max) | 较小值和较大值 |
| [`step`](api/common.zh-CN.md#step) [`smoothstep`](api/common.zh-CN.md#smoothstep) | 阈值与平滑三次过渡 |

### 幂、指数和对数

| 名称 | 说明 |
| --- | --- |
| [`pow`](api/transcendental.zh-CN.md#pow) | 幂函数 |
| [`exp`](api/transcendental.zh-CN.md#exp) [`exp2`](api/transcendental.zh-CN.md#exp2) | 自然指数和以 2 为底的指数 |
| [`log`](api/transcendental.zh-CN.md#log) [`log2`](api/transcendental.zh-CN.md#log2) | 自然对数和以 2 为底的对数 |
| [`sqrt`](api/transcendental.zh-CN.md#sqrt) [`inversesqrt`](api/transcendental.zh-CN.md#inversesqrt) | 平方根与平方根倒数 |

### 角度与三角函数

| 名称 | 说明 |
| --- | --- |
| [`radians`](api/transcendental.zh-CN.md#radians) [`degrees`](api/transcendental.zh-CN.md#degrees) | 角度与弧度互转 |
| [`sin`](api/transcendental.zh-CN.md#sin) [`cos`](api/transcendental.zh-CN.md#cos) [`tan`](api/transcendental.zh-CN.md#tan) | 以弧度为输入的三角函数 |
| [`asin`](api/transcendental.zh-CN.md#asin) [`acos`](api/transcendental.zh-CN.md#acos) [`atan`](api/transcendental.zh-CN.md#atan) [`atan2`](api/transcendental.zh-CN.md#atan2) | 反三角函数及带象限的方位角 |

### 几何函数

| 名称 | 说明 |
| --- | --- |
| [`dot`](api/geometry.zh-CN.md#dot) [`cross`](api/geometry.zh-CN.md#cross) | 内积和三维叉积 |
| [`length`](api/geometry.zh-CN.md#length) [`distance`](api/geometry.zh-CN.md#distance) [`normalize`](api/geometry.zh-CN.md#normalize) | 欧氏长度、距离与归一化 |
| [`reflect`](api/geometry.zh-CN.md#reflect) [`refract`](api/geometry.zh-CN.md#refract) | 表面反射与折射 |

## 错误处理

- 命名并检查 `std::expected` 结果，成功后再解引用。借用结果内部的指针或跨度时须保持结果对象存活。仅在失败时调用 `error()`。
- 越界下标、类型匹配的空指针、颠倒的 `clamp` 边界和有符号最小值的取负或 `abs` 会调用 `std::abort`。外部输入应提前验证。
- 格式化可能抛出异常。当前不承诺整个项目可在关闭异常时构建。
