---
okftype: reference.api
description: "多卡环境下将数据从Unified Buffer按burst搬运到本机或远程Global Memory，支持8位、16位、32位数据类型的强类型重载，可开启Remote Sync Write远程同步写、4KB大包拆分与错误重传能力，支持L2 Cache策略与两级循环搬运配置，仅Ascend 960DT系列产品支持。"
tag:
  - roles: [data_movement]
  - operations: [copy]
  - traits: [atomic, high_dimensional]
dependencies:
  - path: docs/zh/api/SIMD-API/adv_api/HCCL_communication/HCCL_Kernel/AlltoAll.md
    kind: related
    condition: "RSW特性在AlltoAll数据收发场景中的应用背景"
  - path: docs/zh/api/SIMD-API/c_api/defs/enum/asc_rsw_buffset_size.md
    kind: related
    condition: "rsw_buffset_size 参数的枚举取值说明"
  - path: docs/zh/api/SIMD-API/c_api/defs/enum/asc_store_l2_cache_mode.md
    kind: related
    condition: "l2_cache_mode 参数的枚举取值说明，以正文函数原型与头文件声明的asc_store_l2_cache_mode为准"
  - path: docs/zh/api/SIMD-API/c_api/general_description_and_constraints.md
    kind: related
    condition: "通用地址重叠约束"
  - path: docs/zh/api/SIMD-API/general_description_and_constraints.md
    kind: related
    condition: "通用地址对齐约束"
  - path: docs/zh/api/SIMD-API/c_api/sync/intra_core_sync/asc_sync_notify.md
    kind: constrained_by
    condition: "多条本指令目的地址存在重叠时需插入同步保证串行化"
  - path: docs/zh/api/SIMD-API/c_api/sync/intra_core_sync/asc_sync_wait.md
    kind: constrained_by
    condition: "多条本指令目的地址存在重叠时需插入同步保证串行化"
  - path: docs/zh/api/SIMD-API/c_api/vector_datamove/asc_set_ub2gm_loop1_stride.md
    kind: configures
    condition: "循环搬运时配置内层循环相邻数据块的源与目的间隔"
  - path: docs/zh/api/SIMD-API/c_api/vector_datamove/asc_set_ub2gm_loop2_stride.md
    kind: configures
    condition: "循环搬运时配置外层循环相邻数据块的源与目的间隔"
  - path: docs/zh/api/SIMD-API/c_api/vector_datamove/asc_set_ub2gm_loop_size.md
    kind: configures
    condition: "循环搬运时需先经该接口设置内层与外层循环次数，与本接口配合使用"
version: ">=9.3.0"
version_changes: []
---
# asc_remote_copy_ub2gm_align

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/vector_datamove/asc_remote_copy_ub2gm_align_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/vector_datamove/vector_datamove.h"`。

多卡环境下，将数据从Unified Buffer（UB）搬运到本机或远程Global Memory（GM），支持8位、16位、32位数据类型搬运。

循环搬运时，需要通过接口[asc_set_ub2gm_loop_size](asc_set_ub2gm_loop_size.md)、[asc_set_ub2gm_loop1_stride](asc_set_ub2gm_loop1_stride.md)和[asc_set_ub2gm_loop2_stride](asc_set_ub2gm_loop2_stride.md)设置循环模式，和该接口配合使用。

该接口支持Remote Sync Write、大包搬运及重传等特殊搬运能力。

- RSW（Remote Sync Write）

    在[AlltoAll](../../adv_api/HCCL_communication/HCCL_Kernel/AlltoAll.md)数据收发过程中，接收侧通常需要确认自身已完整收到全部数据后，才能启动后续操作。该确认时刻可视为由两部分构成：一部分是数据实际到达接收端的物理时延（记为$T_{arrive}$），另一部分是接收侧从数据收齐到获知这一状态所需的额外时延（记为$T_{know}$）。\
    传统做法中，$T_{know}$主要来自发送侧在确认数据发送完毕后向接收侧发送通知所耗费的时间，包括发送侧内部的完成确认开销以及通知消息的传输时延。接收侧只有在收到该通知后，才能判定数据已完整到达。\
    Remote Sync Write特性的设计目标，正是消除$T_{know}$成分，使接收侧无需依赖发送侧显式通知即可自主判断数据收齐状态。这样一来，接收侧可以更早地触发后续计算或通信操作，有效缩短整体处理时延。

- 大包搬运
    - 对于跨卡数据发送，数据拆包的最大包长扩展至4KB。
    - 在Ascend 960DT上，支持的拆包大小包括4KB、2KB、1KB、512B、256B及128B。此前版本仅支持最大512B的拆包。
    - 对于本卡内部的数据传输，最大拆包尺寸仍保持为512B。

- 重传

    重传是跨统一总线访问全局内存（GM）时的错误重试功能。

    - 开启重传功能，允许硬件在传输失败时自动重试，提升容错率，适用于读/写等幂等操作。
    - 关闭重传功能，确保指令在逻辑上精确交付且仅执行一次，防止重复触发。

## 函数原型

```cpp
__aicore__ inline void asc_remote_copy_ub2gm_align(__gm__ <dtype>* dst,
                                                   __ubuf__ <dtype>* src,
                                                   uint32_t burst_count,
                                                   uint32_t burst_len,
                                                   bool enable_rsw_ctrl,
                                                   bool enable_rsw_packet_ctrl,
                                                   asc_rsw_buffset_size rsw_buffset_size,
                                                   asc_store_l2_cache_mode l2_cache_mode,
                                                   uint64_t dst_stride,
                                                   uint32_t src_stride,
                                                   bool enable_retry)
```

## 参数说明

