# 矩阵模块开发历史

[English](DEV_HISTORY.md) · [项目历史](../../docs/DEV_HISTORY.zh-CN.md) · [矩阵乘法与存储](../../docs/API.zh-CN.md#矩阵乘法与存储) · [矩阵求逆](../../docs/API.zh-CN.md#矩阵求逆)

## 主要变更

### 2026-06-19 · 引入方阵

首版 `Mat` 为方阵提供了[列主序存储](../detail/DEV_HISTORY.zh-CN.md#2026-06-19--将存储移入对应的类型模块)、元素访问和算术运算。非方阵的支持留待后续讨论。

### 2026-11-09 · 修正矩阵乘法的下标顺序

乘积中位于 `(c, r)` 的元素等于左矩阵第 `r` 行与右矩阵第 `c` 列的点积。由于下标先列后行，求和的每一项都是 `a(k, r) * b(c, k)`。[乘法实现](mat_operators.cppm)先把 `A *= B` 的结果存入临时矩阵，再写回 `A`，因此也支持 `A *= A`。`Vec * Mat` 返回的向量长度等于矩阵列数。[测试](../../tests/regression/test_matrix.cpp)覆盖了交换顺序后乘积不同的矩阵、向量左乘和右乘矩阵，以及矩阵自乘。

### 2026-11-09 · 区分矩阵运算与逐元素运算

矩阵间的 `*` 和 `*=` 保留矩阵乘法语义，可用于组合变换。逐元素乘法使用新增的 `component_multiply`。矩阵间原有的逐元素除法 `A / B` 和 `A /= B` 分别改为 `component_divide(A, B)` 和 `A = component_divide(A, B)`。矩阵除以标量的操作仍然保留。当时 `component_divide` 遇到正零或负零都会调用 `std::abort()`。[12 月的变更](../detail/DEV_HISTORY.zh-CN.md#2026-12-09--区分整数除法和浮点除法)为[整数和浮点数除法](../../docs/API.zh-CN.md#除法与写回)分别规定了错误处理方式。

对于方阵，[GLM](https://github.com/g-truc/glm/blob/6f14f4792a0cde5d0cf2c910506724d61cb95834/glm/detail/type_mat4x4.inl#L247-L252) 将 `A /= B` 实现为 `A *= inverse(B)`。M3Lib 和 [DirectXMath](https://learn.microsoft.com/en-us/windows/win32/api/directxmath/nf-directxmath-xmmatrixinverse) 都提供[独立的求逆函数](../math/DEV_HISTORY.zh-CN.md#2026-11-09--为浮点方阵实现求逆)。调用者可以求逆一次，按需选择在左侧或右侧乘以逆矩阵。

### 2026-11-15 · 支持在常量求值时从指针构造矩阵

指针构造函数增加了 `constexpr`，可以在常量求值时按列主序复制常量数组。当时，`Mat` 和它的基类 `MatrixBase` 将该重载限定为可转换成 `const T*` 的指针。数组、`T*` 和 `const T*` 仍可使用，仅靠用户自定义转换才能得到指针的对象不再匹配。这样，`Mat3<float>{0}` 会明确选中标量构造函数。[布尔矩阵对角线的构造](#2026-12-17--禁止用类型不匹配的指针初始化布尔矩阵的对角线)还有另一种隐式转换问题，后来单独修复。

### 2026-11-21 · 提议按列紧凑导出矩阵

原来的矩阵 `value_ptr()` 指向第一列内部的标量数组。[每一列](matrix_storage.cppm)都拥有独立的数组，末尾还可能含有对齐填充。即使没有填充，第一列的数组也不包含其他列。为方便向 C 接口传递全部元素，提议将 `(c, r)` 处的元素复制到同一个数组的 `c * R + r` 位置。写入着色器缓冲区时仍需确认列间距是否匹配。

在 Windows x64 上，使用 GCC 16.2 和 `-O3 -march=x86-64 -mtune=generic -fno-fast-math -ffp-contract=off` 对比了单个标量数组和按列存储向量两种布局。对于默认的 `float` 类型，读取 `Mat3` 的 `(2, 1)` 元素、用 `Mat3` 或 `Mat4` 乘向量、两个 `Mat4` 相乘时，两种布局生成的指令相同。两个 `Mat3` 相乘时，生成的指令不同。仅凭指令差异无法判断运行速度。

还需保留列赋值语义。如果下标运算返回 `std::span`，`m[c] = other[c]` 只会改变视图指向，目标列的元素保持原值。[奇异矩阵测试](../../tests/regression/test_inverse.cpp)依赖这条语句复制整列。

### 2026-12-09 · 提供列视图与紧凑导出

[矩阵实现](mat.cppm)保留了列向量，用两个操作取代矩阵的 `value_ptr()`。`column_span(c)` 从左值矩阵借用一列，`to_column_major_array()` 按列复制全部元素并排除填充。从临时矩阵访问列或元素时，接口按值返回。

### 2026-12-10 · 避免标量复合乘法中的有符号溢出

在 `int` 为 32 位的平台上，两个 `uint16_t` 操作数经整数提升后相乘可能发生有符号溢出。[矩阵与标量的 `*=`](mat_operators.cppm) 改为逐列调用[向量乘法](../vector/operators.cppm)，使用无符号中间值。[回归测试](../../tests/regression/test_matrix.cpp)检查对角元为 65,535 的 `uint16_t` 矩阵乘以 65,535 后，对角元是否为 1。

构造矩阵时也开始拒绝长度未知的数组，避免 `extern bool data[]` 等数组在长度未知时选中标量重载。

### 2026-12-17 · 禁止用类型不匹配的指针初始化布尔矩阵的对角线

此前，非空 `int*` 可能隐式转换为 `true`，进而构造出布尔单位矩阵。`MatrixBase` 开始拒绝类型不匹配的原始指针和成员指针。当时仍可用布尔数据缓冲区、布尔标量和 `{0}` 构造矩阵。详见[构造测试](../../tests/regression/test_arithmetic.cpp)。

### 2026-12-19 · 将矩阵构造和访问移入 Mat

[`Mat`](mat.cppm) 接管了 `MatrixBase` 的构造、索引、列视图和紧凑导出功能，原有基类随之移除。`Mat` 直接持有私有的 [`MatrixStorage`](matrix_storage.cppm) 成员，其中的数组仍以 `Vec` 为列类型。对左值矩阵，`m[c]` 仍然返回对应列的引用。

### 2026-12-27 · 按列格式化矩阵

[`m3.matrix:std_support` 分区](std_support.cppm)导入 [`m3.matrix:mat`](mat.cppm)，并通过普通导入复用 `m3.vector` 的[向量格式化器](../vector/std_support.cppm)。`m3.matrix` 不重新导出 `m3.vector`。[矩阵示例](../../docs/api/matrix.zh-CN.md#按列导出矩阵)演示了如何只导入 `std` 和 `m3.matrix` 就能对列向量使用结构化绑定和格式化。

矩阵格式化器将列向量组成的只读 `span` 传给 `std::range_formatter`。默认输出用 `cols` 前缀标明列顺序，如 `cols[[1, 2], [3, 4]]`。列间的对齐填充不会出现在输出中。

在 MSVC 19.52 下，单独导入矩阵模块的测试在查询列向量的元组特征时编译失败。详见[独立导入测试](../../tests/DEV_HISTORY.zh-CN.md#2026-12-27--msvc-单独导入矩阵模块时的编译错误)。

### 2026-12-28 · 按元素个数逐列复制并开放整数除法

[`Mat{ptr, count}`](mat.cppm) 按列优先顺序读取标量，`count` 表示标量个数。构造函数通过各列复制至多 `C * R` 个元素，跳过对齐填充。最后一列未填满的部分和缺少的列均补零。指针为空或个数非正时得到零矩阵。

[矩阵运算符](mat_operators.cppm)为非布尔整数开放了标量除法 `/`、`/=` 和逐元素除法 `component_divide`。两个矩阵之间仍不提供 `/`。[受检逐元素除法](../../docs/api/division.zh-CN.md#try_component_divide)按 `column * R + row` 报告首个错误的位置。复合加减与按值返回的加减共用低位保留规则。
