# 高阶API迁移指导

本文介绍从3510架构到9201架构的高阶API迁移。

**表1** 兼容性问题索引

| 接口 | 受影响场景 | 兼容方案 |
|------|------------|----------|
| Matmul | 使用SplitMMatmulPolicy或SplitNMatmulPolicy，并依赖1:2配比 | 按1:1重新设计切分与协作，重新生成Tiling |
| Silu、Swish、Gelu、FasterGelu | 实际使用half Exp计算路径 | 高精度场景开启激活函数高精度模式 |

## Matmul切分策略

SplitMMatmulPolicy、SplitNMatmulPolicy依赖的Cube与Vector协作方式需要适配1:1。仅把执行配置中的两个AIV改成一个，不能保证能够完整输出。

**兼容方案**：

1. 按一个AIV重新确定M/N轴切分、Cube结果分发、Vector处理量和工作区布局。
2. 重新计算L0C到UB输出、UB/L1缓冲区、每轮同步及Tiling。
3. 验证M/N/K尾块、多轮迭代、累加、Bias及实际启用的后处理分支，检查漏算、重复计算和输出顺序。

对于未使用上述策略的Matmul调用，不应仅凭接口名判定不兼容；仍需根据实际使用的数据类型和目标产品支持情况完成重新编译与验证。

## 激活函数精度（仅高精度场景需要做迁移适配）

在9201架构中，Exp接口对half类型的计算结果出现1 ULP误差的点位较3510增多，该误差可能传导至Silu、Swish、Gelu和FasterGelu等高阶API。因此，这些高阶API也需要做兼容性适配。

**兼容方案**：

- 与基础API的Exp接口一致，受Exp影响的激活函数新增了高精度模式。在该模式下，会先将half数据类型的输入转化为float数据类型再进行计算，但会影响一定的性能。高精度场景需开启激活函数的高精度模式。
- Exp的迁移示例见[EXP指令实现变化](./basic_api_migration.md#exp指令实现变化)。

**迁移示例**：以Silu为例。`srcLocal`和`dstLocal`均为LocalTensor类型，分别表示输入和输出；`count`为要计算的元素个数。

迁移前（3510）：

```cpp
AscendC::Silu<half, false,>(dstLocal, srcLocal, count);
```

迁移后（9201）：

```cpp
// 保持isReuseSource为false，将第三个模板参数highPrecision设为true
AscendC::Silu<half, false, true>(dstLocal, srcLocal, count);
```
