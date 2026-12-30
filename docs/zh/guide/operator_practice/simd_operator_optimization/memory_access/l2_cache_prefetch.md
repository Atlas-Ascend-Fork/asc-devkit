# L2 Cache预取

【优先级】高

>[!NOTE]说明
>
> 该性能优化指导适用于如下产品型号：
> <!-- npu="960" id1 -->
> - Ascend 960DT系列产品
> <!-- end id1 -->

【描述】L2 Cache作为GM与片上内存的缓存单元，带宽相比GM的带宽有数倍的提升，因此当数据命中L2 Cache时，数据的搬运耗时会优化数倍。通常情况下，L2 Cache命中率越高，算子的性能越好。对于可预测的GM数据搬运，可以通过提前发起L2 Cache预取指令，将数据加载到L2 Cache中，提高后续GM到Unified Buffer（UB）搬运指令的L2 Cache命中率，降低数据搬运延迟。具体的特性说明参考[L2 Cache预取](../../../programming_guide/advanced_programming/l2_cache_prefetch.md)。计算单元在处理当前数据时，如果可以提前确定后续GM数据搬运的地址，可通过[Prefetch](../../../../api/SIMD-API/basic_api/cache_control/Prefetch.md)将GM数据提前搬运至L2 Cache中。使得后续的搬入尽可能从L2 Cache直接获得数据，降低访存延迟。

【示例】

以在Vector Core上进行Add运算并将计算结果搬出到GM为例，数据输入按照数据块切分，当前数据块完成GM到UB搬入后，在Vector计算时并行预取下一数据块的输入。

```text
时间点    MTE2流水                    V流水                       MTE3流水
======    ========================    ========================    ========================
T0        MTE2.STORE_UB
          // 将GM数据搬入UB

T1                                    WAIT MTE2
                                      // 等待MTE2写UB完成

T2        PREFETCH 数据块 i+1           V.LOAD_UB
          // 预取下一数据块至L2 Cache    V.STORE_UB
                                      // 读取UB输入并写入UB结果

T3                                                                WAIT V
                                                                  // 等待Vector写UB完成

T4                                                                MTE3.LOAD_UB
                                                                  MTE3.STORE_GM
                                                                  // 读取UB结果并搬出到GM

T5        MTE2.STORE_UB
          // 将GM数据搬入UB(命中L2 Cache)

T6                                    WAIT MTE2
                                      // 等待MTE2写UB完成

T7        PREFETCH 数据块 i+2           V.LOAD_UB
          // 预取下一数据块至L2 Cache    V.STORE_UB
                                      // 读取UB输入并写入UB结果

T8                                                                WAIT V
                                                                  // 等待Vector写UB完成

T9                                                                MTE3.LOAD_UB
                                                                  MTE3.STORE_GM
                                                                  // 读取UB结果并搬出到GM
```

Ascend C提供Prefetch相关的基础API和C API，调用方式参考对应的API手册。下面提供Prefetch基础API实现的代码片段，通过`PrefetchNextTile`函数在计算当前数据块时预取下一块需要搬运的GM数据到L2 Cache中，优化Add计算中数据搬运。

```cpp
__aicore__ inline void PrefetchNextTile(
    AscendC::GlobalTensor<float>& input, uint32_t offset, uint32_t length)
{
    // PrefetchParams is expressed in bytes for the accessed contiguous extent.
    constexpr uint32_t kSegmentCount = 1;
    constexpr int64_t kStrideBytes = 0;
    AscendC::GlobalTensor<float> nextTile = input[offset];
    AscendC::PrefetchParams params(kSegmentCount, length * sizeof(float), kStrideBytes);
    AscendC::Prefetch(nextTile, params);
}

__global__ __vector__ void add_with_prefetch(
    __gm__ uint8_t* x, __gm__ uint8_t* y, __gm__ uint8_t* z)
{
    AscendC::InitSocState();
    AscendC::GlobalTensor<float> xGm;
    AscendC::GlobalTensor<float> yGm;
    AscendC::GlobalTensor<float> zGm;
    xGm.SetGlobalBuffer(reinterpret_cast<__gm__ float*>(x), kDataCount);
    yGm.SetGlobalBuffer(reinterpret_cast<__gm__ float*>(y), kDataCount);
    zGm.SetGlobalBuffer(reinterpret_cast<__gm__ float*>(z), kDataCount);

    AscendC::LocalTensor<float> xLocal(AscendC::TPosition::VECCALC, kXAddr, kTileLength);
    AscendC::LocalTensor<float> yLocal(AscendC::TPosition::VECCALC, kYAddr, kTileLength);
    AscendC::LocalTensor<float> zLocal(AscendC::TPosition::VECCALC, kZAddr, kTileLength);

    for (uint32_t tile = 0; tile < kTileCount; ++tile) {
        uint32_t offset = tile * kTileLength;
        if (tile != 0) {
            AscendC::WaitFlag<AscendC::HardEvent::V_MTE2>(EVENT_ID0);
        }
        AscendC::DataCopy(xLocal, xGm[offset], kTileLength);
        AscendC::DataCopy(yLocal, yGm[offset], kTileLength);
        AscendC::SetFlag<AscendC::HardEvent::MTE2_V>(EVENT_ID0);
        AscendC::WaitFlag<AscendC::HardEvent::MTE2_V>(EVENT_ID0);
        if (tile != 0) {
            AscendC::WaitFlag<AscendC::HardEvent::MTE3_V>(EVENT_ID0);
        }
        if (tile + 1 < kTileCount) {
            uint32_t nextOffset = offset + kTileLength;
            // Issue the request before Add so it can progress while V computes this tile.
            PrefetchNextTile(xGm, nextOffset, kTileLength);
            PrefetchNextTile(yGm, nextOffset, kTileLength);
        }
        AscendC::Add(zLocal, xLocal, yLocal, kTileLength);
        if (tile != (kTileCount - 1)) {
            AscendC::SetFlag<AscendC::HardEvent::V_MTE2>(EVENT_ID0);
        }
        AscendC::SetFlag<AscendC::HardEvent::V_MTE3>(EVENT_ID0);
        AscendC::WaitFlag<AscendC::HardEvent::V_MTE3>(EVENT_ID0);
        AscendC::DataCopy(zGm[offset], zLocal, kTileLength);
        if (tile != (kTileCount - 1)) {
            AscendC::SetFlag<AscendC::HardEvent::MTE3_V>(EVENT_ID0);
        }
    }
}
```

【约束说明】

- Prefetch适用于连续、规则且可预测的分块访问。例如，下一数据块的地址可在当前数据块计算前确定，并且当前数据块具有足够的计算时间来与预取重叠。

- Prefetch不保证后续数据搬运必定命中L2 Cache。其效果受L2 Cache可用容量、其他任务的竞争、实际访存模式和当前数据块的计算时长影响。

- 随机访问、下一地址无法提前确定、计算极短、数据只访问一次或L2 Cache竞争明显的场景，通常不适合使用Prefetch。

【性能对比】

在相同输入和运行条件下（数据块大小、数据类型、地址对齐和其他实现一致），分别执行未使用预取和使用预取的实现。比较端到端耗时以及L2 Cache命中率等相关性能指标。

>[!NOTE]说明
>可以通过执行如下命令行，通过msOpProf工具获取上述示例的性能数据并进行对比。
> msopprof --launch-count=2 --output=./prof ./execute_add_op
