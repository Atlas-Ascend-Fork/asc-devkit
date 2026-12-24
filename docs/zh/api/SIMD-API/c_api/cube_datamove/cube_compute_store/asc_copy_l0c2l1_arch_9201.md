---
okftype: reference.api
description: "在Ascend 960DT系列产品上把L0C Buffer矩阵结果搬入L1 Buffer，使用asc_unit_flag_mode/asc_quant_mode/asc_relu_pre_mode强类型枚举组合随路量化、随路ReLU、Nz2ND/Nz2DN格式转换与通道拆分/合并，仅在AIC执行。"
tag:
  - roles: [data_movement]
  - operations: [copy]
  - traits: [quantization, rounding_mode]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/cube_compute/mmad_compute_key_features/UnitFlag.md
    kind: constrained_by
    condition: "unit_flag_mode需与MMAD类指令的UnitFlag设置配合"
  - path: docs/zh/api/SIMD-API/c_api/cube_datamove/cube_store_aux_config/asc_set_l0c_copy_channel_para.md
    kind: requires
    condition: "Nz2DN或通道变换前配置源矩阵步长/地址偏移"
  - path: docs/zh/api/SIMD-API/c_api/cube_datamove/cube_store_aux_config/asc_set_l0c_copy_nz_para.md
    kind: requires
    condition: "Nz2ND或Nz2DN格式转换前配置格式转换参数"
  - path: docs/zh/api/SIMD-API/c_api/cube_datamove/cube_store_aux_config/asc_set_l0c_copy_prequant.md
    kind: requires
    condition: "随路scalar量化时设置量化参数"
  - path: docs/zh/api/SIMD-API/c_api/cube_datamove/cube_store_aux_config/asc_set_l0c_copy_config.md
    kind: requires
    condition: "Vector量化或Vector ReLU前配置Fixpipe Buffer参数区起始地址索引"
  - path: docs/zh/api/SIMD-API/c_api/cube_datamove/cube_store_aux_config/asc_set_l0c_copy_relu_alpha.md
    kind: requires
    condition: "使用Scalar ReLU时配置标量激活系数"
  - path: docs/zh/api/SIMD-API/c_api/cube_datamove/cube_store_aux_config/asc_set_l0c_copy_lrelu_alpha.md
    kind: requires
    condition: "使用随路Scalar Leaky ReLU时配置负半轴系数"
  - path: docs/zh/api/SIMD-API/c_api/cube_datamove/cube_store_key_features/NZ2ND.md
    kind: related
  - path: docs/zh/api/SIMD-API/c_api/cube_datamove/cube_store_key_features/NZ2DN.md
    kind: related
version: ">=9.3.0"
---
# asc_copy_l0c2l1（NPU架构版本9201）

## 产品支持情况

<!-- npu="960" id1 -->
- Ascend 960DT系列产品：支持
<!-- end id1 -->
<!-- npu="950" id2 -->
- Ascend 950PR&950DT系列产品：不支持
<!-- end id2 -->
<!-- npu="A3" id3 -->
- Atlas A3系列产品：不支持
<!-- end id3 -->
<!-- npu="910b" id4 -->
- Atlas A2系列产品：不支持
<!-- end id4 -->
<!-- npu="310b" id5 -->
- Atlas 200I/500 A2推理产品：不支持
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas推理系列产品AI Core：不支持
<!-- end id6 -->
<!-- npu="310p" id7 -->
- Atlas推理系列产品Vector Core：不支持
<!-- end id7 -->
<!-- npu="910" id8 -->
- Atlas训练系列产品：不支持
<!-- end id8 -->

## 功能说明

头文件路径为：`"c_api/cube_datamove/cube_datamove.h"`。

