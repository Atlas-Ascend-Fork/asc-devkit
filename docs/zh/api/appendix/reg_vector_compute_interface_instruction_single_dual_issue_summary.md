# Reg矢量计算接口指令发射能力汇总

本节汇总介绍了Reg矢量计算接口指令的发射情况。指令单发指1个Cycle内发射一条指令，指令双发指1个Cycle内同时发射两条指令。

<!-- npu="960" id1 -->
仅Ascend 960DT系列产品支持指令三发，即在特定指令组合下，1个Cycle内可同时发射三条指令。
<!-- end id1 -->

<br>**针对寄存器：1个Cycle只能写两个Reg寄存器；针对Unified Buffer（UB）：1个Cycle只能读两个VL（一个VL为256B），或者1个Cycle读一个VL和写一个VL。**

本节内容不包含软仿类接口，仅针对如下型号生效：

<!-- npu="960" id2 -->
Ascend 960DT系列产品
<!-- end id2 -->
<!-- npu="950" id3 -->
Ascend 950PR&950DT系列产品
<!-- end id3 -->

<!-- npu="950" id4 -->
**表**  接口指令双发汇总（[NPU架构版本3510](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）<a id="950-table-dual-issue"></a>

| 接口类型 | 硬件指令名称 | 对应接口名称 |
| --- | --- | --- |
| 寄存器数据类型 | PSET | CreateMask |
| 寄存器数据类型 | PLT | UpdateMask |
| Reg数据搬入 | VLDS/VLD | 连续对齐搬入（LoadAlign）：<br>单搬入模式（除了DIST_DS_B8、DIST_DS_B16分布模式） |
| Reg数据搬入 | VLDAS/VLDA | 连续非对齐搬入初始化（LoadUnalignPre） |
| Reg数据搬入 | VLDUS/VLDU | 连续非对齐搬入（LoadUnalign） |
| Reg数据搬入 | PLDS/PLD | MaskReg搬入（LoadAlign） |
| Reg数据搬入 | VMOV | Move（Reg数据搬入） |
| MaskReg计算 | PMOV | Move（MaskReg计算）|
| MaskReg计算 | PSEL | Select |
| MaskReg计算 | MOVP | MoveMask |
| 基础算术 | VABS | Abs |
| 基础算术 | VEXP | Exp |
| 基础算术 | VSQRT | Sqrt |
| 基础算术 | VLN | Ln |
| 基础算术 | VLN | Log |
| 基础算术 | VNEG | Neg |
| 基础算术 | VRELU | Relu |
| 基础算术 | VPRELU | Prelu |
| 基础算术 | VLRELU | LeakyRelu |
| 基础算术 | VADD/VADDC | Add |
| 基础算术 | VADDCS | AddC |
| 基础算术 | VDIV | Div |
| 基础算术 | VMAX | Max |
| 基础算术 | VMIN | Min |
| 基础算术 | VMUL | Mul |
| 基础算术 | VMULL | Mull |
| 基础算术 | VSUB/VSUBC | Sub |
| 基础算术 | VSUBCS | SubC |
| 基础算术 | VADDS | Adds |
| 基础算术 | VMAXS | Maxs |
| 基础算术 | VMINS | Mins |
| 基础算术 | VMULS | Muls |
| 逻辑计算 | VNOT/PNOT | Not |
| 逻辑计算 | VAND/PAND | And |
| 逻辑计算 | VOR/POR | Or |
| 逻辑计算 | VXOR/PXOR | Xor |
| 逻辑计算 | VSHL | ShiftLeft |
| 逻辑计算 | VSHR | ShiftRight |
| 逻辑计算 | VSHLS | ShiftLefts |
| 逻辑计算 | VSHRS | ShiftRights |
| 复合计算 | VABSDIF | AbsSub |
| 复合计算 | VAXPY | Axpy |
| 复合计算 | VEXPDIF | ExpSub |
| 复合计算 | VMADD | MulDstAdd |
| 复合计算 | VMULA | MulAddDst |
| 复合计算 | VMULSCVT | MulsCast |
| 比较与选择 | VCMP | Compare |
| 比较与选择 | VCMPS | Compares |
| 比较与选择 | VSEL/PSEL | Select |
| 类型转换 | VCVTFI/VCVTFF/VCVTFF2/VCVTIF/VCVTII | Cast |
| 类型转换 | VTRC | Truncate |
| 数据填充 | VBR/VDUPI | （将scalarValue广播到寄存器）Duplicate |
| 索引操作 | VCI | Arange |

**表**  接口指令单发汇总（[NPU架构版本3510](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）<a id="950-table-single-issue"></a>

| 接口类型 | 硬件指令名称 | 对应接口名称 |
| --- | --- | --- |
| Reg数据搬入 | VSLDB | 非连续对齐搬入（LoadAlign） |
| Reg数据搬入 | VLDS/VLD | 连续对齐搬入（LoadAlign）：<br>双搬入模式和单搬入模式的DIST_DS_B8、DIST_DS_B16分布模式 |
| Reg数据搬入 | MOVVP | MaskGenWithRegTensor |
| Reg数据搬入 | VGATHER2 | Gather |
| Reg数据搬入 | VGATHERB | GatherB |
| Reg数据搬出 | VSSTB | 非连续对齐搬出（StoreAlign）|
| Reg数据搬出 | VSTS/VST | 连续对齐搬出（StoreAlign） |
| Reg数据搬出 | VSTUS/VSTU/VSTUR | 连续非对齐搬出（StoreUnalign） |
| Reg数据搬出 | VSTAS/VSTA/VSTAR | 连续非对齐搬出后处理（StoreUnalignPost） |
| Reg数据搬出 | PSTS/PST | MaskReg搬出（StoreAlign） |
| Reg数据搬出 | PSTU | MaskReg非对齐搬出（StoreUnalign） |
| Reg数据搬出 | VSCATTER | Scatter |
| MaskReg计算 | PINTLV | Interleave |
| MaskReg计算 | PDINTLV | DeInterleave |
| MaskReg计算 | PPACK | Pack |
| MaskReg计算 | PUNPACK | UnPack |
| 归约计算 | VCADD | Reduce（ReduceType::SUM） |
| 归约计算 | VCMAX | Reduce（ReduceType::MAX） |
| 归约计算 | VCMIN | Reduce（ReduceType::MIN） |
| 归约计算 | VCGADD | ReduceDataBlock（ReduceType::SUM） |
| 归约计算 | VCGMAX | ReduceDataBlock（ReduceType::MAX） |
| 归约计算 | VCGMIN | ReduceDataBlock（ReduceType::MIN） |
| 归约计算 | VCPADD | PairReduceElem |
| 比较与选择 | VSQZ | Squeeze |
| 数据填充 | VDUP | 将srcReg的最低位元素广播到寄存器（Duplicate） |
| 离散操作 | VSELR | Gather |
| 数据重排 | VINTLV | Interleave |
| 数据重排 | VDINTLV | DeInterleave |
| 数据压缩 | VUSQZ | Unsqueeze |
| 数据压缩 | VPACK | Pack |
| 数据压缩 | VUNPACK | UnPack |
| 直方图计算 | DHISTv2 | Histograms |

<!-- end id4 -->

<!-- npu="960" id5 -->

针对Ascend 960DT系列产品，三发兼容指令需与单发或双发指令按下表所示的方式组合，才能实现三发。

| 场景编号   | 指令组合                                       | 组合说明                                                     |
|--------- | --------------------------------------------- |----------------------------------------------------------- |
| 场景 1 | 1 条单发指令 + 1 条双发指令 + 1 条三发兼容指令 | 三条指令的发射能力分别为单发、双发、三发兼容，组合后可在 1 Cycle 内同时发射。 |
| 场景 2 | 2 条双发指令 + 1 条三发兼容指令                | 两条双发指令可以是同一条指令，也可以是不同的双发指令，再搭配 1 条三发兼容指令，组合后可在 1 Cycle 内同时发射。 |

**表**  接口指令三发兼容汇总（[NPU架构版本9201](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）<a id="960-table-trip-issue"></a>

| 接口类型 | 硬件指令名称 | 对应接口名称 |
| --- | --- | --- |
| 基础算术 | VEXP | Exp |
| 基础算术 | VSQRT | Sqrt |
| 基础算术 | VLN | Ln |
| 基础算术 | VLN | Log |
| 基础算术 | VDIV | Div |
| 归约计算 | VCADDv2 | Reduce（ReduceType::SUM） |
| 归约计算 | VCMAXv2 | Reduce（ReduceType::MAX） |
| 归约计算 | VCMINv2 | Reduce（ReduceType::MIN） |
| 复合计算 | VEXPDIF | ExpSub |
| 离散操作 | VSELR | Gather |
| 离散操作 | VSELRv2 | Gather |
| 数据压缩 | VPACKv2 | PackDataBlock |
| 数据压缩 | VZUNPACK | UnPack |
| 数据压缩 | VUSQZ | Unsqueeze |
| 数据压缩 | VPACK | Pack |
| 数据压缩 | VSUNPACK | UnPack |
| 直方图计算 | CHISTv2 | Histograms |
| 直方图计算 | DHISTv2 | Histograms |
| 数据重排 | VINTLVv2 | Interleave |
| 数据重排 | VDINTLVv2 | DeInterleave |
| 比较与选择 | VSQZ | Squeeze |

**表**  接口指令双发汇总（[NPU架构版本9201](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）<a id="960-table-dual-issue"></a>

| 接口类型 | 硬件指令名称 | 对应接口名称 |
| --- | --- | --- |
| 寄存器数据类型 | PSET | CreateMask |
| 寄存器数据类型 | PLT | UpdateMask |
| Reg数据搬入 | VLDS/VLD | 连续对齐搬入（LoadAlign）：<br>单搬入模式（除了DIST_DS_B8、DIST_DS_B16分布模式） |
| Reg数据搬入 | VLDAS/VLDA | 连续非对齐搬入初始化（LoadUnalignPre） |
| Reg数据搬入 | VLDUS/VLDU | 连续非对齐搬入（LoadUnAlign） |
| Reg数据搬入 | PLDS/PLD | MaskReg搬入（LoadAlign） |
| Reg数据搬入 | VMOV | Move（Reg数据搬入） |
| MaskReg计算 | PMOV | Move（MaskReg计算）|
| MaskReg计算 | PSEL | Select |
| MaskReg计算 | MOVP | MoveMask |
| 基础算术 | VABS | Abs |
| 基础算术 | VNEG | Neg |
| 基础算术 | VRELU | Relu |
| 基础算术 | VPRELU | Prelu |
| 基础算术 | VLRELU | LeakyRelu |
| 基础算术 | VADD/VADDC | Add |
| 基础算术 | VADDCS | AddC |
| 基础算术 | VMAX | Max |
| 基础算术 | VMIN | Min |
| 基础算术 | VMUL | Mul |
| 基础算术 | VMULL | Mull |
| 基础算术 | VSUB/VSUBC | Sub |
| 基础算术 | VSUBCS | SubC |
| 基础算术 | VADDS | Adds |
| 基础算术 | VMAXS | Maxs |
| 基础算术 | VMINS | Mins |
| 基础算术 | VMULS | Muls |
| 归约计算 | VCGADDv2 | ReduceDataBlock（ReduceType::SUM） |
| 归约计算 | VCGMAXv2 | ReduceDataBlock（ReduceType::MAX） |
| 归约计算 | VCGMINv2 | ReduceDataBlock（ReduceType::MIN） |
| 归约计算 | VCPADDv2 | PairReduceElem |
| 逻辑计算 | VNOT/PNOT | Not |
| 逻辑计算 | VAND/PAND | And |
| 逻辑计算 | VOR/POR | Or |
| 逻辑计算 | VXOR/PXOR | Xor |
| 逻辑计算 | VSHL | ShiftLeft |
| 逻辑计算 | VSHR | ShiftRight |
| 逻辑计算 | VSHLS/VSHLI | ShiftLefts |
| 逻辑计算 | VSHRS/VSHRI | ShiftRights |
| 复合计算 | VABSDIF | AbsSub |
| 复合计算 | VAXPY | Axpy |
| 复合计算 | VMADD | MulDstAdd |
| 复合计算 | VMULA | MulAddDst |
| 复合计算 | VFMA | MulAddDst |
| 复合计算 | VMULSCVT | MulsCast |
| 复合计算 | VFMS | FusedMulSubDst |
| 复合计算 | VFNMA | FusedNegMulAddDst |
| 复合计算 | VFNMS | FusedNegMulSubDst |
| 复合计算 | VMSUB | MulDstSub |
| 复合计算 | VNMADD | NegMulDstAdd |
| 复合计算 | VNMSUB | NegMulDstSub |
| 比较与选择 | VCMP | Compare |
| 比较与选择 | VCMPS | Compares |
| 比较与选择 | VSEL/PSEL | Select |
| 类型转换 | VCVTFI/VCVTFF/VCVTFF2/VCVTIF/VCVTII | Cast |
| 类型转换 | VCVTFF2 | ReciprocalCast |
| 类型转换 | VTRC | Truncate |
| 数据填充 | VBR/VDUPI/VDUPS | Duplicate |
| 索引操作 | VCI | Arange |

**表**  接口指令单发汇总（[NPU架构版本9201](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）<a id="960-table-single-issue"></a>

| 接口类型 | 硬件指令名称 | 对应接口名称 |
| --- | --- | --- |
| Reg数据搬入 | VSLDB | 非连续对齐搬入（LoadAlign） |
| Reg数据搬入 | VLDS/VLD | 连续对齐搬入（LoadAlign）：<br>双搬入模式和单搬入模式的DIST_DS_B8、DIST_DS_B16分布模式 |
| Reg数据搬入 | MOVVP | MaskGenWithRegTensor |
| Reg数据搬入 | VGATHER2 | Gather |
| Reg数据搬入 | VGATHERB | GatherB |
| Reg数据搬出 | VSSTB | 非连续对齐搬出（StoreAlign）|
| Reg数据搬出 | VSTS/VST | 连续对齐搬出（StoreAlign） |
| Reg数据搬出 | VSTUS/VSTU/VSTUR | 连续非对齐搬出（StoreUnalign） |
| Reg数据搬出 | VSTAS/VSTA/VSTAR | 连续非对齐搬出后处理（StoreUnalignPost） |
| Reg数据搬出 | PSTS/PST | MaskReg搬出（StoreAlign） |
| Reg数据搬出 | PSTU | MaskReg非对齐搬出（StoreUnalign） |
| Reg数据搬出 | VSCATTER | Scatter |
| MaskReg计算 | PPACK | Pack |
| MaskReg计算 | PUNPACK | UnPack |
| MaskReg计算 | PINTLVv2 | MaskInterleave |
| MaskReg计算 | PDINTLVv2 | MaskDeInterleave |
| 数据填充 | VDUP | Duplicate |
| 数据填充 | VDUPM | Duplicate |

<!-- end id5 -->
