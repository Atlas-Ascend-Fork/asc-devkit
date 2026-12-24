# Reg矢量计算接口理论性能汇总

本节汇总介绍了Reg矢量计算接口的理论性能，本节内容仅针对如下型号生效：

<!-- npu="960" id1 -->
Ascend 960DT系列产品
<!-- end id1 -->
<!-- npu="950" id2 -->
Ascend 950PR&950DT系列产品
<!-- end id2 -->

本节汇总的理论性能均为单指令理论性能，实际性能还需考虑指令发射情况，请参考[Reg矢量计算接口指令发射能力汇总](../appendix/reg_vector_compute_interface_instruction_single_dual_issue_summary.md)。软仿实现的接口和数据类型不提供理论性能。
<!-- npu="950" id3 -->
**表**  RegTensor数据搬入（[NPU架构版本3510](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

| 接口 | 源操作数数据类型 | 目的操作数数据类型 | 理论并行度（elements/cycle） |
| -------- | ---------------- | ---------------- | ---------------- |
| 连续对齐搬入（LoadAlign） | b8 | b8 | 256 |
| 连续对齐搬入（LoadAlign） | b16 | b16 | 128 |
| 连续对齐搬入（LoadAlign） | b32 | b32 | 64 |
| 非连续对齐搬入（LoadAlign） | b8 | b8 | 128 |
| 非连续对齐搬入（LoadAlign） | b16 | b16 | 64 |
| 非连续对齐搬入（LoadAlign） | b32 | b32 | 32 |
| 连续非对齐搬入（LoadUnalign） | b8 | b8 | 256（LoadUnalign）/32（LoadUnalignPre） |
| 连续非对齐搬入（LoadUnalign） | b16 | b16 | 128（LoadUnalign）/16（LoadUnalignPre） |
| 连续非对齐搬入（LoadUnalign） | b32 | b32 | 64（LoadUnalign）/8（LoadUnalignPre） |
| 离散搬入（Gather） | b8 | b16 | 64 |
| 离散搬入（Gather） | b16 | b16 | 64 |
| 离散搬入（Gather） | b32 | b32 | 32 |
| 离散搬入（GatherB） | b8 | b8 | 128 |
| 离散搬入（GatherB） | b16 | b16 | 64 |
| 离散搬入（GatherB） | b32 | b32 | 32 |
| 离散搬入（GatherB） | b64 | b64 | 16 |
| Move | b8 | b8 | 256 |
| Move | b16 | b16 | 128 |
| Move | b32 | b32 | 64 |
| Move | b64 | b64 | 32 |
<!-- end id3 -->

<!-- npu="960" id4 -->
**表**  RegTensor数据搬入（[NPU架构版本9201](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

| 接口 | 源操作数数据类型 | 目的操作数数据类型 | 理论并行度（elements/cycle） |
| -------- | ---------------- | ---------------- | ---------------- |
| 连续对齐搬入（LoadAlign） | b8 | b8 | 512 |
| 连续对齐搬入（LoadAlign） | b16 | b16 | 256 |
| 连续对齐搬入（LoadAlign） | b32 | b32 | 128 |
| 非连续对齐搬入（LoadAlign） | b8 | b8 | 256 |
| 非连续对齐搬入（LoadAlign） | b16 | b16 | 128 |
| 非连续对齐搬入（LoadAlign） | b32 | b32 | 64 |
| 连续非对齐搬入（LoadUnAlign） | b8 | b8 | 512（LoadUnAlign）/64（LoadUnalignPre） |
| 连续非对齐搬入（LoadUnAlign） | b16 | b16 | 256（LoadUnAlign）/32（LoadUnalignPre） |
| 连续非对齐搬入（LoadUnAlign） | b32 | b32 | 128（LoadUnAlign）/16（LoadUnalignPre） |
| 离散搬入（Gather） | b8 | b16 | 64 |
| 离散搬入（Gather） | b16 | b16 | 64 |
| 离散搬入（Gather） | b32 | b32 | 32 |
| 离散搬入（GatherB） | b8 | b8 | 128 |
| 离散搬入（GatherB） | b16 | b16 | 64 |
| 离散搬入（GatherB） | b32 | b32 | 32 |
| 离散搬入（GatherB） | b64 | b64 | 16 |
| Move | b8 | b8 | 256 |
| Move | b16 | b16 | 128 |
| Move | b32 | b32 | 64 |
| Move | b64 | b64 | 32 |
<!-- end id4 -->

<!-- npu="950,960" id5 -->
**表**  RegTensor数据搬出

| 接口 | 源操作数数据类型 | 目的操作数数据类型 | 理论并行度（elements/cycle） |
| -------- | ---------------- | ---------------- | ---------------- |
| 连续对齐搬出（StoreAlign） | b8 | b8 | 256 |
| 连续对齐搬出（StoreAlign） | b16 | b16 | 128 |
| 连续对齐搬出（StoreAlign） | b32 | b32 | 64 |
| 非连续对齐搬出（StoreAlign） | b8 | b8 | 128 |
| 非连续对齐搬出（StoreAlign） | b16 | b16 | 64 |
| 非连续对齐搬出（StoreAlign） | b32 | b32 | 32 |
| 连续非对齐搬出（StoreUnalign） | b8 | b8 | 256（StoreUnalign）/32（StoreUnalignPost） |
| 连续非对齐搬出（StoreUnalign） | b16 | b16 | 128（StoreUnalign）/16（StoreUnalignPost） |
| 连续非对齐搬出（StoreUnalign） | b32 | b32 | 64（StoreUnalign）/8（StoreUnalignPost） |
| 离散搬出（Scatter） | b8 | b8 | 128 |
| 离散搬出（Scatter） | b16 | b16 | 64 |
| 离散搬出（Scatter） | b32 | b32 | 32 |
<!-- end id5 -->

<!-- npu="950,960" id6 -->
**表**  MaskReg数据搬入

| 接口 | 理论耗时（cycle） |
| -------- | ---------------- |
| MaskReg搬入（LoadAlign） | 1 |
| MaskReg搬入（MaskGenWithRegTensor） | 4 |
<!-- end id6 -->

<!-- npu="950,960" id7 -->
**表**  MaskReg数据搬出

| 接口 | 理论耗时（cycle） |
| -------- | ---------------- |
| MaskReg搬出（StoreAlign） | 1 |
| MaskReg非对齐搬出（StoreUnalign） | 1 |
<!-- end id7 -->

<!-- npu="950,960" id8 -->
**表**  MaskReg计算

| 接口 | 理论耗时（cycle） |
| -------- | ---------------- |
| Move | 1 |
| Interleave | 1 |
| DeInterleave | 1 |
| Select | 1 |
| Pack | 1 |
| UnPack | 1 |
| MoveMask | 1 |
<!-- end id8 -->

<!-- npu="950" id9 -->
**表**  基础算术（[NPU架构版本3510](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

| 接口 | 源操作数数据类型 | 目的操作数数据类型 | 理论并行度（elements/cycle） |
| -------- | ---------------- | ---------------- | ---------------- |
| Abs | int8_t | int8_t | 128 |
| Abs | int16_t | int16_t | 64 |
| Abs | half | half | 128 |
| Abs | int32_t | int32_t | 32 |
| Abs | float | float | 64 |
| Exp | half | half | 16 |
| Exp | float | float | 16 |
| Sqrt | half | half | 16 |
| Sqrt | float | float | 16 |
| Ln | half | half | 16 |
| Ln | float | float | 16 |
| Log | half | half | 16 |
| Log | float | float | 16 |
| Neg | int8_t | int8_t | 128 |
| Neg | int16_t | int16_t | 64 |
| Neg | half | half | 128 |
| Neg | int32_t | int32_t | 32 |
| Neg | float | float | 64 |
| Relu | half | half | 128 |
| Relu | int32_t | int32_t | 64 |
| Relu | float | float | 64 |
| Prelu | half | half | 128 |
| Prelu | float | float | 64 |
| LeakyRelu | half | half | 128 |
| LeakyRelu | float | float | 64 |
| Add | int8_t | int8_t | 128 |
| Add | uint8_t | uint8_t | 128 |
| Add | int16_t | int16_t | 64 |
| Add | uint16_t | uint16_t | 64 |
| Add | half | half | 128 |
| Add | bfloat16_t | bfloat16_t | 128 |
| Add | int32_t | int32_t | 32 |
| Add | uint32_t | uint32_t | 32 |
| Add | float | float | 64 |
| AddC | int32_t | int32_t | 32 |
| AddC | uint32_t | uint32_t | 32 |
| Div | half | half | 16 |
| Div | float | float | 16 |
| Max | int8_t | int8_t | 256 |
| Max | uint8_t | uint8_t | 256 |
| Max | int16_t | int16_t | 128 |
| Max | uint16_t | uint16_t | 128 |
| Max | half | half | 128 |
| Max | bfloat16_t | bfloat16_t | 128 |
| Max | int32_t | int32_t | 64 |
| Max | uint32_t | uint32_t | 64 |
| Max | float | float | 64 |
| Min | int8_t | int8_t | 256 |
| Min | uint8_t | uint8_t | 256 |
| Min | int16_t | int16_t | 128 |
| Min | uint16_t | uint16_t | 128 |
| Min | half | half | 128 |
| Min | bfloat16_t | bfloat16_t | 128 |
| Min | int32_t | int32_t | 64 |
| Min | uint32_t | uint32_t | 64 |
| Min | float | float | 64 |
| Mul | int16_t | int16_t | 64 |
| Mul | uint16_t | uint16_t | 64 |
| Mul | half | half | 128 |
| Mul | int32_t | int32_t | 32 |
| Mul | uint32_t | uint32_t | 32 |
| Mul | float | float | 64 |
| Mull | int32_t | int32_t | 32 |
| Mull | uint32_t | uint32_t | 32 |
| Sub | int8_t | int8_t | 128 |
| Sub | uint8_t | uint8_t | 128 |
| Sub | int16_t | int16_t | 64 |
| Sub | uint16_t | uint16_t | 64 |
| Sub | half | half | 128 |
| Sub | bfloat16_t | bfloat16_t | 128 |
| Sub | int32_t | int32_t | 32 |
| Sub | uint32_t | uint32_t | 32 |
| Sub | float | float | 64 |
| SubC | int32_t | int32_t | 32 |
| SubC | uint32_t | uint32_t | 32 |
| Adds | int8_t | int8_t | 128 |
| Adds | uint8_t | uint8_t | 128 |
| Adds | int16_t | int16_t | 64 |
| Adds | uint16_t | uint16_t | 64 |
| Adds | half | half | 128 |
| Adds | bfloat16_t | bfloat16_t | 128 |
| Adds | int32_t | int32_t | 32 |
| Adds | uint32_t | uint32_t | 32 |
| Adds | float | float | 64 |
| Maxs | int8_t | int8_t | 256 |
| Maxs | uint8_t | uint8_t | 256 |
| Maxs | int16_t | int16_t | 128 |
| Maxs | uint16_t | uint16_t | 128 |
| Maxs | half | half | 128 |
| Maxs | bfloat16_t | bfloat16_t | 128 |
| Maxs | int32_t | int32_t | 64 |
| Maxs | uint32_t | uint32_t | 64 |
| Maxs | float | float | 64 |
| Mins | int8_t | int8_t | 256 |
| Mins | uint8_t | uint8_t | 256 |
| Mins | int16_t | int16_t | 128 |
| Mins | uint16_t | uint16_t | 128 |
| Mins | half | half | 128 |
| Mins | bfloat16_t | bfloat16_t | 128 |
| Mins | int32_t | int32_t | 64 |
| Mins | uint32_t | uint32_t | 64 |
| Mins | float | float | 64 |
| Muls | int16_t | int16_t | 64 |
| Muls | uint16_t | uint16_t | 64 |
| Muls | half | half | 128 |
| Muls | int32_t | int32_t | 32 |
| Muls | uint32_t | uint32_t | 32 |
| Muls | float | float | 64 |
<!-- end id9 -->

<!-- npu="960" id10 -->
**表**  基础算术（[NPU架构版本9201](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

| 接口 | 源操作数数据类型 | 目的操作数数据类型 | 理论并行度（elements/cycle） |
| -------- | ---------------- | ---------------- | ---------------- |
| Abs | int8_t | int8_t | 256 |
| Abs | int16_t | int16_t | 128 |
| Abs | half | half | 128 |
| Abs | int32_t | int32_t | 64 |
| Abs | float | float | 64 |
| Exp | half | half | 64 |
| Exp | float | float | 32 |
| Sqrt | half | half | 32 |
| Sqrt | float | float | 32 |
| Ln | half | half | 32 |
| Ln | float | float | 32 |
| Log | half | half | 32 |
| Log | float | float | 32 |
| Neg | int8_t | int8_t | 256 |
| Neg | int16_t | int16_t | 128 |
| Neg | half | half | 128 |
| Neg | int32_t | int32_t | 64 |
| Neg | float | float | 64 |
| Relu | half | half | 128 |
| Relu | int32_t | int32_t | 64 |
| Relu | float | float | 64 |
| Prelu | half | half | 128 |
| Prelu | float | float | 64 |
| LeakyRelu | half | half | 128 |
| LeakyRelu | float | float | 64 |
| Add | int8_t | int8_t | 256 |
| Add | uint8_t | uint8_t | 256 |
| Add | int16_t | int16_t | 128 |
| Add | uint16_t | uint16_t | 128 |
| Add | half | half | 128 |
| Add | bfloat16_t | bfloat16_t | 128 |
| Add | int32_t | int32_t | 64 |
| Add | uint32_t | uint32_t | 64 |
| Add | float | float | 64 |
| AddC | int32_t | int32_t | 64 |
| AddC | uint32_t | uint32_t | 64 |
| Div | half | half | 32 |
| Div | float | float | 32 |
| Max | int8_t | int8_t | 256 |
| Max | uint8_t | uint8_t | 256 |
| Max | int16_t | int16_t | 128 |
| Max | uint16_t | uint16_t | 128 |
| Max | half | half | 128 |
| Max | bfloat16_t | bfloat16_t | 128 |
| Max | int32_t | int32_t | 64 |
| Max | uint32_t | uint32_t | 64 |
| Max | float | float | 64 |
| Min | int8_t | int8_t | 256 |
| Min | uint8_t | uint8_t | 256 |
| Min | int16_t | int16_t | 128 |
| Min | uint16_t | uint16_t | 128 |
| Min | half | half | 128 |
| Min | bfloat16_t | bfloat16_t | 128 |
| Min | int32_t | int32_t | 64 |
| Min | uint32_t | uint32_t | 64 |
| Min | float | float | 64 |
| Mul | int16_t | int16_t | 64 |
| Mul | uint16_t | uint16_t | 64 |
| Mul | half | half | 128 |
| Mul | int32_t | int32_t | 32 |
| Mul | uint32_t | uint32_t | 32 |
| Mul | float | float | 64 |
| Mull | int32_t | int32_t | 32 |
| Mull | uint32_t | uint32_t | 32 |
| Sub | int8_t | int8_t | 256 |
| Sub | uint8_t | uint8_t | 256 |
| Sub | int16_t | int16_t | 128 |
| Sub | uint16_t | uint16_t | 128 |
| Sub | half | half | 128 |
| Sub | bfloat16_t | bfloat16_t | 128 |
| Sub | int32_t | int32_t | 64 |
| Sub | uint32_t | uint32_t | 64 |
| Sub | float | float | 64 |
| SubC | int32_t | int32_t | 64 |
| SubC | uint32_t | uint32_t | 64 |
| Adds | int8_t | int8_t | 256 |
| Adds | uint8_t | uint8_t | 256 |
| Adds | int16_t | int16_t | 128 |
| Adds | uint16_t | uint16_t | 128 |
| Adds | half | half | 128 |
| Adds | bfloat16_t | bfloat16_t | 128 |
| Adds | int32_t | int32_t | 64 |
| Adds | uint32_t | uint32_t | 64 |
| Adds | float | float | 64 |
| Maxs | int8_t | int8_t | 256 |
| Maxs | uint8_t | uint8_t | 256 |
| Maxs | int16_t | int16_t | 128 |
| Maxs | uint16_t | uint16_t | 128 |
| Maxs | half | half | 128 |
| Maxs | bfloat16_t | bfloat16_t | 128 |
| Maxs | int32_t | int32_t | 64 |
| Maxs | uint32_t | uint32_t | 64 |
| Maxs | float | float | 64 |
| Mins | int8_t | int8_t | 256 |
| Mins | uint8_t | uint8_t | 256 |
| Mins | int16_t | int16_t | 128 |
| Mins | uint16_t | uint16_t | 128 |
| Mins | half | half | 128 |
| Mins | bfloat16_t | bfloat16_t | 128 |
| Mins | int32_t | int32_t | 64 |
| Mins | uint32_t | uint32_t | 64 |
| Mins | float | float | 64 |
| Muls | int16_t | int16_t | 64 |
| Muls | uint16_t | uint16_t | 64 |
| Muls | half | half | 128 |
| Muls | int32_t | int32_t | 32 |
| Muls | uint32_t | uint32_t | 32 |
| Muls | float | float | 64 |
<!-- end id10 -->

<!-- npu="950,960" id11 -->
**表**  逻辑计算

| 接口 | 源操作数数据类型 | 目的操作数数据类型 | 理论并行度（elements/cycle） |
| -------- | ---------------- | ---------------- | ---------------- |
| Not | int8_t | int8_t | 256 |
| Not | uint8_t | uint8_t | 256 |
| Not | int16_t | int16_t | 128 |
| Not | uint16_t | uint16_t | 128 |
| Not | half | half | 128 |
| Not | int32_t | int32_t | 64 |
| Not | uint32_t | uint32_t | 64 |
| Not | float | float | 64 |
| And | int8_t | int8_t | 256 |
| And | uint8_t | uint8_t | 256 |
| And | int16_t | int16_t | 128 |
| And | uint16_t | uint16_t | 128 |
| And | int32_t | int32_t | 64 |
| And | uint32_t | uint32_t | 64 |
| Or | int8_t | int8_t | 256 |
| Or | uint8_t | uint8_t | 256 |
| Or | int16_t | int16_t | 128 |
| Or | uint16_t | uint16_t | 128 |
| Or | int32_t | int32_t | 64 |
| Or | uint32_t | uint32_t | 64 |
| Xor | int8_t | int8_t | 256 |
| Xor | uint8_t | uint8_t | 256 |
| Xor | int16_t | int16_t | 128 |
| Xor | uint16_t | uint16_t | 128 |
| Xor | int32_t | int32_t | 64 |
| Xor | uint32_t | uint32_t | 64 |
| ShiftLeft | int8_t | int8_t | 256 |
| ShiftLeft | uint8_t | uint8_t | 256 |
| ShiftLeft | int16_t | int16_t | 128 |
| ShiftLeft | uint16_t | uint16_t | 128 |
| ShiftLeft | int32_t | int32_t | 64 |
| ShiftLeft | uint32_t | uint32_t | 64 |
| ShiftRight | int8_t | int8_t | 256 |
| ShiftRight | uint8_t | uint8_t | 256 |
| ShiftRight | int16_t | int16_t | 128 |
| ShiftRight | uint16_t | uint16_t | 128 |
| ShiftRight | int32_t | int32_t | 64 |
| ShiftRight | uint32_t | uint32_t | 64 |
| ShiftLefts | int8_t | int8_t | 256 |
| ShiftLefts | uint8_t | uint8_t | 256 |
| ShiftLefts | int16_t | int16_t | 128 |
| ShiftLefts | uint16_t | uint16_t | 128 |
| ShiftLefts | int32_t | int32_t | 64 |
| ShiftLefts | uint32_t | uint32_t | 64 |
| ShiftRights | int8_t | int8_t | 256 |
| ShiftRights | uint8_t | uint8_t | 256 |
| ShiftRights | int16_t | int16_t | 128 |
| ShiftRights | uint16_t | uint16_t | 128 |
| ShiftRights | int32_t | int32_t | 64 |
| ShiftRights | uint32_t | uint32_t | 64 |
<!-- end id11 -->

<!-- npu="950" id12 -->
**表**  复合计算（[NPU架构版本3510](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

| 接口 | 源操作数数据类型 | 目的操作数数据类型 | 理论并行度（elements/cycle） |
| -------- | ---------------- | ---------------- | ---------------- |
| AbsSub | half | half | 128 |
| AbsSub | float | float | 64 |
| Axpy | half | half | 128 |
| Axpy | float | float | 64 |
| ExpSub | half | float | 16 |
| ExpSub | float | float | 16 |
| MulDstAdd | half | half | 128 |
| MulDstAdd | bfloat16_t | bfloat16_t | 128 |
| MulDstAdd | float | float | 64 |
| MulAddDst | int16_t | int16_t | 64 |
| MulAddDst | uint16_t | uint16_t | 64 |
| MulAddDst | half | half | 128 |
| MulAddDst | bfloat16_t | bfloat16_t | 128 |
| MulAddDst | int32_t | int32_t | 32 |
| MulAddDst | uint32_t | uint32_t | 32 |
| MulAddDst | float | float | 64 |
| MulsCast | float | half | 64 |
<!-- end id12 -->

<!-- npu="960" id13 -->
**表**  复合计算（[NPU架构版本9201](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

| 接口 | 源操作数数据类型 | 目的操作数数据类型 | 理论并行度（elements/cycle） |
| -------- | ---------------- | ---------------- | ---------------- |
| AbsSub | half | half | 128 |
| AbsSub | float | float | 64 |
| Axpy | half | half | 128 |
| Axpy | float | float | 64 |
| ExpSub | half | float | 32 |
| ExpSub | float | float | 32 |
| ExpSub | half | half | 64 |
| MulDstAdd | half | half | 128 |
| MulDstAdd | bfloat16_t | bfloat16_t | 128 |
| MulDstAdd | float | float | 64 |
| MulAddDst | int16_t | int16_t | 64 |
| MulAddDst | uint16_t | uint16_t | 64 |
| MulAddDst | half | half | 128 |
| MulAddDst | bfloat16_t | bfloat16_t | 128 |
| MulAddDst | int32_t | int32_t | 32 |
| MulAddDst | uint32_t | uint32_t | 32 |
| MulAddDst | float | float | 64 |
| FusedNegMulAddDst | half | half | 128 |
| FusedNegMulAddDst | bfloat16_t | bfloat16_t | 128 |
| FusedNegMulAddDst | float | float | 64 |
| FusedNegMulSubDst | half | half | 128 |
| FusedNegMulSubDst | bfloat16_t | bfloat16_t | 128 |
| FusedNegMulSubDst | float | float | 64 |
| FusedMulSubDst | half | half | 128 |
| FusedMulSubDst | bfloat16_t | bfloat16_t | 128 |
| FusedMulSubDst | float | float | 64 |
| NegMulDstAdd | half | half | 128 |
| NegMulDstAdd | bfloat16_t | bfloat16_t | 128 |
| NegMulDstAdd | float | float | 64 |
| NegMulDstSub | half | half | 128 |
| NegMulDstSub | bfloat16_t | bfloat16_t | 128 |
| NegMulDstSub | float | float | 64 |
| MulDstSub | half | half | 128 |
| MulDstSub | bfloat16_t | bfloat16_t | 128 |
| MulDstSub | float | float | 64 |
| MulsCast | float | half | 64 |
| ReciprocalCast | fp8_e6m2_t | bfloat16_t | 64 |
<!-- end id13 -->

<!-- npu="950" id14 -->
**表**  比较与选择（[NPU架构版本3510](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

| 接口 | 源操作数数据类型 | 目的操作数数据类型 | 理论并行度（elements/cycle） |
| -------- | ---------------- | ---------------- | ---------------- |
| Compare | int8_t | MaskReg | 256 |
| Compare | uint8_t | MaskReg | 256 |
| Compare | int16_t | MaskReg | 128 |
| Compare | uint16_t | MaskReg | 128 |
| Compare | half | MaskReg | 128 |
| Compare | bfloat16_t | MaskReg | 128 |
| Compare | int32_t | MaskReg | 64 |
| Compare | uint32_t | MaskReg | 64 |
| Compare | float | MaskReg | 64 |
| Compares | int8_t | MaskReg | 256 |
| Compares | uint8_t | MaskReg | 256 |
| Compares | int16_t | MaskReg | 128 |
| Compares | uint16_t | MaskReg | 128 |
| Compares | half | MaskReg | 128 |
| Compares | bfloat16_t | MaskReg | 128 |
| Compares | int32_t | MaskReg | 64 |
| Compares | uint32_t | MaskReg | 64 |
| Compares | float | MaskReg | 64 |
| Select | int8_t | MaskReg | 256 |
| Select | uint8_t | MaskReg | 256 |
| Select | int16_t | MaskReg | 128 |
| Select | uint16_t | MaskReg | 128 |
| Select | half | MaskReg | 128 |
| Select | bfloat16_t | MaskReg | 128 |
| Select | int32_t | MaskReg | 64 |
| Select | uint32_t | MaskReg | 64 |
| Select | float | MaskReg | 64 |
| Squeeze | int8_t | int8_t | 51.2 |
| Squeeze | uint8_t | uint8_t | 51.2 |
| Squeeze | int16_t | int16_t | 25.6 |
| Squeeze | uint16_t | uint16_t | 25.6 |
| Squeeze | half | half | 25.6 |
| Squeeze | int32_t | int32_t | 12.8 |
| Squeeze | uint32_t | uint32_t | 12.8 |
| Squeeze | float | float | 12.8 |
<!-- end id14 -->

<!-- npu="960" id15 -->
**表**  比较与选择（[NPU架构版本9201](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

| 接口 | 源操作数数据类型 | 目的操作数数据类型 | 理论并行度（elements/cycle） |
| -------- | ---------------- | ---------------- | ---------------- |
| Compare | int8_t | MaskReg | 256 |
| Compare | uint8_t | MaskReg | 256 |
| Compare | int16_t | MaskReg | 128 |
| Compare | uint16_t | MaskReg | 128 |
| Compare | half | MaskReg | 128 |
| Compare | bfloat16_t | MaskReg | 128 |
| Compare | int32_t | MaskReg | 64 |
| Compare | uint32_t | MaskReg | 64 |
| Compare | float | MaskReg | 64 |
| Compares | int8_t | MaskReg | 256 |
| Compares | uint8_t | MaskReg | 256 |
| Compares | int16_t | MaskReg | 128 |
| Compares | uint16_t | MaskReg | 128 |
| Compares | half | MaskReg | 128 |
| Compares | bfloat16_t | MaskReg | 128 |
| Compares | int32_t | MaskReg | 64 |
| Compares | uint32_t | MaskReg | 64 |
| Compares | float | MaskReg | 64 |
| Select | int8_t | MaskReg | 256 |
| Select | uint8_t | MaskReg | 256 |
| Select | int16_t | MaskReg | 128 |
| Select | uint16_t | MaskReg | 128 |
| Select | half | MaskReg | 128 |
| Select | bfloat16_t | MaskReg | 128 |
| Select | int32_t | MaskReg | 64 |
| Select | uint32_t | MaskReg | 64 |
| Select | float | MaskReg | 64 |
| Squeeze | int8_t | int8_t | 64 |
| Squeeze | uint8_t | uint8_t | 64 |
| Squeeze | int16_t | int16_t | 32 |
| Squeeze | uint16_t | uint16_t | 32 |
| Squeeze | half | half | 32 |
| Squeeze | int32_t | int32_t | 16 |
| Squeeze | uint32_t | uint32_t | 16 |
| Squeeze | float | float | 16 |
<!-- end id15 -->

<!-- npu="950" id16 -->
**表**  类型转换（[NPU架构版本3510](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

| 接口 | 源操作数数据类型 | 目的操作数数据类型 | 理论并行度（elements/cycle） |
| -------- | ---------------- | ---------------- | ---------------- |
| Cast | float | int64_t | 16 |
| Cast | float | int32_t | 32 |
| Cast | float | int16_t | 32 |
| Cast | half | int32_t | 32 |
| Cast | half | int16_t | 64 |
| Cast | half | int8_t | 64 |
| Cast | float | half | 64 |
| Cast | float | bfloat16_t | 64 |
| Cast | half | float | 64 |
| Cast | bfloat16_t | float | 64 |
| Cast | float | hifloat8_t | 32 |
| Cast | hifloat8_t | float | 32 |
| Cast | half | hifloat8_t | 64 |
| Cast | hifloat8_t | half | 64 |
| Cast | float | fp8_e4m3fn_t | 32 |
| Cast | float | fp8_e5m2_t | 32 |
| Cast | fp4×2_e1m2_t | bfloat16_t | 64 |
| Cast | fp4×2_e2m1_t | bfloat16_t | 64 |
| Cast | bfloat16_t | fp4×2_e1m2_t | 64 |
| Cast | bfloat16_t | fp4×2_e2m1_t | 64 |
| Cast | uint8_t | half | 64 |
| Cast | int8_t | half | 64 |
| Cast | int16_t | half | 64 |
| Cast | int16_t | float | 32 |
| Cast | int32_t | float | 32 |
| Cast | int4×2_t | half | 64 |
| Cast | int4×2_t | int16_t | 64 |
| Cast | uint8_t | uint16_t | 64 |
| Cast | uint8_t | uint32_t | 32 |
| Cast | int8_t | int16_t | 64 |
| Cast | int8_t | int32_t | 32 |
| Cast | uint16_t | uint8_t | 64 |
| Truncate | half | half | 64 |
| Truncate | bfloat16_t | bfloat16_t | 64 |
| Truncate | float | float | 32 |
<!-- end id16 -->

<!-- npu="960" id17 -->
**表**  类型转换（[NPU架构版本9201](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

| 接口 | 源操作数数据类型 | 目的操作数数据类型 | 理论并行度（elements/cycle） |
| -------- | ---------------- | ---------------- | ---------------- |
| Cast | float | int64_t | 16 |
| Cast | float | int32_t | 32 |
| Cast | float | int16_t | 32 |
| Cast | half | int32_t | 32 |
| Cast | half | int16_t | 64 |
| Cast | half | int8_t | 64 |
| Cast | float | half | 64 |
| Cast | float | bfloat16_t | 64 |
| Cast | half | float | 64 |
| Cast | bfloat16_t | float | 64 |
| Cast | float | hifloat8_t | 32 |
| Cast | hifloat8_t | float | 32 |
| Cast | half | hifloat8_t | 64 |
| Cast | hifloat8_t | half | 64 |
| Cast | float | fp8_e4m3fn_t | 32 |
| Cast | float | fp8_e5m2_t | 32 |
| Cast | fp4x2_e1m2_t | bfloat16_t | 64 |
| Cast | fp4x2_e2m1_t | bfloat16_t | 64 |
| Cast | bfloat16_t | fp4x2_e1m2_t | 64 |
| Cast | bfloat16_t | fp4x2_e2m1_t | 64 |
| Cast | uint8_t | half | 64 |
| Cast | int8_t | half | 64 |
| Cast | int16_t | half | 64 |
| Cast | int16_t | float | 32 |
| Cast | int32_t | float | 32 |
| Cast | int4x2_t | half | 64 |
| Cast | int4x2_t | int16_t | 64 |
| Cast | uint8_t | uint16_t | 64 |
| Cast | uint8_t | uint32_t | 32 |
| Cast | int8_t | int16_t | 64 |
| Cast | int8_t | int32_t | 32 |
| Cast | uint16_t | uint8_t | 64 |
| Cast | half | fp8_e4m3fn_t | 64 |
| Cast | half | fp8_e5m2_t | 64 |
| Cast | bfloat16_t | fp8_e4m3fn_t | 64 |
| Cast | bfloat16_t | fp8_e5m2_t | 64 |
| Cast | fp8_e8m0_t | bfloat16_t | 64 |
| Cast | bfloat16_t | fp8_e8m0_t | 64 |
| Cast | fp8_e6m2_t | bfloat16_t | 64 |
| Cast | bfloat16_t | fp8_e6m2_t | 64 |
| Cast | half | bfloat16_t | 64 |
| Cast | bfloat16_t | half | 64 |
| Cast | fp8_e4m3fn_t | float | 32 |
| Cast | fp8_e5m2_t | float | 32 |
| Truncate | half | half | 64 |
| Truncate | bfloat16_t | bfloat16_t | 64 |
| Truncate | float | float | 32 |
<!-- end id17 -->

<!-- npu="950,960" id18 -->
**表**  归约计算

| 接口 | 源操作数数据类型 | 目的操作数数据类型 | 理论并行度（elements/cycle） |
| -------- | ---------------- | ---------------- | ---------------- |
| Reduce（ReduceType::SUM） | half | half | 128 |
| Reduce（ReduceType::SUM） | int16_t | int32_t | 64 |
| Reduce（ReduceType::SUM） | uint16_t | uint32_t | 64 |
| Reduce（ReduceType::SUM） | int32_t | int32_t | 64 |
| Reduce（ReduceType::SUM） | uint32_t | uint32_t | 64 |
| Reduce（ReduceType::SUM） | float | float | 64 |
| Reduce（ReduceType::MAX） | int16_t | int16_t | 128 |
| Reduce（ReduceType::MAX） | uint16_t | uint16_t | 128 |
| Reduce（ReduceType::MAX） | half | half | 128 |
| Reduce（ReduceType::MAX） | int32_t | int32_t | 64 |
| Reduce（ReduceType::MAX） | uint32_t | uint32_t | 64 |
| Reduce（ReduceType::MAX） | float | float | 64 |
| Reduce（ReduceType::MIN） | int16_t | int16_t | 128 |
| Reduce（ReduceType::MIN） | uint16_t | uint16_t | 128 |
| Reduce（ReduceType::MIN） | half | half | 128 |
| Reduce（ReduceType::MIN） | int32_t | int32_t | 64 |
| Reduce（ReduceType::MIN） | uint32_t | uint32_t | 64 |
| Reduce（ReduceType::MIN） | float | float | 64 |
| ReduceDataBlock（ReduceType::SUM） | half | half | 128 |
| ReduceDataBlock（ReduceType::SUM） | int32_t | int32_t | 64 |
| ReduceDataBlock（ReduceType::SUM） | uint32_t | uint32_t | 64 |
| ReduceDataBlock（ReduceType::SUM） | float | float | 64 |
| ReduceDataBlock（ReduceType::MAX） | int16_t | int16_t | 128 |
| ReduceDataBlock（ReduceType::MAX） | uint16_t | uint16_t | 128 |
| ReduceDataBlock（ReduceType::MAX） | half | half | 128 |
| ReduceDataBlock（ReduceType::MAX） | int32_t | int32_t | 64 |
| ReduceDataBlock（ReduceType::MAX） | uint32_t | uint32_t | 64 |
| ReduceDataBlock（ReduceType::MAX） | float | float | 64 |
| ReduceDataBlock（ReduceType::MIN） | int16_t | int16_t | 128 |
| ReduceDataBlock（ReduceType::MIN） | uint16_t | uint16_t | 128 |
| ReduceDataBlock（ReduceType::MIN） | half | half | 128 |
| ReduceDataBlock（ReduceType::MIN） | int32_t | int32_t | 64 |
| ReduceDataBlock（ReduceType::MIN） | uint32_t | uint32_t | 64 |
| ReduceDataBlock（ReduceType::MIN） | float | float | 64 |
| PairReduceElem | half | half | 128 |
| PairReduceElem | float | float | 64 |
<!-- end id18 -->

<!-- npu="950,960" id19 -->
**表**  数据填充

| 接口 | 源操作数数据类型 | 目的操作数数据类型 | 理论并行度（elements/cycle） |
| -------- | ---------------- | ---------------- | ---------------- |
| Duplicate | int8_t | int8_t | 256 |
| Duplicate | uint8_t | uint8_t | 256 |
| Duplicate | int16_t | int16_t | 128 |
| Duplicate | uint16_t | uint16_t | 128 |
| Duplicate | half | half | 128 |
| Duplicate | bfloat16_t | bfloat16_t | 128 |
| Duplicate | int32_t | int32_t | 64 |
| Duplicate | uint32_t | uint32_t | 64 |
| Duplicate | float | float | 64 |
<!-- end id19 -->

<!-- npu="950,960" id20 -->
**表**  离散操作

| 接口 | 源操作数数据类型 | 目的操作数数据类型 | 理论并行度（elements/cycle） |
| -------- | ---------------- | ---------------- | ---------------- |
| Gather | b8 | b8 | 64 |
| Gather | b16 | b16 | 32 |
| Gather | b32 | b32 | 16 |
<!-- end id20 -->

<!-- npu="950,960" id21 -->
**表**  数据重排

| 接口 | 源操作数数据类型 | 目的操作数数据类型 | 理论并行度（elements/cycle） |
| -------- | ---------------- | ---------------- | ---------------- |
| Interleave | int8_t | int8_t | 256 |
| Interleave | uint8_t | uint8_t | 256 |
| Interleave | int16_t | int16_t | 128 |
| Interleave | uint16_t | uint16_t | 128 |
| Interleave | half | half | 128 |
| Interleave | bfloat16_t | bfloat16_t | 128 |
| Interleave | int32_t | int32_t | 64 |
| Interleave | uint32_t | uint32_t | 64 |
| Interleave | float | float | 64 |
| DeInterleave | int8_t | int8_t | 256 |
| DeInterleave | uint8_t | uint8_t | 256 |
| DeInterleave | int16_t | int16_t | 128 |
| DeInterleave | uint16_t | uint16_t | 128 |
| DeInterleave | half | half | 128 |
| DeInterleave | bfloat16_t | bfloat16_t | 128 |
| DeInterleave | int32_t | int32_t | 64 |
| DeInterleave | uint32_t | uint32_t | 64 |
| DeInterleave | float | float | 64 |
<!-- end id21 -->

<!-- npu="950" id22 -->
**表**  数据压缩（[NPU架构版本3510](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

| 接口 | 源操作数数据类型 | 目的操作数数据类型 | 理论并行度（elements/cycle） |
| -------- | ---------------- | ---------------- | ---------------- |
| Unsqueeze | MaskReg | int8_t | 64 |
| Unsqueeze | MaskReg | uint8_t | 64 |
| Unsqueeze | MaskReg | int16_t | 32 |
| Unsqueeze | MaskReg | uint16_t | 32 |
| Unsqueeze | MaskReg | int32_t | 16 |
| Unsqueeze | MaskReg | uint32_t | 16 |
| Pack | int16_t | uint8_t | 128 |
| Pack | uint16_t | uint8_t | 128 |
| Pack | int32_t | uint16_t | 64 |
| Pack | uint32_t | uint16_t | 64 |
| UnPack | int8_t | int16_t | 128 |
| UnPack | uint8_t | uint16_t | 128 |
| UnPack | int16_t | int32_t | 64 |
| UnPack | uint16_t | uint32_t | 64 |
<!-- end id22 -->

<!-- npu="960" id23 -->
**表**  数据压缩（[NPU架构版本9201](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

| 接口 | 源操作数数据类型 | 目的操作数数据类型 | 理论并行度（elements/cycle） |
| -------- | ---------------- | ---------------- | ---------------- |
| Unsqueeze | MaskReg | int8_t | 64 |
| Unsqueeze | MaskReg | uint8_t | 64 |
| Unsqueeze | MaskReg | int16_t | 32 |
| Unsqueeze | MaskReg | uint16_t | 32 |
| Unsqueeze | MaskReg | int32_t | 16 |
| Unsqueeze | MaskReg | uint32_t | 16 |
| Pack | int16_t | uint8_t | 128 |
| Pack | uint16_t | uint8_t | 128 |
| Pack | int32_t | uint16_t | 64 |
| Pack | uint32_t | uint16_t | 64 |
| UnPack | int8_t | int16_t | 128 |
| UnPack | uint8_t | uint16_t | 128 |
| UnPack | int16_t | int32_t | 64 |
| UnPack | uint16_t | uint32_t | 64 |
| PackDataBlock | int16_t | uint8_t | 128 |
| PackDataBlock | uint16_t | uint8_t | 128 |
| PackDataBlock | int32_t | uint16_t | 64 |
| PackDataBlock | uint32_t | uint16_t | 64 |
<!-- end id23 -->

<!-- npu="950,960" id24 -->
**表**  直方图计算

| 接口 | 源操作数数据类型 | 目的操作数数据类型 | 理论并行度（elements/cycle） |
| -------- | ---------------- | ---------------- | ---------------- |
| Histograms | uint8_t | uint16_t | 32 |
<!-- end id24 -->

<!-- npu="950" id25 -->
**表**  索引操作（[NPU架构版本3510](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

| 接口 | 源操作数数据类型 | 目的操作数数据类型 | 理论并行度（elements/cycle） |
| -------- | ---------------- | ---------------- | ---------------- |
| Arange | int8_t | int8_t | 128 |
| Arange | int16_t | int16_t | 64 |
| Arange | half | half | 128 |
| Arange | int32_t | int32_t | 32 |
| Arange | float | float | 64 |
<!-- end id25 -->

<!-- npu="960" id26 -->
**表**  索引操作（[NPU架构版本9201](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

| 接口 | 源操作数数据类型 | 目的操作数数据类型 | 理论并行度（elements/cycle） |
| -------- | ---------------- | ---------------- | ---------------- |
| Arange | int8_t | int8_t | 256 |
| Arange | int16_t | int16_t | 128 |
| Arange | half | half | 128 |
| Arange | int32_t | int32_t | 64 |
| Arange | float | float | 64 |
<!-- end id26 -->
