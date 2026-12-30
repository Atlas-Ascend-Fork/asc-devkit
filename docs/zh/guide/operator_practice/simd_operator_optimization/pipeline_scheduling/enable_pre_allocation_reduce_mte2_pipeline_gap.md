# 启用Pre-Allocation减少MTE2流水间隙

【优先级】中

【描述】DoubleBuffer场景下，当访存请求发送量不足时，流水会出现请求间隙，最终导致算子无法打满带宽。为解决该问题，Ascend 960DT系列产品中，支持提前发出与前序指令存在数据依赖的MTE2指令，并由硬件保证数据返回时依然维持原有的依赖关系。该功能可通过为MTE2指令配置Pre-Allocation来实现。具体特性说明见[MTE2支持Pre-Allocation](../../../programming_guide/advanced_programming/mte2_pre_allocation.md)。

【示例】

在DoubleBuffer场景下，将[DataCopy](../../../../api/SIMD-API/basic_api/data_move_guide/GM_UB_data_move.md)的第4个参数enablePreReadIgnoreSync设为true，即可启用Pre-Allocation特性。启用后，MTE2指令可提前发出读请求，待同步关系解除后立即将数据写入目标内存。<br>
以下以简化的Vector运算场景为例，演示MTE2开启Pre-Allocation并跳过MTE3_MTE2同步关系的过程。

```cpp
constexpr uint32_t TILE_LENGTH = 1024;

__aicore__ inline void Process()
{
    LocalTensor<float> bufPing(TPosition::VECCALC, bufPingAddr, TILE_LENGTH);
    LocalTensor<float> bufPong(TPosition::VECCALC, bufPongAddr, TILE_LENGTH);

    SetFlag<HardEvent::MTE3_MTE2>(EVENT_ID0);
    SetFlag<HardEvent::MTE3_MTE2>(EVENT_ID1);
    for (uint32_t i = 0; i < TILE_NUM; i++) {
        int32_t eventID = (i % 2 == 0) ? EVENT_ID0 : EVENT_ID1;
        LocalTensor<float>& buf = (i % 2 == 0) ? bufPing : bufPong;

        WaitFlag<HardEvent::MTE3_MTE2>(eventID);
        // MTE2搬入UB
        // 使能Pre-Allocation：MTE2提前发GM读请求，跳过MTE3_MTE2同步关系
        DataCopy(buf, xGm[i * TILE_LENGTH], TILE_LENGTH, true);

        // 省略计算步骤

        SetFlag<HardEvent::MTE2_MTE3>(eventID);
        WaitFlag<HardEvent::MTE2_MTE3>(eventID);
        // MTE3搬出UB
        DataCopy(yGm[i * TILE_LENGTH], buf, TILE_LENGTH);

        SetFlag<HardEvent::MTE3_MTE2>(eventID);
    }
    WaitFlag<HardEvent::MTE3_MTE2>(EVENT_ID0);
    WaitFlag<HardEvent::MTE3_MTE2>(EVENT_ID1);
}
```

完整的可运行Vector计算样例请参考[add_high_performance](../../../../../../examples/01_simd_cpp_api/05_best_practices/00_vector_compute/add_high_performance/README.md)。

使用该优化手段时，请注意：

- 该特性仅适用于Ascend 960DT系列产品，且仅对MTE2搬运生效。
- 若该搬运指令所读取的数据为前一条指令的输出，则应设置同步依赖关系，并禁用Pre-Allocation功能。
- 该特性适用于存在MTE2前置同步关系的场景（如MTE2等MTE3同步、MTE2等V同步等）；若MTE2不存在前置同步约束，则使能该特性不会带来额外收益。
