# 3510到9201架构变更

[NPU架构版本9201](../../programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)的架构如下图所示，总体来看，9201架构有以下改动：

- AI Core核配比从AIC:AIV = 1:2变更为1:1（MIX场景默认1:1，[MIX 1:2](./3510_to_9201_guide/aic_aiv_ratio_migration.md)仅支持兼容模式）。
- AIV的Unified Buffer（UB）容量从256KB提升到384KB，[UB Bank排布](../../operator_practice/simd_operator_optimization/memory_access/avoid_ub_bank_conflict/avoid_bank_conflict_npu_arch_9201.md)相对3510架构发生变化。
- L2 Cache容量增大，从128MB提升到160MB。

**图1**  9201架构图
![](../../figures/npu_9201_hw_arch.png "硬件架构")

具体来说，9201架构的主要变更如下各表所示，表中链接以基础API为例。除此之外，9201架构还扩展了支持的数据类型，具体可参考[数据类型介绍](../../../api/SIMD-API/basic_api/data_structures/builtin_data_types.md)。

- 核配比与数据搬运

    **表1** 核配比与数据搬运变更

    | 9201变更 | 产生的影响 | 迁移指导 |
    |----------|------------|----------|
    | MIX场景的AIC:AIV配比由1:2变为1:1。 | 每个AI Core对应一个AIV。原AIV0/AIV1分工、按两个AIV切分数据、工作区寻址和核索引换算需要调整或以兼容模式运行。 | [核索引与任务切分](./3510_to_9201_guide/basic_api_migration.md#block相关接口变化) |
    | UB到L1、L1到UB的数据通路需要适配1:1配比。 | 原由两个AIV分别完成的搬运、偏移和缓冲区轮转需要重新计算。这些数据通路并非整体删除。 | [UB与L1搬运](./3510_to_9201_guide/basic_api_migration.md#datacopy需考虑核配比变化) |
    | 9201原生1:1模式下，L0C到UB不支持dualDst功能。 | 不能继续将一份Cube输出按原方式分发到两个AIV的UB；需要重新安排输出和Vector处理任务。保留原有分发方式时，需启用[mix(1,2)算子兼容模式](./3510_to_9201_guide/aic_aiv_ratio_migration.md)。 | [L0C到UB搬运](./3510_to_9201_guide/basic_api_migration.md#fixpipe不再支持dualdst功能) |

- 计算单元

    **表2** 计算单元与指令变更

    | 9201变更 | 产生的影响 | 迁移指导 |
    |----------|------------|----------|
    | 删除原Scalar Store原子配置对应的硬件能力。 | SetStoreAtomicConfig/GetStoreAtomicConfig接口在9201上无实际功能，不能再依赖设置状态使后续普通Scalar Store成为原子操作。 | [Scalar原子操作](./3510_to_9201_guide/basic_api_migration.md#setstoreatomicconfiggetstoreatomicconfig接口无效) |
    | 移位量改为无符号类型。 | 移位量仅支持unsigned类型，b8标量移位需要防止溢出。 | [移位](./3510_to_9201_guide/basic_api_migration.md#移位类仅支持unsigned类型) |
    | half的EXP硬件指令实现变化。 | 输入为half时，计算结果出现误差的点位较3510增多；使用half Exp的相关激活函数也需要精度回归。 | [Exp精度](./3510_to_9201_guide/basic_api_migration.md#exp指令实现变化) |
    | 取整类指令在结果为0时的符号位处理变化 | 按IEEE 754标准取整结果应为-0时（如Truncate、Ceil处理位于(-1, 0)区间的数据），3510上返回+0，9201上返回-0；依赖+0的比较、按位判断或除法结果可能不同。 | [取整类接口负零结果](./3510_to_9201_guide/basic_api_migration.md#truncate等取整接口截断到负零时的结果变化) |

    > [!NOTE]说明
    > 移位的软仿开销取决于实际使用的重载、数据类型、编译器优化和寄存器数量。不能将源码调用次数直接换算为性能损失，也不能把“软仿兼容”解释为“性能不变”。

- 存储单元

    **表3** 存储单元变更

    | 9201变更 | 产生的影响 | 迁移指导 |
    |----------|------------|----------|
    | UB物理容量由256KB变为384KB。 | 需要重新计算Tiling、缓冲区大小、循环次数、尾块和间接寻址范围。物理容量不能直接等同于算子可用容量。 | [UB容量与Tiling](./3510_to_9201_guide/basic_api_migration.md#ub容量与tiling变化) |

- 同步

    **表4**  同步变更

    | 9201变更 | 产生的影响 | 迁移指导 |
    |----------|------------|----------|
    | 核配比变化，mode=1/2/4场景下不存在两个AIV之间的核同步。 | 依赖双AIV同步的核间同步逻辑需按核配比1:1重写。 | [同步变化](./3510_to_9201_guide/basic_api_migration.md#crosscoresetflagcrosscorewaitflag变化)|
