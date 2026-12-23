# RemoteDataCopy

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/data_move/RemoteDataCopy_res.md#id1 -->

## 功能说明

头文件路径为：`"basic_api/kernel_operator_data_copy_intf.h"`。

该接口支持从Unified Buffer到Global Memory的远程数据搬运，可启用RSW（Remote Sync Write）、大包搬运等功能。

### RSW(Remote Sync Write)

在[AlltoAll](../../../adv_api/HCCL_communication/HCCL_Kernel/AlltoAll.md)数据收发过程中，从发送开始到接收侧确认数据收齐的总时延由两部分组成：数据到达接收侧所需的时间和接收侧确认数据收齐所需的额外时间。
发送侧确认发送完成后，需要向接收侧发送通知。启用RSW后，接收侧可以自主判断数据是否收齐，无需等待发送侧的显式通知，从而减少确认时延。

### 大包搬运

该接口支持跨卡大包搬运，最大包长为4KB，实际包长取决于目的地址的对齐情况，详见[约束说明](#约束说明)。本卡内搬运的最大包长为512B。

## 函数原型

- 连续搬运

    ```cpp
    template <typename T>
    __aicore__ inline void RemoteDataCopy(const GlobalTensor<T>& dst, const LocalTensor<T>& src, const uint32_t calCount, const RemoteDataCopyParams& remoteParams)
    ```

- 高维切分搬运

    ```cpp
    template <typename T>
    __aicore__ inline void RemoteDataCopy(const GlobalTensor<T>& dst, const LocalTensor<T>& src, const DataCopyExtParams& dataCopyParams, const RemoteDataCopyParams& remoteParams)
    ```

## 参数说明

**表1** 模板参数说明

| 参数名 | 描述 |
| --- | --- |
| T | 操作数的数据类型。 |

**表2** 参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| dst | 输出 | 目的操作数，类型为[GlobalTensor](../../data_structures/GlobalTensor/GlobalTensor.md)，存储位置为GM。 |
| src | 输入 | 源操作数，类型为[LocalTensor](../../data_structures/LocalTensor/LocalTensor.md)，存储位置为UB。 |
| calCount | 输入 | 连续搬运的元素个数，数据类型为uint32_t。搬运的字节数为`calCount * sizeof(T)`。 |
| dataCopyParams | 输入 | 高维切分搬运参数，详见[DataCopyExtParams结构体参数定义](#data-copy-ext-params)。 |
| remoteParams | 输入 | 远程搬运参数，详见[RemoteDataCopyParams参数说明](#remote-data-copy-params)。 |

**表3** DataCopyExtParams结构体参数定义<a id="data-copy-ext-params"></a>

| 参数名 | 描述 |
| --- | --- |
| blockCount | 连续数据块的个数，数据类型为uint16_t，取值范围为[0, 4095]。 |
| blockLen | 每个数据块的长度，单位为字节，数据类型为uint32_t，取值范围为[0, 2097151]，必须是`sizeof(T)`的整数倍，注意不要超过UB空间大小。 |
| srcStride | 源端相邻两个数据块起始地址之间的距离，单位为DataBlock（32字节），数据类型为int64_t。源操作数的逻辑位置为VECIN或VECOUT。 |
| dstStride | 目的端相邻两个数据块起始地址之间的字节距离，数据类型为int64_t。 |
| rsv | 保留字段。 |

**表4** RemoteDataCopyParams参数说明<a id="remote-data-copy-params"></a>

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| enableRSW | 输入 | 是否启用RSW。取值为true、false，默认为false。 |
| writeSize | 输入 | 指定是否启用4KB大包搬运，枚举类型为WritePacketSize。<ul><li>NORMAL（默认值）：不启用4KB大包搬运。</li><li>SIZE_4K_BYTES：启用4KB大包搬运。</li></ul> |
| remoteBufferPage | 输入 | 启用RSW时，指定单次RSW操作的缓冲区大小。枚举类型为RemoteBufferPage，取值为：<ul><li>SIZE_16K_BYTES</li><li>SIZE_32K_BYTES</li><li>SIZE_64K_BYTES</li><li>SIZE_128K_BYTES</li><li>SIZE_256K_BYTES</li><li>SIZE_512K_BYTES</li><li>SIZE_1024K_BYTES</li><li>SIZE_2048K_BYTES</li></ul>默认为SIZE_16K_BYTES（16KB）。 |
| enableRetry | 输入 | 指定搬运失败时是否启用重传。取值为true、false，默认为false。 |

## 数据类型

<!-- npu="960" id9 -->

Ascend 960DT系列产品支持的操作数数据类型为：bool、int8_t、uint8_t、int16_t、uint16_t、half、bfloat16_t、int32_t、uint32_t、float、complex32、int64_t、uint64_t、double、complex64。

<!-- end id9 -->

## 返回值说明

无返回值。

## 流水类型

PIPE_MTE3

## 约束说明

- 操作数地址对齐要求参考[通用地址对齐约束](../../../general_description_and_constraints.md#通用地址对齐约束)。
- 操作数地址重叠约束请参考[通用地址重叠约束](../../../general_description_and_constraints.md#通用地址重叠约束)。
- 连续搬运时，`calCount * sizeof(T)`不得超过单个数据块的长度上限（2097151字节），且不得超过src和dst各自的可用空间。
- 高维切分搬运时，须满足`srcStride * 32 >= blockLen`。从0开始编号，第i个数据块相对于src和dst起始地址的字节偏移分别为`i * srcStride * 32`和`i * dstStride`。每个数据块的读取范围和写入范围均不得超出对应的UB和GM可用空间。
- 启用RSW时，remoteBufferPage指定的缓冲区大小必须小于目的内存的页面大小。可通过aclrtMalloc配置页面分配策略，建议仅分配大页。
- 启用RSW（`enableRSW = true`）或4KB大包搬运（`writeSize = WritePacketSize::SIZE_4K_BYTES`）时，均不支持重传，须设置`enableRetry = false`。
- 4KB大包搬运仅支持Ascend 960DT系列产品中相同型号的设备之间跨卡写入。
- 启用4KB大包搬运时，4KB为最大包长。硬件根据目的地址的对齐情况，按4KB、2KB、1KB、512B、256B、128B的顺序依次尝试拆包。使用4KB包长时，目的地址须按4KB对齐；使用其他包长时，目的地址也须按相应包长对齐。

## 调用示例

dstGlobal为Global Memory上的目的操作数，srcLocal为Unified Buffer上的源操作数。

- 场景1：连续搬运

    ```cpp
    // 不启用RSW和4KB大包搬运，搬运失败时启用重传。
    AscendC::RemoteDataCopyParams remoteParams{false, AscendC::WritePacketSize::NORMAL,
        AscendC::RemoteBufferPage::SIZE_16K_BYTES, true};
    AscendC::RemoteDataCopy(dstGlobal, srcLocal, 512, remoteParams);
    ```

- 场景2：高维切分搬运

    ```cpp
    // 搬运2个数据块，每块4096字节。源步长为128个DataBlock，目的步长为4096字节。
    AscendC::DataCopyExtParams dataCopyParams{2, 4096, 128, 4096, 0};
    // 启用RSW和4KB大包搬运，单次RSW操作的缓冲区大小为16KB，不启用重传。
    AscendC::RemoteDataCopyParams remoteParams{true, AscendC::WritePacketSize::SIZE_4K_BYTES,
        AscendC::RemoteBufferPage::SIZE_16K_BYTES, false};
    AscendC::RemoteDataCopy(dstGlobal, srcLocal, dataCopyParams, remoteParams);
    ```
