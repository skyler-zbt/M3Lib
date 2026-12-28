# M3Lib API 参考

[首页](../README.zh-CN.md) · [English](API.md)

M3Lib 为 CPU 提供固定尺寸的向量、矩阵、四元数及相关数学运算。使用 `import m3;` 导入公开接口。除标准库特化外，以下名称均位于命名空间 `m3`。

## 目录

1. [类型](#类型)
2. [概念](#概念)
3. [函数](#函数)
   1. [向量](#向量)
   2. [矩阵乘法与存储](#矩阵乘法与存储)
   3. [除法与写回](#除法与写回)
   4. [通用函数](#通用函数)
   5. [幂、指数和对数](#幂指数和对数)
   6. [角度与三角函数](#角度与三角函数)
   7. [几何函数](#几何函数)
   8. [矩阵求逆](#矩阵求逆)
   9. [四元数旋转](#四元数旋转)
   10. [齐次变换](#齐次变换)
4. [辅助类](#辅助类)
5. [注解](#注解)
   1. [数值域](#数值域)
   2. [选择普通版或 `try_` 版](#选择普通版或-try_-版)
6. [错误](#错误)
   1. [错误类型](#错误类型)
   2. [InverseError](#inverseerror)
   3. [DivideError](#divideerror)
   4. [RotationError](#rotationerror)
   5. [错误处理](#错误处理)
7. [概要](#概要)

## 类型

由模块 `m3` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`Vec`](api/vector.zh-CN.md#vec) | 一至四维向量（类模板） |
| [`vec2`](api/vector.zh-CN.md#类型别名) [`vec3`](api/vector.zh-CN.md#类型别名) [`vec4`](api/vector.zh-CN.md#类型别名) | 单精度浮点向量 |
| [`ivec2`](api/vector.zh-CN.md#类型别名) [`ivec3`](api/vector.zh-CN.md#类型别名) [`ivec4`](api/vector.zh-CN.md#类型别名) | 整数向量 |
| [`Mat`](api/matrix.zh-CN.md#mat) | 按列存储的二至四阶方阵（类模板） |
| [`Mat2`](api/matrix.zh-CN.md#类型别名) [`Mat3`](api/matrix.zh-CN.md#类型别名) [`Mat4`](api/matrix.zh-CN.md#类型别名) | 二至四阶方阵的别名模板 |
| [`Quat`](api/rotation.zh-CN.md#quat) [`quat`](api/rotation.zh-CN.md#quat) | 四元数类模板及其单精度别名 |
| [`Qualifier`](api/types.zh-CN.md#qualifier) | 向量、矩阵列和四元数的对齐方式（枚举） |

## 概念

由模块 `m3` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`c_Arithmetic`](api/types.zh-CN.md#c_arithmetic-c_floatingpoint-c_divisioninteger) | 无 cv 限定的算术类型 |
| [`c_FloatingPoint`](api/types.zh-CN.md#c_arithmetic-c_floatingpoint-c_divisioninteger) | 浮点类型 |
| [`c_DivisionInteger`](api/types.zh-CN.md#c_arithmetic-c_floatingpoint-c_divisioninteger) | 除 `bool` 及其 cv 限定形式以外的整数类型 |
| [`c_ValidVecDimension`](api/types.zh-CN.md#c_validvecdimension-c_validmatrixsize) | 支持的向量维数 |
| [`c_ValidMatrixSize`](api/types.zh-CN.md#c_validvecdimension-c_validmatrixsize) | 支持的矩阵尺寸 |
| [`c_VectorLike`](api/types.zh-CN.md#c_vectorlike-c_matrixlike) | 固定维数向量的类型要求 |
| [`c_MatrixLike`](api/types.zh-CN.md#c_vectorlike-c_matrixlike) | 固定尺寸矩阵的类型要求 |

## 函数

### 向量

由模块 `m3.vector` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`Vec::Vec`](api/vector.zh-CN.md#vecvec) | 构造向量 |
| [`operator[]`](api/vector.zh-CN.md#分量访问) | 按下标访问分量 |
| [`x, y, z, w`](api/vector.zh-CN.md#分量访问) [`r, g, b, a`](api/vector.zh-CN.md#分量访问) [`s, t, p, q`](api/vector.zh-CN.md#分量访问) | 按位置、颜色或纹理坐标访问分量 |
| [`value_ptr`](api/vector.zh-CN.md#value_ptr) | 返回指向首分量的指针 |
| [`get`](api/vector.zh-CN.md#get) | 按编译期下标访问分量 |
| [`operator+`](api/vector.zh-CN.md#运算符) [`operator-`](api/vector.zh-CN.md#运算符) [`operator*`](api/vector.zh-CN.md#运算符) [`operator/`](api/vector.zh-CN.md#运算符) | 逐分量运算，除法不适用于 `bool` |
| [`operator+=`](api/vector.zh-CN.md#运算符) [`operator-=`](api/vector.zh-CN.md#运算符) [`operator*=`](api/vector.zh-CN.md#运算符) [`operator/=`](api/vector.zh-CN.md#运算符) | 将运算结果写回左操作数 |
| [`operator==`](api/vector.zh-CN.md#运算符) [`operator!=`](api/vector.zh-CN.md#运算符) | 比较两个向量是否相等 |

### 矩阵乘法与存储

由模块 `m3.matrix` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`Mat::Mat`](api/matrix.zh-CN.md#matmat) | 构造方阵 |
| [`operator[]`](api/matrix.zh-CN.md#operator-operator) [`operator()`](api/matrix.zh-CN.md#operator-operator) | 按列访问，或按列、行下标访问元素 |
| [`column_span`](api/matrix.zh-CN.md#column_span) | 返回单列的视图 |
| [`to_column_major_array`](api/matrix.zh-CN.md#to_column_major_array) | 按列复制所有元素到紧凑数组 |
| [`operator*`](api/matrix.zh-CN.md#矩阵乘法) | 计算矩阵积或矩阵与向量的乘积 |
| [`operator*=`](api/matrix.zh-CN.md#矩阵乘法) | 将矩阵积写回左操作数 |
| [`component_multiply`](api/matrix.zh-CN.md#component_multiply-component_divide) [`component_divide`](api/matrix.zh-CN.md#component_multiply-component_divide) | 逐元素相乘或相除，除法不适用于 `bool` |
| [`operator+`](api/matrix.zh-CN.md#其他运算符) [`operator-`](api/matrix.zh-CN.md#其他运算符) [`operator*`](api/matrix.zh-CN.md#其他运算符) [`operator/`](api/matrix.zh-CN.md#其他运算符) | 逐元素加减、取负及标量运算 |
| [`operator+=`](api/matrix.zh-CN.md#其他运算符) [`operator-=`](api/matrix.zh-CN.md#其他运算符) [`operator*=`](api/matrix.zh-CN.md#其他运算符) [`operator/=`](api/matrix.zh-CN.md#其他运算符) | 写回矩阵和、差或标量运算的结果 |
| [`operator==`](api/matrix.zh-CN.md#其他运算符) [`operator!=`](api/matrix.zh-CN.md#其他运算符) | 比较两个矩阵是否相等 |

### 除法与写回

由模块 `m3.vector` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`try_divide`](api/division.zh-CN.md#try_divide) | 整数向量逐分量相除或除以整数标量 |
| [`try_divide_into`](api/division.zh-CN.md#try_divide_into) | 整数向量的各分量均求商成功时写回结果 |
| [`add_into`](api/division.zh-CN.md#add_into-subtract_into-multiply_into-divide_into) [`subtract_into`](api/division.zh-CN.md#add_into-subtract_into-multiply_into-divide_into) | 写回向量的和或差 |
| [`multiply_into`](api/division.zh-CN.md#add_into-subtract_into-multiply_into-divide_into) [`divide_into`](api/division.zh-CN.md#add_into-subtract_into-multiply_into-divide_into) | 写回逐分量乘积或商 |

由模块 `m3.matrix` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`try_divide`](api/division.zh-CN.md#try_divide) | 整数矩阵除以整数标量 |
| [`try_component_divide`](api/division.zh-CN.md#try_component_divide) | 整数矩阵逐元素相除 |

### 通用函数

由模块 `m3.math` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`mix`](api/common.zh-CN.md#mix) | 线性插值与外插 |
| [`lerp`](api/common.zh-CN.md#lerp) | 与 `mix` 等价 |
| [`clamp`](api/common.zh-CN.md#clamp) | 将值限制在闭区间内 |
| [`abs`](api/common.zh-CN.md#abs) | 绝对值 |
| [`sign`](api/common.zh-CN.md#sign) | 符号函数 |
| [`floor`](api/common.zh-CN.md#floor) | 向负无穷取整 |
| [`ceil`](api/common.zh-CN.md#ceil) | 向正无穷取整 |
| [`fract`](api/common.zh-CN.md#fract) | 相对向下取整值的小数部分 |
| [`mod`](api/common.zh-CN.md#mod) | 按向下取整的商计算浮点余数 |
| [`min`](api/common.zh-CN.md#min) | 两值中的较小值 |
| [`max`](api/common.zh-CN.md#max) | 两值中的较大值 |
| [`step`](api/common.zh-CN.md#step) | 阶跃函数 |
| [`smoothstep`](api/common.zh-CN.md#smoothstep) | 从起点到终点作三次插值 |

### 幂、指数和对数

由模块 `m3.math` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`pow`](api/transcendental.zh-CN.md#pow) | 求指定次幂 |
| [`sqrt`](api/transcendental.zh-CN.md#sqrt) | 平方根 |
| [`inversesqrt`](api/transcendental.zh-CN.md#inversesqrt) | 平方根的倒数 |
| [`exp`](api/transcendental.zh-CN.md#exp) | 自然指数 |
| [`exp2`](api/transcendental.zh-CN.md#exp2) | 以 2 为底的指数 |
| [`log`](api/transcendental.zh-CN.md#log) | 自然对数 |
| [`log2`](api/transcendental.zh-CN.md#log2) | 以 2 为底的对数 |

### 角度与三角函数

由模块 `m3.math` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`sin`](api/transcendental.zh-CN.md#sin) | 正弦 |
| [`cos`](api/transcendental.zh-CN.md#cos) | 余弦 |
| [`tan`](api/transcendental.zh-CN.md#tan) | 正切 |
| [`asin`](api/transcendental.zh-CN.md#asin) | 反正弦 |
| [`acos`](api/transcendental.zh-CN.md#acos) | 反余弦 |
| [`atan`](api/transcendental.zh-CN.md#atan) | 反正切 |
| [`atan2`](api/transcendental.zh-CN.md#atan2) | 由两个坐标求极角 |
| [`radians`](api/transcendental.zh-CN.md#radians) | 将度转换为弧度 |
| [`degrees`](api/transcendental.zh-CN.md#degrees) | 将弧度转换为度 |

### 几何函数

由模块 `m3.math` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`dot`](api/geometry.zh-CN.md#dot) | 点积 |
| [`cross`](api/geometry.zh-CN.md#cross) | 三维叉积 |
| [`length`](api/geometry.zh-CN.md#length) | 欧几里得范数 |
| [`distance`](api/geometry.zh-CN.md#distance) | 两点间的欧几里得距离 |
| [`normalize`](api/geometry.zh-CN.md#normalize) | 方向相同的单位向量 |
| [`reflect`](api/geometry.zh-CN.md#reflect) | 表面反射 |
| [`refract`](api/geometry.zh-CN.md#refract) | 折射与全反射判定 |

### 矩阵求逆

由模块 `m3.math` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`inverse`](api/matrix.zh-CN.md#inverse) | 返回近似逆矩阵，失败时每个元素均为 NaN |
| [`try_inverse`](api/matrix.zh-CN.md#try_inverse) | 返回经过验证的近似逆矩阵或错误 |

### 四元数旋转

由模块 `m3.quaternion` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`Quat::Quat`](api/rotation.zh-CN.md#quatquat) | 构造单位四元数 |
| [`Quat::from_xyzw`](api/rotation.zh-CN.md#from_xyzw) | 用原始系数构造 |
| [`Quat::to_xyzw`](api/rotation.zh-CN.md#to_xyzw) | 将系数复制到数组 |
| [`Quat::x, y, z, w`](api/rotation.zh-CN.md#x-y-z-w) | 读取单个系数 |
| [`operator*`](api/rotation.zh-CN.md#operator) | 哈密顿积与旋转复合 |
| [`conjugate`](api/rotation.zh-CN.md#conjugate) | 四元数共轭 |

由模块 `m3.math` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`try_normalize`](api/rotation.zh-CN.md#try_normalize) | 检查并归一化四元数 |
| [`try_quat_from_axis_angle`](api/rotation.zh-CN.md#try_quat_from_axis_angle) | 用转轴和角度构造单位四元数 |
| [`rotate`](api/rotation.zh-CN.md#rotate) | 旋转三维向量 |
| [`to_mat3`](api/rotation.zh-CN.md#to_mat3) | 将旋转转换成 3×3 矩阵 |
| [`to_mat4`](api/rotation.zh-CN.md#to_mat4) | 将旋转嵌入 4×4 矩阵 |

### 齐次变换

由模块 `m3.math` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`transform_point`](api/rotation.zh-CN.md#transform_point) | 变换点，在齐次分量非零时执行透视除法 |
| [`transform_direction`](api/rotation.zh-CN.md#transform_direction) | 变换方向并忽略平移 |

## 辅助类

导入 `m3.vector` 后可用 · 命名空间 `std`

| 名称 | 说明 |
| --- | --- |
| [`std::tuple_size`](api/vector.zh-CN.md#stdtuple_size-stdtuple_element) [`std::tuple_element`](api/vector.zh-CN.md#stdtuple_size-stdtuple_element) | 支持向量的结构化绑定 |
| [`std::formatter`](api/vector.zh-CN.md#stdformatter) | 用标准范围格式说明设置整个向量及其分量的输出格式 |

导入 `m3.matrix` 后可用 · 命名空间 `std`

| 名称 | 说明 |
| --- | --- |
| [`std::formatter`](api/matrix.zh-CN.md#stdformatter) | 按列格式化矩阵，默认带 `cols` 前缀 |

导入 `m3.quaternion` 后可用 · 命名空间 `std`

| 名称 | 说明 |
| --- | --- |
| [`std::formatter`](api/rotation.zh-CN.md#stdformatter) | 格式化四元数的原始系数，默认带 `xyzw` 前缀 |

## 注解

### 数值域

各函数条目列出可用的重载、类型限制和定义域。`constexpr` 函数能否常量求值取决于实参、执行路径及标准库支持。部分输入在运行期有明确结果，但无法用于常量表达式。

浮点结果以 IEEE 754 运算、最近偶数舍入、渐进下溢和关闭浮点陷阱为前提。应保留次正规输入和结果（关闭 DAZ 和 FTZ）、有符号零、无穷和 NaN 的语义，避免快速数学优化和允许任意重排运算的优化。M3Lib 不切换调用线程的浮点模式，运算可能改变浮点状态标志。

对 `bool` 以外的整数元素，M3Lib 的加、减、乘和取负保留精确结果的低 `N` 位。`N` 为 `T` 的位宽，有符号类型计入符号位。点积、叉积和矩阵乘积也采用此规则。中间项可以相互抵消，最终结果能用 `T` 表示时即为精确值。有符号最小值取负后保持不变，对该值求 [`abs`](api/common.zh-CN.md#abs) 得到该类型的最大值。

公式可查阅 [GLSL 规范的内置函数章节](https://docs.vulkan.org/glsl/latest/chapters/builtinfunctions.html)。M3Lib 支持的重载以各条目为准。例如，[`clamp`](api/common.zh-CN.md#clamp) 使用标量上下界，[`mix`](api/common.zh-CN.md#mix) 使用标量权重。输入检查、相等时的选择和舍入结果可能与着色器不同。文档约定返回 NaN 时只保证结果类别，符号位和载荷可能随构建配置而变化。

### 选择普通版或 `try_` 版

普通版直接给出计算结果。需要判断运算是否成功或区分失败原因时，使用返回 `std::expected` 的受检版。成功条件见各函数条目。成功后可直接使用结果。

| 运算 | 普通版 | 受检版 |
| --- | --- | --- |
| [整数除法](api/division.zh-CN.md#除法运算) | 各分量独立求商。零和有符号最大值既可能是合法商，也可能是替代值。 | [`try_divide`](api/division.zh-CN.md#try_divide) 和 [`try_component_divide`](api/division.zh-CN.md#try_component_divide) 报告首个错误的原因和位置。 |
| 向量整数除法写回 | [`divide_into`](api/division.zh-CN.md#add_into-subtract_into-multiply_into-divide_into) 写入所有分量，包括替代值。 | [`try_divide_into`](api/division.zh-CN.md#try_divide_into) 仅在全部分量求商成功时写回。 |
| 浮点方阵求逆 | [`inverse`](api/matrix.zh-CN.md#inverse) 失败时返回所有元素均为 NaN 的矩阵。 | [`try_inverse`](api/matrix.zh-CN.md#try_inverse) 返回经过验证的近似逆矩阵或 [`InverseError`](#inverseerror)。 |

## 错误

### 错误类型

由模块 `m3` 导出 · 命名空间 `m3`

| 名称 | 说明 |
| --- | --- |
| [`InverseError`](#inverseerror) | 矩阵求逆失败的原因（枚举） |
| [`DivideError`](#divideerror) | 首个无效商的原因和分量下标（类） |
| [`DivideReason`](#divideerror) | 整数除法失败的原因（枚举） |
| [`RotationError`](#rotationerror) | 四元数归一化和轴角构造的错误（枚举） |

### InverseError

[`try_inverse`](api/matrix.zh-CN.md#try_inverse) 失败时返回以下 [`InverseError`](api/matrix.zh-CN.md#inverseerror) 枚举值之一。

| 错误 | 含义 | 常见原因 | 处理建议 |
| --- | --- | --- | --- |
| `InverseError::non_finite_input` | 矩阵含 NaN 或无穷 | 上游计算溢出 | 检查矩阵来源 |
| `InverseError::singular` | 存入的矩阵没有逆 | 某个轴的缩放为零 | 检查缩放或跳过该对象 |
| `InverseError::result_overflow` | 精确逆中有分量舍入为无穷 | 缩放量过小 | 改用指数范围更大的类型 |
| `InverseError::numerical_failure` | 无法可靠完成计算或分类 | 系数的指数跨度可能过大 | 调整单位或精度 |
| `InverseError::unreliable_result` | 候选逆未通过精度或秩验证 | 舍入后可能降秩 | 提高分量精度或跳过该运算 |

### DivideError

[`try_divide`](api/division.zh-CN.md#try_divide) · [`try_component_divide`](api/division.zh-CN.md#try_component_divide) · [`try_divide_into`](api/division.zh-CN.md#try_divide_into)

[`DivideError`](api/division.zh-CN.md#divideerror-dividereason) 的 `reason` 表示错误原因，`component` 是首个出错分量从零开始的下标。矩阵按列遍历，下标为 `列号 * R + 行号`，其中 `R` 为行数。

| 原因 | 含义 | 常见原因 | 处理建议 |
| --- | --- | --- | --- |
| `DivideReason::zero_divisor` | 除数为零 | 除数向量含零分量 | 检查对应的除数 |
| `DivideReason::quotient_out_of_range` | 商超出元素类型范围 | 有符号最小值除以 −1 | 先转换到更宽的整数类型 |

### RotationError

[`try_normalize`](api/rotation.zh-CN.md#try_normalize) 和 [`try_quat_from_axis_angle`](api/rotation.zh-CN.md#try_quat_from_axis_angle) 用 [`RotationError`](api/rotation.zh-CN.md#rotationerror) 报告失败原因。

| 错误 | 含义 | 常见原因 | 处理建议 |
| --- | --- | --- | --- |
| `RotationError::zero_axis` | 旋转轴为零向量 | 两个端点重合 | 提供非零轴 |
| `RotationError::zero_norm` | 四元数的四个系数均为零 | 用零值表示无旋转 | 无旋转时使用单位四元数 |
| `RotationError::non_finite_input` | 角度、轴或四元数含 NaN 或无穷 | 输入计算可能溢出 | 检查角度和各分量 |

### 错误处理

- 先检查 `std::expected` 是否成功。成功时，解引用取得结果，或在使用 [`try_divide_into`](api/division.zh-CN.md#try_divide_into) 时直接读取 `out`。失败时用 `error()` 读取原因。使用指向结果的指针或视图期间，应保持结果对象存活。
- 向量或矩阵的下标越界时调用 `std::abort`。来自外部的下标应在使用前检查。
- 使用运行期格式字符串格式化[向量](api/vector.zh-CN.md#stdformatter)、[矩阵](api/matrix.zh-CN.md#stdformatter)或[四元数](api/rotation.zh-CN.md#stdformatter)时，由调用方处理标准库抛出的 `std::format_error`。当前不承诺整个项目可在关闭异常时构建。

## 概要

```cpp
import std;
import m3;
```

显式导入 `std` 可使用标准库名称、格式化和结构化绑定。以下各页的概要省略了部分可推导的模板参数和诊断属性。

| 分类 | 声明 | 导出模块 |
| --- | --- | --- |
| [类型要求与对齐](api/types.zh-CN.md) | [概要](api/types.zh-CN.md#概要) | `m3` |
| [向量](api/vector.zh-CN.md) | [概要](api/vector.zh-CN.md#概要) | `m3.vector` |
| [方阵与求逆](api/matrix.zh-CN.md) | [概要](api/matrix.zh-CN.md#概要) | `m3.matrix` `m3.math` |
| [除法与输出参数](api/division.zh-CN.md) | [概要](api/division.zh-CN.md#概要) | `m3.division` `m3.vector` `m3.matrix` |
| [通用数学函数](api/common.zh-CN.md) | [概要](api/common.zh-CN.md#概要) | `m3.math` |
| [幂、对数与三角函数](api/transcendental.zh-CN.md) | [概要](api/transcendental.zh-CN.md#概要) | `m3.math` |
| [向量几何](api/geometry.zh-CN.md) | [概要](api/geometry.zh-CN.md#概要) | `m3.math` |
| [四元数、旋转与齐次变换](api/rotation.zh-CN.md) | [概要](api/rotation.zh-CN.md#概要) | `m3.quaternion` `m3.math` |

实现分区和 `m3::detail` 中的名称可能随版本变化。
