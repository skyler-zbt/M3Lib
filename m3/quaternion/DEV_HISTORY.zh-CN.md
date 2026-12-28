# 四元数开发历史

[English](DEV_HISTORY.md) · [项目开发历史](../../docs/DEV_HISTORY.zh-CN.md) · [四元数与旋转](../../docs/api/rotation.zh-CN.md) · [旋转测试](../../tests/regression/test_quaternion.cpp)

## 主要变更

### 2026-05-10 至 2026-08-12 · 计划为三维变换提供四元数支持

[5 月的 README](https://github.com/skyler-zbt/M3Lib/blob/cc9b08243c7f9acfdb81253251763eda6fbbd39a/README.zh-CN.md#L39-L44)将四元数列为计划支持的功能。[6 月的方案](https://github.com/skyler-zbt/M3Lib/blob/7805d0595da34e5d337402a6969235638a1f439d/ROADMAP.md#L53-L60)考虑了轴角构造、根据朝向构造旋转、欧拉角和球面插值。[8 月的方案](https://github.com/skyler-zbt/M3Lib/blob/97bf807ab7e7338b13bcb5109b5c013de70a6986/ROADMAP.md#L133-L138)提出为四元数运算设置独立的 `m3.math:quaternion` 模块分区。[12 月的设计决策](#2026-12-09--确定四元数约定和首批接口)缩小了首批实现的范围。

### 2026-11-21 · 先修复 CPU 数学接口，再实现四元数

[项目计划](../../docs/DEV_HISTORY.zh-CN.md#2026-11-21--优先修复-cpu-数学接口)优先修复 CPU 数学接口。四元数方案计划先实现基本旋转，将插值留到后续处理。旋转约定、复合顺序、非单位输入的处理方式和对外交换系数的顺序当时尚未确定。

为区分两种复合顺序，测试方案选取了绕不同轴的两次旋转。按右手系主动旋转的约定，从 +Y 方向出发，先绕 X 轴旋转 +90°，再绕 Y 轴旋转 +90°，结果指向 +X。交换顺序后，结果指向 +Z。[旋转测试](../../tests/regression/test_quaternion.cpp)验证了两种顺序，比较了四元数与矩阵的旋转结果，还用四个互不相同的系数检查读写顺序，避免单位四元数中相同的零分量掩盖顺序错误。

### 2026-12-09 · 确定四元数约定和首批接口

设计采用右手系、主动旋转和列向量，角度以弧度表示。绕 +Z 轴正向旋转四分之一圈，会将 +X 转到 +Y。对单位四元数而言，哈密顿积 `a * b` 先应用 `b`，再应用 `a`。允许浮点舍入误差时，`rotate(a * b, v)`、`rotate(a, rotate(b, v))` 和 `to_mat3(a) * to_mat3(b) * v` 的结果一致。

首批实现于 2026-12-10 记入提交 `235bbb2`，包括 `Quat<T, Q>` 和它的 `float` 别名 `quat`。默认构造得到单位旋转。`from_xyzw` 和 `to_xyzw` 按 `(x, y, z, w)` 顺序读写系数，标量分量排在最后。[旋转接口](../../docs/api/rotation.zh-CN.md)还包括分量访问、共轭、旋转复合、带检查的归一化和轴角构造、向量旋转，以及转换为 3×3 或 4×4 矩阵。

`try_normalize` 接受有限的非零四元数。`try_from_axis_angle` 要求角度有限，并会将有限的非零转轴归一化。先缩放再计算范数可以处理极大的有限输入。在支持渐进下溢的环境中，也能处理非零的次正规数输入。哈密顿积保留计算所得的系数，调用方可以用 `try_normalize` 修正多次复合后累积的长度偏差。`rotate`、`to_mat3` 和 `to_mat4` 要求输入为有限的单位四元数，允许浮点舍入误差。

### 2026-12-09 · 为后续的 Transform 选定姿态表示

`Transform` 的设计方案选定单位四元数来存储姿态，变换复合和序列化都使用该姿态。欧拉角用于输入、编辑和显示。旋转轴顺序、采用固定轴还是随动轴、输出角度范围以及奇异姿态下的处理方式仍待确定。首批四元数接口未包含 `Transform` 或欧拉角转换。

### 2026-12-18 · 在轴角构造函数名中标明四元数

自由函数 `try_from_axis_angle` 更名为 [`try_quat_from_axis_angle`](../../docs/api/rotation.zh-CN.md#try_quat_from_axis_angle)。新名称让调用者在使用 `auto` 接收结果时也能看出构造的是四元数。转轴归一化、角度单位和错误处理方式保持不变。

### 2026-12-27 · 格式化四元数的原始系数

[`m3.quaternion` 主接口](quaternion.cppm)重新导出两个分区。[`m3.quaternion:quat`](quat.cppm) 定义 `Quat`、别名 `quat`、乘法和共轭运算。[`m3.quaternion:std_support`](std_support.cppm) 导入类型分区并定义 `std::formatter` 特化。

四元数格式化器将 `to_xyzw()` 返回的数组传给 `std::range_formatter`，默认用 `xyzw` 前缀标明系数顺序。格式化时保留原始系数，便于直接检查非单位四元数。

### 2026-12-28 · 核对大角度轴角构造的旋转结果

在 `21a13f8` 上，用有效位数为 64 位的 `long double` 将正 X 轴绕正 Z 轴旋转 2⁶⁴ 弧度。Windows x64 上的 GCC 16.2.0 搭配 libstdc++、Clang 23.1.8 分别搭配 libc++ 和 libstdc++，在 Debug 和 Release 下调用 [`try_quat_from_axis_angle`](../../docs/api/rotation.zh-CN.md#try_quat_from_axis_angle) 均成功。四元数的平方范数与 1 相差约一个机器精度 ε。

旋转结果的前两个分量约为 `(-0.949812, 0.312821)`，独立高精度参考值约为 `(-0.999722, 0.023599)`。直接计算半角的正弦和余弦也观察到相同的系数偏差。仅检查单位长度无法发现这类角度误差。