该接口用于将矩阵计算的结果从L0C Buffer搬运至L1 Buffer中，并且在搬运过程中支持与其它接口组合使用，配置多种随路能力，包括随路量化、随路ReLU、随路格式转换（Nz2ND/Nz2DN）以及随路通道拆分/通道合并等。（目前针对量化模式的支持尚不完全，具体支持情况请以[函数原型](#函数原型)中包含的接口为准。）

本接口仅在AIC上执行有效。

## 函数原型

```cpp
__aicore__ inline void asc_copy_l0c2l1(
    __cbuf__ half* dst, __cc__ float* src, uint16_t n_size,
    uint16_t m_size, uint32_t dst_stride, uint16_t src_stride,
    asc_unit_flag_mode unit_flag_mode, asc_quant_mode quant_pre_mode, asc_relu_pre_mode relu_pre_mode,
    bool enable_channel_split, bool enable_nz2nd, bool enable_nz2dn,
    bool enable_clip_relu_pre);

__aicore__ inline void asc_copy_l0c2l1(
    __cbuf__ half* dst, __cc__ float* src, uint16_t n_size,
    uint16_t m_size, uint32_t dst_stride, uint16_t src_stride,
    asc_quant_pre_round_mode quant_pre_rnd, asc_unit_flag_mode unit_flag_mode, asc_quant_mode quant_pre_mode,
    asc_relu_pre_mode relu_pre_mode, bool enable_channel_split, bool enable_nz2nd,
    bool enable_nz2dn, bool enable_clip_relu_pre);

__aicore__ inline void asc_copy_l0c2l1(
    __cbuf__ bfloat16_t* dst, __cc__ float* src, uint16_t n_size,
    uint16_t m_size, uint32_t dst_stride, uint16_t src_stride,
    asc_unit_flag_mode unit_flag_mode, asc_quant_mode quant_pre_mode, asc_relu_pre_mode relu_pre_mode,
    bool enable_channel_split, bool enable_nz2nd, bool enable_nz2dn,
    bool enable_clip_relu_pre);

__aicore__ inline void asc_copy_l0c2l1(
    __cbuf__ bfloat16_t* dst, __cc__ float* src, uint16_t n_size,
    uint16_t m_size, uint32_t dst_stride, uint16_t src_stride,
    asc_quant_pre_round_mode quant_pre_rnd, asc_unit_flag_mode unit_flag_mode, asc_quant_mode quant_pre_mode,
    asc_relu_pre_mode relu_pre_mode, bool enable_channel_split, bool enable_nz2nd,
    bool enable_nz2dn, bool enable_clip_relu_pre);

__aicore__ inline void asc_copy_l0c2l1(
    __cbuf__ int8_t* dst, __cc__ float* src, uint16_t n_size,
    uint16_t m_size, uint32_t dst_stride, uint16_t src_stride,
    asc_unit_flag_mode unit_flag_mode, asc_quant_mode quant_pre_mode, asc_relu_pre_mode relu_pre_mode,
    bool enable_channel_split, bool enable_nz2nd, bool enable_nz2dn,
    bool enable_clip_relu_pre);

__aicore__ inline void asc_copy_l0c2l1(
    __cbuf__ uint8_t* dst, __cc__ float* src, uint16_t n_size,
    uint16_t m_size, uint32_t dst_stride, uint16_t src_stride,
    asc_unit_flag_mode unit_flag_mode, asc_quant_mode quant_pre_mode, asc_relu_pre_mode relu_pre_mode,
    bool enable_channel_split, bool enable_nz2nd, bool enable_nz2dn,
    bool enable_clip_relu_pre);

__aicore__ inline void asc_copy_l0c2l1(
    __cbuf__ float* dst, __cc__ float* src, uint16_t n_size,
    uint16_t m_size, uint32_t dst_stride, uint16_t src_stride,
    asc_unit_flag_mode unit_flag_mode, asc_quant_mode quant_pre_mode, asc_relu_pre_mode relu_pre_mode,
    bool enable_channel_split, bool enable_nz2nd, bool enable_nz2dn,
    bool enable_clip_relu_pre);

__aicore__ inline void asc_copy_l0c2l1(
    __cbuf__ half* dst, __cc__ int32_t* src, uint16_t n_size,
    uint16_t m_size, uint32_t dst_stride, uint16_t src_stride,
    asc_unit_flag_mode unit_flag_mode, asc_quant_mode quant_pre_mode, asc_relu_pre_mode relu_pre_mode,
    bool enable_channel_split, bool enable_nz2nd, bool enable_nz2dn,
    bool enable_clip_relu_pre);

__aicore__ inline void asc_copy_l0c2l1(
    __cbuf__ bfloat16_t* dst, __cc__ int32_t* src, uint16_t n_size,
    uint16_t m_size, uint32_t dst_stride, uint16_t src_stride,
    asc_unit_flag_mode unit_flag_mode, asc_quant_mode quant_pre_mode, asc_relu_pre_mode relu_pre_mode,
    bool enable_channel_split, bool enable_nz2nd, bool enable_nz2dn,
    bool enable_clip_relu_pre);

__aicore__ inline void asc_copy_l0c2l1(
    __cbuf__ int8_t* dst, __cc__ int32_t* src, uint16_t n_size,
    uint16_t m_size, uint32_t dst_stride, uint16_t src_stride,
    asc_unit_flag_mode unit_flag_mode, asc_quant_mode quant_pre_mode, asc_relu_pre_mode relu_pre_mode,
    bool enable_channel_split, bool enable_nz2nd, bool enable_nz2dn,
    bool enable_clip_relu_pre);

__aicore__ inline void asc_copy_l0c2l1(
    __cbuf__ uint8_t* dst, __cc__ int32_t* src, uint16_t n_size,
    uint16_t m_size, uint32_t dst_stride, uint16_t src_stride,
    asc_unit_flag_mode unit_flag_mode, asc_quant_mode quant_pre_mode, asc_relu_pre_mode relu_pre_mode,
    bool enable_channel_split, bool enable_nz2nd, bool enable_nz2dn,
    bool enable_clip_relu_pre);

__aicore__ inline void asc_copy_l0c2l1(
    __cbuf__ int32_t* dst, __cc__ int32_t* src, uint16_t n_size,
    uint16_t m_size, uint32_t dst_stride, uint16_t src_stride,
    asc_unit_flag_mode unit_flag_mode, asc_quant_mode quant_pre_mode, asc_relu_pre_mode relu_pre_mode,
    bool enable_channel_split, bool enable_nz2nd, bool enable_nz2dn,
    bool enable_clip_relu_pre);

__aicore__ inline void asc_copy_l0c2l1(
    __cbuf__ hifloat8_t* dst, __cc__ float* src, uint16_t n_size,
    uint16_t m_size, uint32_t dst_stride, uint16_t src_stride,
    asc_unit_flag_mode unit_flag_mode, asc_quant_mode quant_pre_mode, asc_relu_pre_mode relu_pre_mode,
    bool enable_channel_split, bool enable_nz2nd, bool enable_nz2dn,
    bool enable_clip_relu_pre);

__aicore__ inline void asc_copy_l0c2l1(
    __cbuf__ fp8_e4m3fn_t* dst, __cc__ float* src, uint16_t n_size,
    uint16_t m_size, uint32_t dst_stride, uint16_t src_stride,
    asc_unit_flag_mode unit_flag_mode, asc_quant_mode quant_pre_mode, asc_relu_pre_mode relu_pre_mode,
    bool enable_channel_split, bool enable_nz2nd, bool enable_nz2dn,
    bool enable_clip_relu_pre);

__aicore__ inline void asc_copy_l0c2l1(
    __cbuf__ int4b_t* dst, __cc__ float* src, uint16_t n_size,
    uint16_t m_size, uint32_t dst_stride, uint16_t src_stride,
    asc_unit_flag_mode unit_flag_mode, asc_quant_mode quant_pre_mode, asc_relu_pre_mode relu_pre_mode,
    bool enable_channel_split, bool enable_nz2nd, bool enable_nz2dn,
    bool enable_clip_relu_pre);

__aicore__ inline void asc_copy_l0c2l1(
    __cbuf__ int4b_t* dst, __cc__ int32_t* src, uint16_t n_size,
    uint16_t m_size, uint32_t dst_stride, uint16_t src_stride,
    asc_unit_flag_mode unit_flag_mode, asc_quant_mode quant_pre_mode, asc_relu_pre_mode relu_pre_mode,
    bool enable_channel_split, bool enable_nz2nd, bool enable_nz2dn,
    bool enable_clip_relu_pre);
```

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
|:-----------------|:------|:-----------------------------------|
| dst | 输出 | 目的操作数的起始地址。数据格式为NZ、ND或DN格式，地址需要满足32字节对齐。 |
| src | 输入 | 源操作数的起始地址。数据格式为NZ格式，地址需要满足64字节对齐。 |
| n_size | 输入 | 源Nz矩阵在N方向上的大小，取值范围：[1, 4095]。<br>对于Nz输出场景：<br>&nbsp;&nbsp;&bull; 若`enable_channel_split`设置为`true`开启Channel Split功能，`n_size`必须为8的倍数。<br>&nbsp;&nbsp;&bull; 若不开启Channel Split功能，`n_size`必须为16的倍数。<br>对于ND输出场景：<br>&nbsp;&nbsp;&bull; $n\_size\times\operatorname{sizeof}(dst\_dtype)$必须为32的倍数；若`dst_dtype`设置为`int4b_t`，`n_size`必须为64的倍数。<br> |
| m_size | 输入 | 源Nz矩阵在M方向上的大小。<br>&nbsp;&nbsp;&bull; 不开启Nz2ND功能，取值范围：[1, 65535]；<br>&nbsp;&nbsp;&bull; 开启Nz2ND功能，取值范围：[1, 8192]。<br>&nbsp;&nbsp;&bull;对于DN输出场景：$m\_size\times\operatorname{sizeof}(dst\_dtype)$必须为32的倍数；若`dst_dtype`设置为`int4b_t`，`m_size`必须为64的倍数。<br> |
| dst_stride | 输入 | &nbsp;&nbsp;&bull; 若均未开启Nz2ND和Nz2DN功能，dst_stride表示目的Nz矩阵中相邻Z排布的起始地址偏移，取值不为0，单位：element。<br>&nbsp;&nbsp;&bull; 若开启Nz2ND/Nz2DN功能，dst_stride表示目的ND/DN矩阵每一行中的元素个数，取值不为0，单位为元素。对于不同`dst_dtype`的对齐约束如下：`int4b_t`输出需为64的倍数，8位输出需为32的倍数，16位输出需为16的倍数，32位输出需为8的倍数。<br> |
| src_stride | 输入 | 源Nz矩阵中相邻Z排布的起始地址偏移，取值范围：[0, 65535]，单位为64字节，即$16\times\operatorname{sizeof}(src\_dtype)$。 |
| quant_pre_rnd | 输入 | 量化预处理阶段的舍入模式控制，仅`float`搬出为`half`或`bfloat16_t`的指定重载支持。仅对`QF322F16_PRE`、`VQF322F16_PRE`、`QF322BF16_PRE`、`VQF322BF16_PRE`、`F322F16`、`F322BF16`量化模式起作用。<br>&nbsp;&nbsp;&bull; `asc_quant_pre_round_mode::RN`：采用就近舍入到偶数（CAST_RINT）；<br>&nbsp;&nbsp;&bull; `asc_quant_pre_round_mode::RO`：采用舍入到奇数（CAST_ODD），舍入行为与`quant_pre_mode`确定的量化模式相关。 |
| unit_flag_mode | 输入 | unit_flag是mmad类指令和矩阵搬出类指令细粒度的并行功能，开启该功能后，硬件每计算完一个分形，计算结果就会被搬出。类型为`asc_unit_flag_mode`，取值如下：<br>&nbsp;&nbsp;&bull; DISABLE(0)：不开启unit_flag；<br>&nbsp;&nbsp;&bull; ENABLE_KEEP(2)：开启unit_flag，硬件执行完指令之后，不复位单元标记位；<br>&nbsp;&nbsp;&bull; ENABLE_UPDATE(3)：开启unit_flag，硬件执行完指令之后，复位单元标记位。<br>开启该功能时，须将mmad类指令和矩阵搬出类指令的unit_flag值设置为ENABLE_KEEP或ENABLE_UPDATE。 |
| quant_pre_mode | 输入 | 预处理阶段量化模式，取值见[表2](#quant_pre_mode_values)。使用Vector量化模式前，先将量化参数搬入Fixpipe Buffer，再通过[asc_set_l0c_copy_config](../cube_store_aux_config/asc_set_l0c_copy_config.md)配置`quant_pre_addr`。 |
| relu_pre_mode | 输入 | 预处理阶段ReLU模式控制，类型为`asc_relu_pre_mode`，取值如下：<br>&nbsp;&nbsp;&bull; NONE(0)：不开启ReLU；<br>&nbsp;&nbsp;&bull; NORMAL(1)：开启Normal ReLU；<br>&nbsp;&nbsp;&bull; SCALAR(2)：开启Scalar ReLU，使用[asc_set_l0c_copy_relu_alpha](../cube_store_aux_config/asc_set_l0c_copy_relu_alpha.md)配置标量激活系数；使用随路Scalar Leaky ReLU时，通过[asc_set_l0c_copy_lrelu_alpha](../cube_store_aux_config/asc_set_l0c_copy_lrelu_alpha.md)配置负半轴系数。<br>&nbsp;&nbsp;&bull; VECTOR(3)：开启Vector ReLU，先将激活参数搬入Fixpipe Buffer，再通过[asc_set_l0c_copy_config](../cube_store_aux_config/asc_set_l0c_copy_config.md)配置`relu_pre_addr`。 |
| enable_channel_split | 输入 | 是否开启通道拆分的功能。仅在src和dst都为float时才能开启Channel Split，且不能同时开启Channel Split和NZ2ND功能。<br>&nbsp;&nbsp;&bull; false：不开启；<br>&nbsp;&nbsp;&bull; true：开启。 |
| enable_nz2nd | 输入 | 是否开启NZ2ND功能。<br>&nbsp;&nbsp;&bull; false：不开启；<br>&nbsp;&nbsp;&bull; true：开启。 |
| enable_nz2dn | 输入 | 是否开启NZ2DN功能。<br>&nbsp;&nbsp;&bull; false：不开启；<br>&nbsp;&nbsp;&bull; true：开启。 |
| enable_clip_relu_pre | 输入 | 是否开启Clip ReLU（标量模式），需搭配`relu_pre_mode`与量化功能一起使用。<br>&nbsp;&nbsp;&bull; false：不开启；<br>&nbsp;&bull; true：开启。 |

**表2** quant_pre_mode取值说明 <a id="quant_pre_mode_values"></a>

| 枚举值 | 量化类型 | 量化模式 | 说明 |
|-------|---------|---------|------|
| NoQuant | - | - | 不开启量化功能。 |
| DEQF16 | int32_t -\> half | scalar量化 | - |
| VDEQF16 | int32_t -\> half | tensor量化 | - |
| REQ4 | int32_t -\> int4b_t | scalar量化 | - |
| VREQ4 | int32_t -\> int4b_t | tensor量化 | - |
| REQ8 | int32_t -\> int8_t/uint8_t | scalar量化 | - |
| VREQ8 | int32_t -\> int8_t/uint8_t | tensor量化 | - |
| QS322BF16_PRE | int32_t -\> bfloat16_t | scalar量化 | - |
| VQS322BF16_PRE | int32_t -\> bfloat16_t | tensor量化 | - |
| QF322F16_PRE | float -\> half | scalar量化 | - |
| VQF322F16_PRE | float -\> half | tensor量化 | - |
| QF322BF16_PRE | float -\> bfloat16_t | scalar量化 | - |
| VQF322BF16_PRE | float -\> bfloat16_t | tensor量化 | - |
| F322F16 | float -\> half | cast（CAST_RINT模式） | - |
| F322BF16 | float -\> bfloat16_t | cast（CAST_RINT模式） | - |
| QF322S4_PRE | float -\> int4b_t | scalar量化 | - |
| VQF322S4_PRE | float -\> int4b_t | tensor量化 | - |
| QF322B8_PRE | float -\> int8_t/uint8_t | scalar量化 | - |
| VQF322B8_PRE | float -\> int8_t/uint8_t | tensor量化 | - |
| QF322FP8_PRE | float -\> fp8_e4m3fn_t | scalar量化 | - |
| VQF322FP8_PRE | float -\> fp8_e4m3fn_t | tensor量化 | - |
| QF322HIF8_PRE | float -\> hifloat8_t（Half to Away Round） | scalar量化 | - |
| VQF322HIF8_PRE | float -\> hifloat8_t（Half to Away Round） | tensor量化 | - |
| QF322HIF8_PRE_HYBRID | float -\> hifloat8_t（Hybrid Round） | scalar量化 | - |
| VQF322HIF8_PRE_HYBRID | float -\> hifloat8_t（Hybrid Round） | tensor量化 | - |
| QF322F32_PRE | float -\> float | scalar量化 | 精度可达双千分之一，无法达到双万分之一。 |
| VQF322F32_PRE | float -\> float | tensor量化 | 精度可达双千分之一，无法达到双万分之一。 |

## 返回值说明

无

## 流水类型

PIPE_FIX

## 约束说明

### 通用约束

- 本接口仅在AIC上生效，非AIC调用直接返回。
- `dst`起始地址需32字节对齐（L1 Buffer对齐要求），否则会导致搬运异常。
- `src`起始地址需64字节对齐（L0C Buffer对齐要求，`src`为`int32_t`或`float`时），否则会导致搬运异常。
- 如果本指令与其他指令存在目的地址重叠，需要插入同步指令（[asc_sync_notify](../../sync/intra_core_sync/asc_sync_notify.md)和[asc_sync_wait](../../sync/intra_core_sync/asc_sync_wait.md)），保证多个指令串行化，防止出现异常数据。
- L0C Buffer容量上限：L0C Buffer总容量256KB，`src`偏移加搬运大小不可越界，否则触发异常。
- L1 Buffer容量上限：L1 Buffer总容量512KB，`dst`偏移加搬运大小不可越界，否则触发异常。

### 随路转换约束

- `n_size`、`m_size`、`dst_stride`需根据dtype与功能模式确定对齐约束，详见参数说明，不满足对齐约束会导致搬运结果不符合预期。
- src与dst dtype组合需与`quant_pre_mode`量化模式匹配，否则会导致搬运结果不符合预期。
- `enable_channel_split`仅在输出dtype为`float`且输出为Nz格式时可设为true。
- 量化与激活模式中使用的量化系数不可为INF/NAN和非规格化数，否则会导致量化激活结果错误。
- 开启Nz2DN转换时，需通过[asc_set_l0c_copy_channel_para](../cube_store_aux_config/asc_set_l0c_copy_channel_para.md)预先配置源矩阵步长，且源矩阵步长不可为0，否则会导致搬运异常。
- 开启Nz2DN转换时，仅当通过[asc_set_l0c_copy_channel_para](../cube_store_aux_config/asc_set_l0c_copy_channel_para.md)配置源矩阵步长为1时，可同时开启UnitFlag功能。
- 开启Vector量化或Vector ReLU前，分别配置Fixpipe Buffer中量化参数区或激活参数区的起始地址索引。参数准备与组合方式见[随路量化与随路ReLU场景组合](../cube_store_key_features/accompanying_quantization_and_relu_scenario_combination.md)。
- `enable_clip_relu_pre`仅在Clip ReLU场景下设为`true`，并同时选择Normal ReLU（`relu_pre_mode`为`asc_relu_pre_mode::NORMAL`）和受支持的量化模式。

## 调用示例

将代码保存为`examples.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[`__NPU_ARCH__`](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

本示例以两级MMAD级联流水的方式展示本接口：第一级用`half`类型A矩阵（M×K=128×32）与`int8`类型B1矩阵（N1×K=32×32）相乘得到`float`类型结果C1（M×N1=128×32），调用本接口将C1从L0C Buffer搬至L1 Buffer，并开启随路量化（`F322F16`，float量化为half），以half型NZ格式写入L1；随后将该结果经`asc_copy_l12l0a`回搬至L0A，作为第二级MMAD的A矩阵，与`int8`类型B2矩阵（N2×N1=128×32）相乘，最终经`asc_copy_l0c2gm`输出，与Host侧Golden结果比较，验证随路量化与级联搬运的正确性。

<!-- npu="960" id9 -->
以Ascend 960DT系列产品（对应NPU架构为`dav-9201`）为例，编译运行命令如下：

```bash
bisheng examples.asc -o main --npu-arch=dav-9201 && ./main
```
<!-- end id9 -->

```cpp
#include <stdint.h>
#include <cstdio>
#include <stdlib.h>
#include "acl/acl.h"
#include "c_api/asc_simd.h"

constexpr uint32_t M = 128;  // A的行数（m方向）
constexpr uint32_t K = 32;   // mmad#1的k维：half c0=16 -> 2个分形，int8 c0=32 -> 1个
constexpr uint32_t N1 = 32;  // mmad#1的n维 == mmad#2的k维（16对齐）
constexpr uint32_t N2 = 128; // mmad#2的n维
constexpr uint32_t ELEMENTS = M * N2; // 输出元素总数

constexpr uint32_t CUBE_BLOCK = 16; // Cube矩阵分形边长
constexpr uint32_t C0_BYTES = 32;   // NZ布局C0块大小（字节）
// l0c2l1 NZ输出的dst_stride，单位为输出(half)元素数：一个n块列 = M*16 个half
constexpr uint32_t L0C2L1_NZ_DST_STRIDE = M * C0_BYTES / sizeof(uint16_t);

// 输入元素均为-1、0或1，两级结果的绝对值分别不超过K和K*N1。
static_assert(K * N1 <= 2048, "Results must be exactly representable in half");

__global__ __cube__ void CopyL0c2l1Kernel(
    __gm__ half *a, __gm__ int8_t *b1, __gm__ int8_t *b2, __gm__ half *output)
{
    asc_init();
    __cbuf__ half a_l1[M * K]; /* A, NZ */
    __cbuf__ int8_t b1_l1[N1 * K]; /* B1^T [N1,K], NZ */
    __cbuf__ int8_t b2_l1[N2 * N1]; /* B2^T [N2,N1], NZ */
    __cbuf__ half c1_l1[M * N1]; /* asc_copy_l0c2l1目的地址(NZ格式) */
    __ca__ half a_l0[M * K];
    __cb__ int8_t b1_l0[K * N1];
    __ca__ half a2_l0[M * N1]; /* C1作为第二次mmad的A矩阵 */
    __cb__ int8_t b2_l0[N1 * N2];
    __cc__ float c_l0[M * N2];
    if ASC_IS_AIC {
        asc_set_gm2l1_nz_para(1, 1, M, 0);
        asc_copy_gm2l1_nd2nz(
            a_l1, a, K * sizeof(half), asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, M, K, 0, false);
        asc_set_gm2l1_nz_para(1, 1, N1, 0);
        asc_copy_gm2l1_nd2nz(b1_l1, b1, K, asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, N1, K, 0, false);
        asc_set_gm2l1_nz_para(1, 1, N2, 0);
        asc_copy_gm2l1_nd2nz(b2_l1, b2, N1, asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, N2, N1, 0, false);
        asc_sync_notify(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
        asc_sync_wait(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
        asc_copy_l12l0a(a_l0, a_l1, 0, 0, M / CUBE_BLOCK, K / CUBE_BLOCK, M / CUBE_BLOCK, M / CUBE_BLOCK);
        asc_copy_l12l0b(b1_l0, b1_l1, 0, 0, N1 / CUBE_BLOCK, K / 32, N1 / CUBE_BLOCK, N1 / CUBE_BLOCK);
        asc_copy_l12l0b(b2_l0, b2_l1, 0, 0, N2 / CUBE_BLOCK, N1 / 32, N2 / CUBE_BLOCK, N2 / CUBE_BLOCK);
        asc_sync_notify(PIPE_MTE1, PIPE_M, EVENT_ID0);
        asc_sync_wait(PIPE_MTE1, PIPE_M, EVENT_ID0);
        asc_mmad(c_l0, a_l0, b1_l0, M, K, N1, asc_unit_flag_mode::DISABLE, true, false, true);
        asc_sync_notify(PIPE_M, PIPE_FIX, EVENT_ID0);
        asc_sync_wait(PIPE_M, PIPE_FIX, EVENT_ID0);
        asc_copy_l0c2l1(c1_l1, c_l0, N1, M, L0C2L1_NZ_DST_STRIDE, M, asc_unit_flag_mode::DISABLE,
            asc_quant_mode::F322F16, asc_relu_pre_mode::NONE, false, false, false, false);
        asc_sync_notify(PIPE_FIX, PIPE_MTE1, EVENT_ID0);
        asc_sync_wait(PIPE_FIX, PIPE_MTE1, EVENT_ID0);
        asc_copy_l12l0a(a2_l0, c1_l1, 0, 0, M / CUBE_BLOCK, N1 / CUBE_BLOCK, M / CUBE_BLOCK, M / CUBE_BLOCK);
        asc_sync_notify(PIPE_MTE1, PIPE_M, EVENT_ID0);
        asc_sync_wait(PIPE_MTE1, PIPE_M, EVENT_ID0);
        asc_sync_pipe(PIPE_FIX);
        asc_mmad(c_l0, a2_l0, b2_l0, M, N1, N2, asc_unit_flag_mode::DISABLE, true, false, true);
        asc_sync_notify(PIPE_M, PIPE_FIX, EVENT_ID0);
        asc_sync_wait(PIPE_M, PIPE_FIX, EVENT_ID0);
        asc_set_l0c_copy_nz_para(1, 0, 0);
        asc_copy_l0c2gm(output, c_l0, N2, M, N2, M, asc_store_l2_cache_mode::NORMAL_FIRST_VICTIM,
            asc_unit_flag_mode::DISABLE, asc_quant_mode::F322F16, asc_relu_pre_mode::NONE, false, true, false,
            false);
    }
    asc_sync_pipe(PIPE_ALL);
}

static uint16_t ToHalfBits(int32_t v)
{
    uint16_t sign;
    uint32_t m, e, mant;
    if (v == 0) {
        return 0x0000;
    }
    sign = (v < 0) ? 0x8000u : 0x0000u;
    m = (v < 0) ? (uint32_t)(-v) : (uint32_t)v;
    e = 0;
    while ((m >> e) > 1u) {
        ++e;
    }
    mant = ((m << 10) >> e) & 0x03ffu;
    return (uint16_t)(sign | (uint16_t)(((e + 15u) << 10) | (uint16_t)mant));
}

static bool CheckAcl(aclError status, const char* operation)
{
    if (status != ACL_SUCCESS) {
        std::fprintf(stderr, "%s failed with ACL error %d\n", operation, static_cast<int>(status));
        return false;
    }
    return true;
}

static bool AllocateDevice(void** address, size_t bytes, const char* operation)
{
    void* buffer = nullptr;
    if (!CheckAcl(aclrtMalloc(&buffer, bytes, ACL_MEM_MALLOC_HUGE_FIRST), operation)) {
        return false;
    }
    *address = buffer;
    return true;
}

int main(void)
{
    bool passed = false;
    uint32_t i, r, n, k, matchCnt = 0;
    int32_t acc;
    half *ad = NULL, *od = NULL;
    int8_t *b1d = NULL, *b2d = NULL;
    uint16_t *aBits = (uint16_t *)malloc(M * K * sizeof(uint16_t));
    int8_t *aInt = (int8_t *)malloc(M * K);
    int8_t *b1 = (int8_t *)malloc(N1 * K);
    int8_t *b2 = (int8_t *)malloc(N2 * N1);
    int32_t *c1 = (int32_t *)malloc(M * N1 * sizeof(int32_t));
    uint16_t *golden = (uint16_t *)malloc(ELEMENTS * sizeof(uint16_t));
    uint16_t *output = (uint16_t *)malloc(ELEMENTS * sizeof(uint16_t));
    if (aBits == NULL || aInt == NULL || b1 == NULL || b2 == NULL || c1 == NULL || golden == NULL ||
        output == NULL) {
        std::fprintf(stderr, "Host memory allocation failed\n");
        goto host_free;
    }

    for (r = 0; r < M; ++r) {
        for (k = 0; k < K; ++k) {
            int32_t v = (int32_t)((r + 2 * k) % 3) - 1;
            aInt[r * K + k] = (int8_t)v;
            aBits[r * K + k] = ToHalfBits(v);
        }
    }
    for (n = 0; n < N1; ++n) {
        for (k = 0; k < K; ++k) {
            b1[n * K + k] = (int8_t)((int32_t)((3 * n + k) % 3) - 1);
        }
    }
    for (n = 0; n < N2; ++n) {
        for (k = 0; k < N1; ++k) {
            b2[n * N1 + k] = (int8_t)((int32_t)((5 * n + 7 * k) % 3) - 1);
        }
    }

    // half输入是精确可表示的小整数，Host可以按整数计算两级参考结果。
    for (r = 0; r < M; ++r) {
        for (n = 0; n < N1; ++n) {
            acc = 0;
            for (k = 0; k < K; ++k) {
                acc += aInt[r * K + k] * b1[n * K + k];
            }
            c1[r * N1 + n] = acc;
        }
    }
    for (r = 0; r < M; ++r) {
        for (n = 0; n < N2; ++n) {
            acc = 0;
            for (k = 0; k < N1; ++k) {
                acc += c1[r * N1 + k] * b2[n * N1 + k];
            }
            golden[r * N2 + n] = ToHalfBits(acc);
        }
    }

    if (!CheckAcl(aclInit(nullptr), "aclInit")) {
        goto host_free;
    }
    if (!CheckAcl(aclrtSetDevice(0), "aclrtSetDevice")) {
        CheckAcl(aclFinalize(), "aclFinalize");
        goto host_free;
    }

    // 只有全部分配和输入拷贝均成功时才启动Kernel。
    if (AllocateDevice(reinterpret_cast<void**>(&ad), M * K * sizeof(uint16_t), "aclrtMalloc(a)") &&
        AllocateDevice(reinterpret_cast<void**>(&b1d), N1 * K, "aclrtMalloc(b1)") &&
        AllocateDevice(reinterpret_cast<void**>(&b2d), N2 * N1, "aclrtMalloc(b2)") &&
        AllocateDevice(reinterpret_cast<void**>(&od), ELEMENTS * sizeof(uint16_t), "aclrtMalloc(output)") &&
        CheckAcl(aclrtMemcpy(ad, M * K * sizeof(uint16_t), aBits, M * K * sizeof(uint16_t), ACL_MEMCPY_HOST_TO_DEVICE),
            "aclrtMemcpy(a, H2D)") &&
        CheckAcl(aclrtMemcpy(b1d, N1 * K, b1, N1 * K, ACL_MEMCPY_HOST_TO_DEVICE), "aclrtMemcpy(b1, H2D)") &&
        CheckAcl(aclrtMemcpy(b2d, N2 * N1, b2, N2 * N1, ACL_MEMCPY_HOST_TO_DEVICE), "aclrtMemcpy(b2, H2D)")) {
        CopyL0c2l1Kernel<<<1, 0>>>(ad, b1d, b2d, od);
        // 同步和结果回拷成功后才读取Host输出缓冲区。
        if (CheckAcl(aclrtSynchronizeDevice(), "aclrtSynchronizeDevice") &&
            CheckAcl(aclrtMemcpy(output, ELEMENTS * sizeof(uint16_t), od, ELEMENTS * sizeof(uint16_t),
                ACL_MEMCPY_DEVICE_TO_HOST), "aclrtMemcpy(output, D2H)")) {
            for (i = 0; i < ELEMENTS; ++i) {
                if (output[i] == golden[i]) {
                    ++matchCnt;
                }
            }
            passed = matchCnt == ELEMENTS;
            std::printf("M=%u K=%u N1=%u N2=%u asc_copy_l0c2l1=%s\n", M, K, N1, N2, passed ? "PASS" : "FAIL");
        }
    }

    if (od != nullptr) {
        passed = CheckAcl(aclrtFree(od), "aclrtFree(output)") && passed;
    }
    if (b2d != nullptr) {
        passed = CheckAcl(aclrtFree(b2d), "aclrtFree(b2)") && passed;
    }
    if (b1d != nullptr) {
        passed = CheckAcl(aclrtFree(b1d), "aclrtFree(b1)") && passed;
    }
    if (ad != nullptr) {
        passed = CheckAcl(aclrtFree(ad), "aclrtFree(a)") && passed;
    }
    passed = CheckAcl(aclrtResetDevice(0), "aclrtResetDevice") && passed;
    passed = CheckAcl(aclFinalize(), "aclFinalize") && passed;
host_free:
    free(aBits);
    free(aInt);
    free(b1);
    free(b2);
    free(c1);
    free(golden);
    free(output);
    return passed ? 0 : 1;
}
```
