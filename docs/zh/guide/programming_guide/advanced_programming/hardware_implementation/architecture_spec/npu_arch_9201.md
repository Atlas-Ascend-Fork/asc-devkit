# NPU架构版本9201

本节介绍\_\_NPU\_ARCH\_\_版本号为[9201](../../../language_extension/simd_builtin_keywords.md#npu-arch)的硬件架构和其功能说明。

## 硬件架构图

如图1所示，本架构中AI Core分为AIC和AIV两个独立的核，分别用于矩阵计算和向量计算。AIC核与AIV核配比为1：1。每个核都有自己的Scalar单元，能独立加载自己的代码段。

**图1**  9201硬件架构图<br>
![](../../../../figures/npu_9201_hw_arch.png)

该架构的关键特点有：

- AI Core内AIC核与AIV核配比修改为1：1。
- 移除SSBuffer硬件单元。

## 计算单元

**Cube计算单元和Vector计算单元分离部署**

本架构中，Cube计算单元和Vector计算单元分别部署在AIC核和AIV核上，每个核都有自己的Scalar单元，能独立加载自己的代码段。

**Vector计算单元**

- Vector计算单元支持U8、U16、U32、S8、S16、S32、BF16、FP16、FP32数据类型。
- Vector计算单元每拍可处理256字节的数据。
- Vector计算单元处理的数据来源来自于Register。
- 在本架构版本中，高维切分接口中的传入的掩码值会被转化为MaskReg传入Vector计算单元。

    **图2**  本架构版本高维切分<br>
    ![](../../../../figures/npu_arch_9201_high_dim_split.png "本架构版本高维切分")

**Cube计算单元**

- Cube计算单元支持FP32/FP16/BF16/HiF8/FP8\_E4M3/FP8\_E5M2/U8/S8/HiF4。一拍完成一个float16数据类型的16x16与16x16大小的矩阵乘；如果是int8\_t数据类型，则一拍完成16\*32与32\*16大小的矩阵乘。
- Cube计算单元可以访问的存储单元有L0A Buffer、L0B Buffer、L0C Buffer，其中L0A Buffer存储左矩阵，L0B Buffer存储右矩阵，L0C Buffer存储矩阵乘的结果和中间结果。

**Scalar单元**

- Scalar单元支持U16/S16/U32/S32/U64/S64/FP64数据类型。
- 在Regbase架构中，Aux Scalar计算单元单独处理SIMD\_VF函数内的Scalar计算，Scalar计算单元处理SIMD\_VF函数外的Scalar计算。

## 存储单元

**获取存储单元的内存空间大小**

开发者可以通过[平台信息获取](../../../../../api/Utils-API/platform_info/platform_info.md)接口查询各存储单元的内存空间大小。

**各存储单元的参数规格**

| 存储单元名称 | 存储空间大小 | 对齐要求 | Kernel侧常量名称及大小（单位：字节） |
| --- | --- | --- | --- |
| Global Memory | - | 1Byte对齐 | - |
| Unified Buffer | 384KB | 32Byte对齐 | ASC_UB_SIZE = 376 × 1024 + BISHENG_VF_STACK + ASC_UB_RESERVE，<br>其中BISHENG_VF_STACK、ASC_UB_RESERVE为常量，默认值为0，开启[编译选项](#compile-options-description)后分别为6K和2K。 |
| L1 Buffer | 512KB | 32Byte对齐 | ASC_L1_SIZE = 512 * 1024 |
| L0A Buffer | 64KB | 512Byte对齐 | ASC_L0A_SIZE = 64 * 1024 |
| L0B Buffer | 64KB | 512Byte对齐 | ASC_L0B_SIZE = 64 * 1024 |
| L0C Buffer | 256KB | 64Byte对齐 | ASC_L0C_SIZE = 256 * 1024 |
| BiasTable Buffer | 4KB | 64Byte对齐 | ASC_BT_SIZE = 4 * 1024 |
| Fixpipe Buffer | 4KB | 64Byte对齐 | - |

**各寄存器的参数规格**

| 寄存器名称 | 寄存器大小 | 寄存器数量上限 |
| --- | --- | --- |
| 矢量数据寄存器 | 256B | 32 |
| 掩码寄存器 | 32B | 8 |
| 地址寄存器 | 4B | 8 |
| 非对齐搬入寄存器 | 32B | 4 |
| 非对齐搬入出寄存器 | 32B | 4 |

<a id="compile-options-description"></a>

> [!NOTE]说明
>
> UB总容量为384KB，其中部分空间可能用于系统预留或划分为Data Cache。因此，用户可使用的UB空间大小会随编译选项和编程场景变化。
>
> 编译选项：
>
> - 编译时开启[--cce-disable-vf-stack-reserved-ubuf](../../../compilation_and_execution/operator_compilation/ai_core_operator_compilation.md#ZH-CN_TOPIC_0000002462746461)选项，此时常量BISHENG_VF_STACK = 6K，原本预留的6KB SIMD VF栈空间可作为普通UB空间使用。该预留空间用于编译器缓存寄存器溢出数据。开启该选项后，编译器无法再使用该空间缓存寄存器溢出数据，开发者需确保不发生寄存器溢出。
> - 编译时开启[--cce-disable-asc-reserved-ubuf](../../../compilation_and_execution/operator_compilation/ai_core_operator_compilation.md#ZH-CN_TOPIC_0000002462746461)选项，此时常量ASC_UB_RESERVE = 2K，原本用于支持[部分Ascend C API](../../../programming_model/ai_core_simd_programming/cpp_basic_api_programming/cpp_basic_api_programming_overview.md#section_reserved_ubuf_api)的2KB UB空间可作为普通UB空间使用。开启该选项后，上述API不可用，调用时会产生编译错误。
>
> 编程场景：
>
> - 在SIMD编程场景下，开启上述两个编译选项后，用户可使用的实际UB空间大小为：`376KB + 6KB + 2KB = 384KB`。
>
> - 在SIMD与SIMT混合编程场景下，开启上述两个编译选项后，用户最多可使用的实际UB空间大小为：`376KB + 6KB + 2KB - 32KB = 352KB`。因为需要从UB中划分32KB到128KB作为Data Cache，用于缓存SIMT线程访问Global Memory时的数据。
>
> 用户使用UB时，应根据实际编程场景和编译选项计算可用容量，并确保实际使用的UB空间不超过该容量。
>
> 更多编译选项请参考：[常用的编译选项](../../../compilation_and_execution/operator_compilation/ai_core_operator_compilation.md#ZH-CN_TOPIC_0000002462746461)。

**不同数据通路的带宽**

| 源（SRC） | 目的（DST） | 流水（Pipeline） | 带宽（Bytes/cycle） |
| --- | --- | --- | --- |
| L1 Buffer | L0A Buffer | PIPE_MTE1 | 256 |
| L1 Buffer | L0B Buffer | PIPE_MTE1 | 256 |
| L1 Buffer | Unified Buffer | PIPE_MTE1 | 128 |
| Unified Buffer | L1 Buffer | PIPE_MTE3 | 256 |
| L0C Buffer | Unified Buffer | PIPE_FIX | 256 |
| L0C Buffer | L1 Buffer | PIPE_FIX | 128 |

**各存储单元推荐使用的数据排布格式**

- L0A Buffer、L0B Buffer和L0C Buffer推荐分别采用以下分形格式：

    - L0A Buffer：FRACTAL\_NZ
    - L0B Buffer：FRACTAL\_ZN
    - L0C Buffer：FRACTAL\_NZ

    这些格式针对矩阵乘法等计算密集型任务进行优化，可显著提升计算效率。

- L1 Buffer推荐使用FRACTAL\_NZ格式。当L1 Buffer采用NZ格式，数据搬运到L0A/L0B Buffer时，A矩阵搬入L0A Buffer不转置，保持NZ格式；B矩阵搬入L0B Buffer时转置为ZN格式。
- Unified Buffer对数据格式没有要求。

**存储单元的访问冲突**<a id="ub_bank_conflict"></a>

本NPU架构版本UB结构如下图所示，当多个操作尝试同时访问Unified Buffer同一个bank或者bank group时，可能会发生bank冲突，包括读写冲突、写写冲突、读读冲突，这种冲突会导致访问排队，降低性能。在本NPU架构版本中每个bank group有两组读口和写口，最多同时允许2读0写、0读2写或者1读1写。相关读写约束如下：

- **读写冲突**：读操作和写操作同时尝试访问同一个bank，或者两个读操作和一个写操作同时尝试访问同一个bank group。
- **写写冲突**：两个写操作同时尝试访问同一个bank，或者两个以上写操作同时尝试访问同一个bank group。
- **读读冲突**：两个读操作同时尝试访问同一个bank，或者两个以上读操作同时尝试访问同一个bank group。

**图3**  本架构版本UB bank示意图<br>
![](../../../../figures/9201_ub_layout.png "本架构版本UB-bank示意图")

**Register寄存器**

- RegTensor

    RegTensor用于存放Reg矢量计算数据， RegTensor位宽为VL（Vector Length, 256字节）。

- MaskReg

    MaskReg用于指示在计算过程中哪些元素参与计算，宽度为RegTensor的八分之一（VL/8）。

- UnalignRegForLoad & UnalignRegForStore

    UnalignRegForLoad、UnalignRegForStore用作缓冲区来优化UB和RegTensor之间连续不对齐地址访问的开销。在读不对齐地址前，UnalignRegForLoad、UnalignRegForStore应该通过LoadUnAlignPre API初始化，然后使用LoadUnAlign API。在写不对齐地址时，先使用StoreUnAlign API，再使用StoreUnAlignPost API后处理。

- AddrReg

    AddrReg即为Address Register（地址寄存器），是用于存储地址偏移量的寄存器。AddrReg应该通过[CreateAddrReg](../../../../../api/SIMD-API/basic_api/reg_vector_compute/register_data_types/AddrReg.md)初始化，然后在循环之中使用AddrReg存储地址偏移量。AddrReg每层循环中根据所设置的stride进行自增。

## 搬运单元

**搬运时的对齐要求**

由于搬运后的数据用于参与数据计算，因此对搬运数据大小有要求，搬运到Unified Buffer的数据大小需要按照DataBlock对齐，其余存储单元的数据搬运必须按[分形要求](../../../../technical_appendix/concepts_and_terms/neural_networks_and_operators/data_layout.md)进行搬运。例如，在上述A矩阵搬运场景中，将NZ格式的数据从L1 Buffer搬运到L0A Buffer时，数据保持NZ格式，但搬运大小仍须按分形大小对齐。搬运前应确保L1 Buffer中从源地址起有足够空间容纳本次读取的所有分形。

**MTE硬通道**

相较于[NPU架构版本3510](../../../language_extension/simd_builtin_keywords.md#npu-arch)，新增如下能力：

- MTE2新增L2 Cache预取能力，提高后续GM到Unified Buffer（UB）或L1 Buffer数据搬运的缓存命中率。此特性的详细说明，请参考[L2 Cache预取](../../l2_cache_prefetch.md)。

- MTE2新增Pre-Allocation能力，支持 MTE2 指令在与前序指令存在数据依赖的情况下仍可提前发出，并由硬件保证数据返回时依然维持原有的依赖关系。此特性的详细说明，请参考[MTE2支持Pre-Allocation](../../mte2_pre_allocation.md)。

- MTE2新增GM到UB的数据聚合搬入能力，支持两种填充模式：Normal填充模式和Compact填充模式。

    - Normal填充模式<br>
      搬入时目的数据块填充至32B对齐，并允许数据块之间有间隔，称为Normal填充模式。  参考图4 [Normal填充模式聚合搬入](#fig_gatherdatacopy1)。<br>
      **图4**  Normal填充模式聚合搬入<a id="fig_gatherdatacopy1"></a><br>

      ![](../../../../../api/figures/gather_data_copy_normal.png)

    - Compact填充模式<br>
      搬入时所有目的数据块无间隔紧凑排列，对紧凑排列后的完整数据块填充至32B对齐，称为Compact填充模式。<br>
      参考图5 [Compact填充模式聚合搬入](#fig_gatherdatacopy2)。<br>
      **图5**  Compact填充模式聚合搬入<a id="fig_gatherdatacopy2"></a><br>

      ![](../../../../../api/figures/gather_data_copy_compact.png)

- MTE3新增UB到GM的数据离散搬出能力，支持两种填充模式：Normal填充模式和Compact填充模式。

    - Normal填充模式<br>
      搬出时允许源数据块之间有间隔，称为Normal填充模式。如图6 [Normal填充离散搬出](#fig_scatterdatacopy1)所示。<br>
      **图6**  Normal填充模式离散搬出<a id="fig_scatterdatacopy1"></a><br>

      ![](../../../../../api/figures/scatter_data_copy_normal.png)

    - Compact填充模式<br>
      搬出时只允许源数据块紧凑排列，称为Compact填充模式。如图7 [Compact填充模式离散搬出](#fig_scatterdatacopy2)。<br>
      **图7**  Compact填充模式离散搬出<a id="fig_scatterdatacopy2"></a><br>

      ![](../../../../../api/figures/scatter_data_copy_compact.png)

- MTE3新增UB到GM的Remote Sync Write，大包搬运（跨卡数据发送时，支持更大的数据包拆分）等特殊搬运能力。

    - RSW (Remote Sync Write)<br>

        在 [AlltoAll](../../../../../api/SIMD-API/adv_api/HCCL_communication/HCCL_Kernel/AlltoAll.md) 数据收发过程中，接收侧通常需要确认自身已完整收到全部数据后，才能启动后续操作。该确认时刻可视为由两部分构成：一部分是数据实际到达接收端的物理时延（记为 $T_{arrive}$），另一部分是接受侧从数据收齐到获知这一状态所需的额外时延（记为 $T_{know}$）。<br>
        传统做法中， $T_{know}$主要来自发送侧在确认数据发送完毕后向接受侧发送通知所耗费的时间，包括发送侧内部的完成确认开销以及通知消息的传输时延。接受侧只有在收到该通知后，才能判定数据已完整到达。<br>
        Remote Sync Write 特性的设计目标，正是消除$T_{know}$成分，使接受侧无需依赖发送侧显式通知即可自主判断数据收齐状态。这样一来，接收侧可以更早地触发后续计算或通信操作，有效缩短整体处理时延。

    - 大包搬运<br>

        - 本架构支持的拆包大小包括 4KB、2KB、1KB、512B、256B 及128B；此前版本仅支持最大512B的拆包。

        - 对于跨卡数据发送，数据拆包的最大包长扩展至 4 KB。

        - 对于单卡内部的数据传输，最大拆包尺寸仍保持为512B。

**支持Fixpipe硬件化加速**

Fixpipe是NPU将典型操作进行硬化的加速模块，位于AIC内部，配合Cube计算单元完成随路计算，主要功能如下：

- 量化反量化：包括S4/S8/S32/FP16/FP32/FP8\_E4M3/HiF8/BF16。
- Relu功能，包括ReLu、PReLu和Leaky ReLu等典型的激活函数。
- 数据格式转换，包括：
    - 通过Channel merge、Channel split可以实现分形大小的转换，保证输出到L1 Buffer/GM的分形满足诉求。
    - 支持L0C Source的NZ2ND、NZ2DN随路转换。

Channel merge支持S8、U8、S4和U4数据类型，而Channel split支持FP32数据类型。

- Channel merge（S8和U8数据类型）

    对于转换为S8或U8的目标数据类型，分形矩阵通过硬件从16x16转换为16x32，如果输出通道数N是16的偶数倍，则N方向上每2个相邻的16x16分形矩阵将合并为1个16x32分形矩阵。如果N是16的奇数倍，则将通道1到通道（N–16）合并，最后16个通道保持未合并。

    如图8[Channel merge S8示例](#fig_channel_merge_s8)，目标数据类型为S8，M为32，N为48，首先将前2列16x16分形矩阵合并为一个16x32矩阵，然后将剩余的16x16分形矩阵直接移入L1 Buffer。

    **图8** Channel merge S8示例<a id="fig_channel_merge_s8"></a>

    ![](../../../../figures/fixpipe_i8_1.png)

- Channel merge（S4和U4数据类型）：

    对于转换为S4或U4的目标数据类型，分形矩阵通过硬件从16x16转换为16x64，如果输出通道数N是64的倍数，则N方向上每4个相邻的16x16分形矩阵将合并为1个单个的16x64分形矩阵。

    如图9[Channel merge S4示例](#fig_channel_merge_s4)，这里目标数据类型为S4，M为32，N为64，首先将第1行16x16分形矩阵合并为一个16x64矩阵，然后将第2行16x16分形矩阵也合并。

    在这种情况下，N的配置必须是64的倍数。

    **图9** Channel merge S4示例<a id="fig_channel_merge_s4"></a>

    ![](../../../../figures/fixpipe_i4_1.png)

- FP32 Channel split：

    对于目标类型为FP32，分形矩阵可以通过硬件从16x16转换为16x8，如果开启Channel split，则每个16x16分形矩阵将被分裂为2个16x8分形矩阵。

    如图10[Channel split示例](#fig_channel_split)所示，这里的目标数据类型是FP32，M是64，N是32，它将被拆分为16个16x8的分形。

    **图10** Channel split示例<a id="fig_channel_split"></a>

    ![](../../../../figures/fixpipe_f32_1.png)

## 指令队列深度

以下是计算单元和搬运单元的指令队列深度：

| 指令序列| AIC核内队列深度 | AIV核内队列深度 |
| --- | --- | --- |
| Vector指令序列 | 0 | 32 |
| Cube指令序列 | 16 | 0 |
| MTE1指令序列 | 32 | 0 |
| MTE2指令序列 | 16 | 16 |
| MTE3指令序列 | 0 | 16 |
| FixPipe指令序列 | 32 | 0 |

## AIC AIV核间通信

该架构移除了SSBuffer，核间通信通过GM来完成。

## 同步控制

- 核内同步

    由于AI Core内部的执行单元（如MTE2搬运单元、Vector计算单元等）以异步并行的方式运行，在读写Local Memory（如Unified Buffer）时可能存在数据依赖关系。为确保数据一致性及计算正确性，需通过同步控制协调操作时序。

    以MTE2从GM搬运数据至UB，进行Vector计算单元的Abs计算，再搬运回GM的流程为例，需满足以下同步条件：

    1. 数据搬运与计算顺序
        - GM→UB搬运完成后再启动Vector单元的Abs计算（避免计算时未完成搬运导致的数据缺失）；
        - Vector计算完成后再执行UB→GM的数据搬运（确保结果数据已就绪）。

    2. 循环搬运计算场景的同步规则
        - 前序计算完成后再启动新搬运：上一次计算未完成时，不得触发新数据搬运（防止UB中旧数据被覆盖）；
        - 前序数据搬出完成后再启动新计算：上一次数据未完全从UB搬出时，不得触发新计算任务（避免目标内存区域的覆盖冲突）。

    同步控制流程如图11[核内同步示例](#fig_sync)所示：

    **图11** 核内同步示例<a id="fig_sync"></a>

    ![](../../../../figures/9201_core_sync.png)

    上图中，ID1、ID2、ID3、ID4、ID5、ID6表示事件ID（EventID），每个EventID对应一块存储数据的搬运状态，确保数据操作的正确性和一致性。

    需要注意以下几点：

    - 建议通过[AllocEventID](../../../../../api/SIMD-API/basic_api/resource_management/TPipe/AllocEventID.md)或者[FetchEventID](../../../../../api/SIMD-API/basic_api/resource_management/TPipe/FetchEventID.md)接口获取EventID，以确保其合法性和有效性。
    - EventID的数量有限，使用后应立即调用ReleaseEventID释放资源，避免EventID耗尽，影响系统正常运行。
    - SetFlag和WaitFlag必须成对使用，且SetFlag和WaitFlag的参数必须完全一致（包括模板参数和事件ID）。如果不匹配，可能导致当前核的计算异常，或影响下一个核的算子执行，引发timeout问题。

        例如，`SetFlag<HardEvent::S_MTE3>(1)`和`SetFlag<HardEvent::MTE3_MTE1>(1)`设置的不是同一个EventID，因为其模板参数不同。只有当模板参数和事件ID完全一致时，才表示同一个EventID。

    - 不允许连续设置同一个EventID，因为这可能导致事件状态混乱或未被正确处理。
    - 不建议手动插入TEventID，不能手动插入6和7的TEventID，因为它们可能被系统预留或用于特殊用途。

- 核间同步

    当不同核之间操作同一块全局内存时，可能存在读后写、写后读以及写后写等数据依赖问题，需要进行核间同步控制。

    核间同步控制分为以下几种模式，如下图12[核间同步模式](#fig_cross_core_mode)所示：

    - 模式0：AI Core核间的同步控制。对于AIC场景，同步所有的AIC核，直到所有的AIC核都执行到CrossCoreSetFlag时，CrossCoreWaitFlag后续的指令才会执行；对于AIV场景，同步所有的AIV核，直到所有的AIV核都执行到CrossCoreSetFlag时，CrossCoreWaitFlag后续的指令才会执行。

    - 模式1：AI Core内部，AIV核之间的同步控制。如果N个AIV核都运行了CrossCoreSetFlag，CrossCoreWaitFlag后续的指令才会执行。

    - 模式2：AI Core内部，AIC与AIV之间的同步控制（1:N）。在AIC核执行CrossCoreSetFlag之后，N个AIV上CrossCoreWaitFlag后续的指令才会继续执行；N个AIV都执行CrossCoreSetFlag后，AIC上CrossCoreWaitFlag后续的指令才能执行。

    - 模式4：AI Core内部，AIC与AIV之间的同步控制（1:1）。AIV可单独触发AIC等待。比如，在AIC核执行CrossCoreSetFlag之后， AIV0上CrossCoreWaitFlag后续的指令才会继续执行；AIV0执行CrossCoreSetFlag后，AIC上CrossCoreWaitFlag后续的指令才能执行。

    **图12** 核间同步模式<a id="fig_cross_core_mode"></a>

    ![](../../../../../api/figures/block_subblock_relationship_3510.png)

    例如，在AIC中将L0C的计算结果搬运到GM后，AIV需要将GM的数据搬运到UB。此时，可以使用CrossCoreSetFlag和CrossCoreWaitFlag命令，确保数据从L0C成功搬运到GM后，再从GM搬运到UB，流程如下图13[核间同步示例](#fig_cross_core_sync)所示。

    **图13** 核间同步示例<a id="fig_cross_core_sync"></a>

    ![](../../../../figures/9201_inter_sync.png)

    [CrossCoreSetFlag](../../../../../api/SIMD-API/basic_api/sync_control/inter_core_sync/CrossCoreSetFlag_ISASI.md)和[CrossCoreWaitFlag](../../../../../api/SIMD-API/basic_api/sync_control/inter_core_sync/CrossCoreWaitFlag_ISASI.md)接口配合使用。使用时需传入核间同步的标记ID\(flagId\)，即上图中的ID1，每个ID对应一个初始值为0的计数器。执行CrossCoreSetFlag后ID对应的计数器增加1；执行CrossCoreWaitFlag时如果对应的计数器数值为0则阻塞不执行；如果对应的计数器大于0，则计数器减一，同时后续指令开始执行。flagId取值范围请参考[flagId取值范围说明](../../../../../api/SIMD-API/basic_api/sync_control/inter_core_sync/CrossCoreSetFlag_ISASI.md#flagId取值范围说明)。

    需要注意以下几点：

    - **成对使用**

        CrossCoreSetFlag和CrossCoreWaitFlag必须成对使用，否则可能导致算子超时问题。

    - **一致性要求**

        CrossCoreSetFlag的模板参数和flagId必须与CrossCoreWaitFlag完全一致，否则视为不同的flagId。例如，CrossCoreSetFlag<0x0, PIPE\_MTE3\>\(0x8\)和CrossCoreSetFlag<0x2, PIPE\_FIX\>\(0x8\)设置的不是同一个flagId。

    - **避免连续设置**

        不允许连续设置同一个flagId，以防止计数器状态混乱。

    - **与其它接口的flagId冲突**

        Matmul高阶API和SyncAll硬件同步接口内部实现中使用了CrossCoreSetFlag和CrossCoreWaitFlag会占用一部分flagId，开发者同时使用以上两个接口与CrossCoreSetFlag/CrossCoreWaitFlag时，需注意避免flagId使用冲突，具体情况参考[核间同步flagId占用说明](../../../../../api/SIMD-API/basic_api/sync_control/inter_core_sync/key_features.md#inter_core_sync_flagid_usage)。

    - **计数器限制**

        同一flagId的计数器最多可以设置15次。

    - **默认流水类型**

        CrossCoreWaitFlag不需要显式设置指令所在的流水类型，默认使用PIPE\_S。
