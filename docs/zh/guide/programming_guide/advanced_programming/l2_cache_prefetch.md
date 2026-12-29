# Prefetch预取GM数据到L2 Cache

## 概述

MTE2 Prefetch特性仅适用于Ascend 960DT系列产品。

L2 Cache作为GM与片上内存的缓存单元，带宽相比GM的带宽有数倍的提升，因此当数据命中L2 Cache时，数据的搬运耗时会优化数倍。通常情况下，L2 Cache命中率越高，算子的性能越好。对于可预测的GM数据搬运，可以通过提前发起L2 Cache预取指令，将数据加载到L2 Cache中，提高后续GM到Unified Buffer（UB）或者L1 Buffer搬运指令的L2 Cache命中率，降低数据搬运延迟。

## 原理介绍

### L2 Cache介绍

L2 Cache是GM与片上内存之间的缓存单元。当MTE2搬运单元将GM数据搬入UB或L1时，数据访问流程如下图所示。

**图1** MTE2搬运流程

![](../../figures/l2_cache_access.png)

### Prefetch优化原理

计算单元在处理当前数据块时，如果能提前确定下一数据块的输入地址，可通过Prefetch将其预取到L2 Cache，提高后续从GM搬入UB或L1 Buffer时的L2 Cache命中率，降低访存延迟。下图展示了常规搬运未命中L2 Cache时，使用Prefetch降低搬运延迟的原理。

**图2** Prefetch优化原理

![](../../figures/prefetch_introduction.png)

## 注意事项

- 进行Prefetch预取数据时，必需保证预取地址数据范围有效。

- [SetL2CacheHint](../../../api/SIMD-API/basic_api/data_structures/GlobalTensor/SetL2CacheHint.md)设置的cache mode不会影响Prefetch行为，对于某块GM地址，即使通过SetL2CacheHint设置cache mode为CACHE_MODE_DISABLE，仍然可以通过Prefetch将数据主动加载到L2 Cache中。

- 通过[SetL2CacheHint](../../../api/SIMD-API/basic_api/data_structures/GlobalTensor/SetL2CacheHint.md)设置cache mode为CACHE_MODE_PERSISTENT的数据会持续驻留在L2 Cache中，影响Prefetch可用的缓存容量，当缓存容量不足时，会频繁触发Cacheline淘汰，导致性能下降。

- 当L2 Cache容量耗尽，触发缓存淘汰时，预取的L2 Cache淘汰优先级与正常数据搬运时加载的缓存淘汰优先级保持一致。

- L2 Cache为核间共享，不存在多核之间缓存副本之间的不一致行为，但是Prefetch并不能保证预取的数据就是期望的，具体可以参考[缓存一致性](./memory_model/cache_coherence.md)。

- Prefetch不保证后续数据搬运必定命中L2 Cache。其性能收益效果受L2 Cache可用容量、其他任务的竞争、访存模式等因素影响。

- 随机访问、下一地址无法提前确定、计算极短、数据只访问一次或L2 Cache竞争明显的场景，通常不适合使用Prefetch特性。