| 参数名 | 输入/输出 | 描述 |
| :--- | :--- | :--- |
| dst | 输出 | 目的操作数在GM的起始地址。数据类型须与`src`一致。 |
| src | 输入 | 源操作数在UB的起始地址。 |
| burst_count | 输入 | 待搬运的连续传输数据块个数。取值范围：[1, 4095]。 |
| burst_len | 输入 | 待搬运的每个连续传输数据块的长度，单位为字节。取值范围：[1, 2097151]。 |
| enable_rsw_ctrl | 输入 | 是否开启Remote Sync Write功能。开启后在向接收端写入数据的同时，自动累加传输字节数，用于多任务传输的进度统计。取值说明如下：<br>&bull; true：开启远程同步写。每次写入成功后，硬件会自动在目的地特定地址触发一次原子加，累加值为本次写入的数据大小。<br>&bull; false：关闭远程同步写。执行常规的内存写入操作。<br>注意：由于硬件限制，开启此功能时不能同时支持重试和原子操作，否则会触发系统异常。 |
| enable_rsw_packet_ctrl | 输入 | 是否开启大包搬运功能，允许硬件将大块数据拆分成小分片独立传输以优化写入流程。取值说明如下：<br>&bull; true：开启大数据包拆分功能。硬件会将本次写入视为4KB大数据包，并根据地址依次按照2KB、1KB、512B、256B、128B的顺序拆分成更小的块进行传输和远程写入。此功能仅限内层循环写入操作支持，且大数据包中所有数据必须有效且总大小不小于256字节。<br>&bull; false：关闭大数据包拆分功能。 |
| rsw_buffset_size | 输入 | [asc_rsw_buffset_size](../defs/enum/asc_rsw_buffset_size.md)类型的枚举值，表示单次远程同步写操作所写入的缓冲区集合大小。 |
| l2_cache_mode | 输入 | [asc_store_l2_cache_mode](../defs/enum/asc_store_l2_cache_mode.md)类型的枚举值，配置数据在L2 Cache中的管理策略。 |
| dst_stride | 输入 | 输出数据中两个相邻的burst所对应的连续数据块头与头之间的距离，单位为字节。 |
| src_stride | 输入 | 输入数据中两个相邻的burst所对应的连续数据块头与头之间的距离，单位为字节。 |
| enable_retry | 输入 | 是否开启重试功能。`false`表示关闭重试。`true`表示开启重试。 |

## 数据类型

`dtype`取值为：`int8_t`、`uint8_t`、`hifloat8_t`、`fp8_e8m0_t`、`fp8_e6m2_t`、`fp8_e5m2_t`、`fp8_e4m3fn_t`、`int16_t`、`uint16_t`、`half`、`bfloat16_t`、`int32_t`、`uint32_t`、`float`。

## 返回值说明

无

## 流水类型

PIPE_MTE3

## 约束说明

- 操作数地址对齐要求参考[通用地址对齐约束](../../general_description_and_constraints.md#alignment_requirements)。
- 操作数地址重叠约束请参考[通用地址重叠约束](../general_description_and_constraints.md#通用地址重叠约束)。
- src_stride应该大于等于burst_len的长度。
- 参数rsw_buffset_size用于设定单次RSW操作的缓冲区大小，该值应小于目的内存的页面大小。目的内存的页面分配策略可通过aclrtMalloc接口进行配置，建议采用仅分配大页的策略，以确保rsw_buffset_size所设置的缓冲区大小始终小于目的内存页面大小。
- `enable_rsw_packet_ctrl`参数启用4KB大包传输功能时，该设置仅表示最大支持包长为4KB，实际拆包大小并非固定，而是依据目的地址的对齐情况，按4KB、2KB、1KB、512B、256B、128B的优先级顺序依次尝试。若期望采用4KB包长进行拆分，需确保目的地址满足4KB对齐；其他包长的拆分同样要求对应尺寸的地址对齐。
- 启用Remote Sync Write功能（即设置enable_rsw_ctrl为true）后，不支持同时启用重传功能（即设置enable_retry为true），否则可能会触发系统异常。
- 启用4KB大包传输功能（即配置enable_rsw_packet_ctrl为true）后，不支持同时启用重传功能（即设置enable_retry为true），否则可能会触发系统异常。
- 如果多条`asc_remote_copy_ub2gm_align`指令的目的地址存在重叠，需要插入同步指令（[asc_sync_notify](../sync/intra_core_sync/asc_sync_notify.md)和[asc_sync_wait](../sync/intra_core_sync/asc_sync_wait.md)），保证这些指令串行执行，防止出现异常数据。

## 调用示例

```cpp
// dst为调用方提供的__gm__ int8_t*，src为指向已准备好数据的__ubuf__ int8_t*。
// 源和目的地址须满足对齐要求，缓冲区须覆盖两级循环访问的范围。
uint32_t loop1_size = 2;
uint32_t loop2_size = 2;
uint64_t loop1_src_stride = 96;
uint64_t loop1_dst_stride = 128;
uint64_t loop2_src_stride = 192;
uint64_t loop2_dst_stride = 288;
asc_set_ub2gm_loop_size(loop1_size, loop2_size);
asc_set_ub2gm_loop1_stride(loop1_src_stride, loop1_dst_stride);
asc_set_ub2gm_loop2_stride(loop2_src_stride, loop2_dst_stride);
asc_remote_copy_ub2gm_align(dst, src, 1, 48 * sizeof(int8_t), false, false,
    asc_rsw_buffset_size::SIZE_16K_BYTES, asc_store_l2_cache_mode::NORMAL_FIRST_VICTIM, 64, 64, false);
asc_set_ub2gm_loop_size(1, 1);
```
