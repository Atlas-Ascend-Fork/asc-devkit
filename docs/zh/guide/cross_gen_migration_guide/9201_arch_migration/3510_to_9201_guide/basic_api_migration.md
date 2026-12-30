# 基础API迁移指导

本节针对[NPU架构版本9201](../../../programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)的芯片变更对基础API兼容性产生的影响进行说明，并提供3510架构到9201架构的基础API兼容性适配方案。

**表1**  基础API兼容性问题索引

| 功能分类 | 兼容性问题 | 涉及接口 | 迁移指导 |
|---------|-----------|---------|---------|
| Scalar原子操作 | SetStoreAtomicConfig/GetStoreAtomicConfig接口无效 | SetStoreAtomicConfig、GetStoreAtomicConfig | [Scalar更新改用显式AtomicAdd等接口](#setstoreatomicconfiggetstoreatomicconfig接口无效) |
| 矢量计算 | 移位类仅支持unsigned类型 | ShiftLeft、ShiftRight、ShiftLefts、ShiftRights | [移位类仅支持unsigned类型](#移位类仅支持unsigned类型) |
| 矢量计算 | Exp接口在计算half数据类型的输入时，出现1 ULP精度差异的点位较3510增多（float无影响） | Exp | [高精度场景开启Exp高精度模式](#exp指令实现变化) |
| 矢量计算 | Truncate、Ceil、Floor、Rint、Round等取整接口按IEEE 754标准应返回-0时，结果由+0变为-0 | Truncate、Ceil、Floor、Rint、Round | [依赖+0时在结果后追加Add(+0)](#truncate等取整接口截断到负零时的结果变化) |
| 数据搬运 | 核配比从1:2变更为1:1，原由AIV0/AIV1分别完成的DataCopy（UB<->L1通路）搬运需改由单个AIV完成 | DataCopy | [按1:1重写算子逻辑并重建流水依赖](#datacopy需考虑核配比变化) |
| 数据搬运 | 核配比从1:2变更为1:1，Fixpipe（L0C->UB通路）不支持dualDst，MIX算子需重写 | Fixpipe | [按1:1重写算子逻辑，Fixpipe输出使用single dst方式写回](#fixpipe不再支持dualdst功能) |
| 同步控制 | 核配比从1:2变更为1:1，CrossCoreSetFlag/CrossCoreWaitFlag在mode=1/2/4场景下无两个AIV同步语义 | CrossCoreSetFlag、CrossCoreWaitFlag | [按1:1重写同步逻辑](#crosscoresetflagcrosscorewaitflag变化) |
| 系统变量访问 | 核配比从1:2变更为1:1，GetBlockIdx/GetSubBlockIdx/GetSubBlockNum返回值变化 | GetBlockIdx、GetSubBlockIdx、GetSubBlockNum | [按实际AIV数量切分任务](#block相关接口变化) |
| 系统变量访问 | UB物理容量由256KB变为384KB，GetUBSizeInBytes/GetRuntimeUBSize查询口径变化 | GetUBSizeInBytes、GetRuntimeUBSize、DataCopyGather等间接寻址接口 | [按新UB容量重新计算Tiling与缓冲区预算](#ub容量与tiling变化) |

## Scalar原子操作

### SetStoreAtomicConfig/GetStoreAtomicConfig接口无效

**说明**：[SetStoreAtomicConfig](../../../../api/SIMD-API/basic_api/atomic_operations/SetStoreAtomicConfig_ISASI.md)和[GetStoreAtomicConfig](../../../../api/SIMD-API/basic_api/atomic_operations/GetStoreAtomicConfig_ISASI.md)在9201上无实际功能。不能继续依赖其设置或查询原子开启位与操作类型，也不能通过保存和恢复该配置保证后续Scalar Store的原子性。

**兼容方案**：

- 将依赖上述配置的Scalar更新改为显式的AtomicAdd、AtomicMin、AtomicMax、AtomicCas或AtomicExch，并核对目标接口支持的数据类型和存储位置。
- 重新检查返回值语义、GM与DCache一致性，以及Scalar与搬运流水之间的数据依赖。显式原子操作不能替代算法所需的同步。
- 本项变更针对Scalar Store原子配置，不能据此将全部搬运原子接口替换为Scalar循环。

**迁移示例**：

迁移前（3510）：`counter`为有效的GM计数器地址。通过SetStoreAtomicConfig开启Scalar Store原子求和，写入GM的标量Store即按配置对目标地址原子累加。

```cpp
uint16_t savedType = 0;
uint16_t savedOp = 0;
AscendC::GetStoreAtomicConfig(savedType, savedOp);  // 保存原配置（默认为ATOMIC_NONE）
AscendC::PipeBarrier<PIPE_S>();

// 32位计数器按ATOMIC_S32开启Scalar Store原子求和
uint32_t increment = 1;
AscendC::SetStoreAtomicConfig<
    AscendC::AtomicDtype::ATOMIC_S32,
    AscendC::AtomicOp::ATOMIC_SUM>(
    counter, increment);
```

迁移后（9201）：对于原先依赖SetStoreAtomicConfig的GM标量累加，改为以下显式`AtomicAdd`。`counter`为有效的GM计数器地址。

```cpp
uint32_t increment = 1;
uint32_t oldValue = AscendC::AtomicAdd(counter, increment);
```

原子操作与DataCopy等接口存在数据依赖时，应按[AtomicAdd约束说明](../../../../api/SIMD-API/basic_api/atomic_operations/AtomicAdd.md)处理缓存一致性并插入必要的同步。不要以普通的“读取、相加、写回”代替原子加。

## 矢量计算

### 移位类仅支持unsigned类型

**说明**：移位量仅支持unsigned类型，具体变化：

- ShiftLeft/ShiftRight接口：移位量类型由(b8, s8)/(b16, s16)/(b32, s32)新增(b8, u8)/(b16, u16)/(b32, u32)。
- ShiftLefts/ShiftRights接口：移位量类型由(b8, s16)/(b16, s16)/(b32, s16)新增(b8, u8)/(b16, u16)/(b32, u32)。

**兼容方案**：

- ShiftLefts/ShiftRights的b8场景：软件为保证兼容增加了scalar标量判断（s16与u8比较、饱和处理），带来一定性能开销；如需规避此开销，直接使用u8作为移位量类型。

**迁移示例**：以ShiftLefts的b8场景为例，移位量类型从(b8, s16)变为(b8, u8)。`srcAddr`/`dstAddr`为UB上源/目的数据地址，`scalarValue`为移位量，`count`为参与计算的元素个数，`oneRepeatSize`为单次repeat处理的元素个数，`repeatTimes`为repeat次数。

迁移前（3510）：

```cpp
// dstAddr/srcAddr为int8_t(b8)类型数据地址；scalarValue为int16_t(s16)
__simd_vf__ inline void ShiftLeftsVF(__ubuf__ int8_t* dstAddr, __ubuf__ int8_t* srcAddr,
    int16_t scalarValue, uint32_t count, uint32_t oneRepeatSize, uint16_t repeatTimes)
{
    AscendC::Reg::RegTensor<int8_t> srcReg;
    AscendC::Reg::RegTensor<int8_t> dstReg;
    AscendC::Reg::MaskReg mask;
    for (uint16_t i = 0; i < repeatTimes; i++) {
        AscendC::Reg::LoadAlign(srcReg, srcAddr + i * oneRepeatSize);
        mask = AscendC::Reg::UpdateMask<int8_t>(count);
        AscendC::Reg::ShiftLefts(dstReg, srcReg, scalarValue, mask);  // (b8, s16)
        AscendC::Reg::StoreAlign(dstAddr + i * oneRepeatSize, dstReg, mask);
    }
}
```

迁移后（9201）：移位量类型改为u8。

```cpp
// dstAddr/srcAddr为int8_t(b8)类型数据地址；scalarValue为uint8_t(u8)
__simd_vf__ inline void ShiftLeftsVF(__ubuf__ int8_t* dstAddr, __ubuf__ int8_t* srcAddr,
    uint8_t scalarValue, uint32_t count, uint32_t oneRepeatSize, uint16_t repeatTimes)
{
    AscendC::Reg::RegTensor<int8_t> srcReg;
    AscendC::Reg::RegTensor<int8_t> dstReg;
    AscendC::Reg::MaskReg mask;
    for (uint16_t i = 0; i < repeatTimes; i++) {
        AscendC::Reg::LoadAlign(srcReg, srcAddr + i * oneRepeatSize);
        mask = AscendC::Reg::UpdateMask<int8_t>(count);
        AscendC::Reg::ShiftLefts(dstReg, srcReg, scalarValue, mask);  // (b8, u8)
        AscendC::Reg::StoreAlign(dstAddr + i * oneRepeatSize, dstReg, mask);
    }
}
```

### EXP指令实现变化

**说明**：9201架构上修改了EXP指令在half数据类型上的实现方案，导致9201架构上Exp接口计算half数据类型的结果出现1 ULP误差的点位较3510增多（3510架构上部分点位同样存在1 ULP误差，float无影响），仅高精度场景需要做迁移适配。

**兼容方案**：高精度场景需开启Exp接口的高精度模式，在该模式下会先将half数据类型的输入转化为float数据类型再进行计算，但会影响一定的性能。

**迁移示例**：`srcAddr`/`dstAddr`为UB上half类型的源/目的数据地址，`count`为要计算的元素个数，`oneRepeatSize`为单次repeat处理的元素个数，`repeatTimes`为repeat次数。

迁移前（3510）：

```cpp
__simd_vf__ inline void ExpVF(__ubuf__ half* dstAddr, __ubuf__ half* srcAddr, 
    uint32_t count, uint16_t oneRepeatSize, uint16_t repeatTimes)
{
    AscendC::Reg::RegTensor<half> srcReg;
    AscendC::Reg::RegTensor<half> dstReg;
    AscendC::Reg::MaskReg mask;
    static constexpr AscendC::Reg::ExpSpecificMode mode = 
        {AscendC::Reg::MaskMergeMode::ZEROING, 
        AscendC::ExpAlgo::PRECISION_1ULP_FTZ_FALSE};
    for (uint16_t i = 0; i < repeatTimes; i++) {
        mask = AscendC::Reg::UpdateMask<half>(count);
        AscendC::Reg::LoadAlign(srcReg, srcAddr + i * oneRepeatSize);
        AscendC::Reg::Exp<half, &mode>(dstReg, srcReg, mask);
        AscendC::Reg::StoreAlign(dstAddr + i * oneRepeatSize, dstReg, mask);
    }
}
```

迁移后（9201）：

```cpp
__simd_vf__ inline void ExpVF(__ubuf__ half* dstAddr, __ubuf__ half* srcAddr, uint32_t count, uint16_t oneRepeatSize, uint16_t repeatTimes)
{
    AscendC::Reg::RegTensor<half> srcReg;
    AscendC::Reg::RegTensor<half> dstReg;
    AscendC::Reg::MaskReg mask;
    // mode新增ExpPrecision::HIGH选项
    static constexpr AscendC::Reg::ExpSpecificMode mode = 
    {AscendC::Reg::MaskMergeMode::ZEROING, 
    AscendC::ExpAlgo::PRECISION_1ULP_FTZ_FALSE, AscendC::ExpPrecision::HIGH};
    for (uint16_t i = 0; i < repeatTimes; i++) {
        mask = AscendC::Reg::UpdateMask<half>(count);
        AscendC::Reg::LoadAlign(srcReg, srcAddr + i * oneRepeatSize);
        AscendC::Reg::Exp<half, &mode>(dstReg, srcReg, mask);
        AscendC::Reg::StoreAlign(dstAddr + i * oneRepeatSize, dstReg, mask);
    }
}
```

### Truncate等取整接口截断到负零时的结果变化

**说明**：9201架构上取整类指令（Truncate、Ceil、Floor、Rint、Round等）硬件实现遵循IEEE 754标准。当输入按IEEE 754标准取整结果应为-0时（如Ceil、Truncate处理位于(-1, 0)区间的数据，输入如-0.5），3510架构上返回+0，9201架构上返回-0。本节以Truncate为例说明，其余取整接口的适配方式相同。

**兼容方案**：

- 若算子依赖+0结果，在取整接口之后对结果追加一次与+0的加法，该操作可将-0归一化为+0。
- 追加的加法会引入一次额外的矢量计算，性能敏感场景应评估其对流水的影响。

**迁移示例**：`srcLocal`/`dstLocal`为UB上的LocalTensor，`count`为参与计算的元素个数。

迁移前（3510）：

```cpp
// 输入位于(-1, 0)区间时，结果为+0
AscendC::Truncate<bfloat16_t, AscendC::RoundMode::CAST_TRUNC>(dstLocal, srcLocal, count);
```

迁移后（9201）：如需保持+0结果，在Truncate后追加一次加+0（其他取整接口同理）。

```cpp
// 输入位于(-1, 0)区间时，结果为-0；追加加+0后归一化为+0
AscendC::Truncate<bfloat16_t, AscendC::RoundMode::CAST_TRUNC>(dstLocal, srcLocal, count);
AscendC::Adds(dstLocal, dstLocal, static_cast<bfloat16_t>(0), count);
```

## 数据搬运

### DataCopy需考虑核配比变化

**说明**：核配比从1:2变更为1:1后，原先由AIV0、AIV1分别完成的UB到L1或L1到UB搬运，需改由单个AIV完成。DataCopy接口的实际影响应结合具体通路和调用参数判断，不能将所有DataCopy调用均归类为功能不兼容。受影响的mix(1,2)算子也可按[mix(1,2)算子兼容模式迁移指导](./aic_aiv_ratio_migration.md)运行，但会损失性能。

**兼容方案**：迁移时逐项核对以下内容：

- 排查代码中以`subBlockIdx * halfTileSize`计算输入源和目的偏移的调用点，将其改为按单个AIV处理整块的寻址方式；同时重新规划原本由两个AIV分别写入的L1地址区间，使单个AIV覆盖全部写入范围。
- 确认每次搬运的块数、块大小、源/目的步长和尾块是否对齐。
- 确认单个AIV的UB能否容纳原先分别分配在两个UB中的空间；不能容纳时，采用分块搬运和缓冲区复用的方式。
- 确认L1/UB中读取数据和覆盖旧数据的时机，搬运发起不等于数据已可见。

当单个AIV分批处理原本由两个AIV搬运的数据时，应保证各批次的目的区间不重叠，并按[核间同步迁移](#crosscoresetflagcrosscorewaitflag变化)重建流水依赖。

**迁移示例**：以UB到L1方向为例，L1到UB方向同理。`ubLocal`/`l1Local`分别为UB/L1上的LocalTensor；`tileLength`为单个AI Core负责的元素总数；`maxUbTileLength`为单批最大元素数量。示例中AIV通过MTE3将数据搬运到L1，AIC等待该搬运完成后再执行`Compute()`。

迁移前（3510）：核配比1:2，AIV0/AIV1按`subBlockIdx * halfTileLength`计算源和目的偏移，各搬半块，L1写入区间由两段拼接。

```cpp
constexpr uint32_t halfTileLength = tileLength / 2;
constexpr uint16_t SYNC_ID = 0x1;  // AIC与AIV约定的同步标记ID

if ASCEND_IS_AIV {
    int64_t subBlockIdx = AscendC::GetSubBlockIdx();  // AIV0返回0，AIV1返回1
    uint32_t offset = subBlockIdx * halfTileLength;   // 源/目的偏移 = subBlockIdx * halfTileLength

    // UB -> L1：AIV0搬运前半段，AIV1搬运后半段
    AscendC::DataCopy(l1Local[offset], ubLocal, halfTileLength);
    // 模式2：本AI Core内全部AIV都SetFlag后，AIC的WaitFlag才通过
    AscendC::CrossCoreSetFlag<2, PIPE_MTE3>(SYNC_ID);
}

if ASCEND_IS_AIC {
    // 等AIV0/AIV1都完成后，再进行后续计算
    AscendC::CrossCoreWaitFlag<2, PIPE_M>(SYNC_ID);
    Compute();  // ... 数据搬运、计算等操作
}
```

迁移后（9201）：核配比1:1，唯一AIV按整块寻址，覆盖原先两段L1写入区间；UB容纳整块时一次搬完，容纳不下时分批搬运并复用UB缓冲。

```cpp
constexpr uint16_t SYNC_ID = 0x1;

if ASCEND_IS_AIV {
    uint32_t offset = 0;
    while (offset < tileLength) {  // maxUbTileLength >= tileLength时，循环仅执行一次
        uint32_t remaining = tileLength - offset;
        uint32_t curLength = remaining < maxUbTileLength ? remaining : maxUbTileLength;

        // UB -> L1：整块寻址，各批次目的区间不重叠
        AscendC::DataCopy(l1Local[offset], ubLocal, curLength);
        offset += curLength;
    }
    // 全部批次搬运完成后通知一次
    AscendC::CrossCoreSetFlag<4, PIPE_MTE3>(SYNC_ID);
}

if ASCEND_IS_AIC {
    // 等待唯一AIV完成全部搬运后，再读取L1
    AscendC::CrossCoreWaitFlag<4, PIPE_M>(SYNC_ID);
    Compute();  // ... 数据搬运、计算等操作
}
```

仅保留原AIV0分支的半块搬运，会导致另一半数据未被写入；分批搬运时目的区间重叠或未等数据可见就复用缓冲，会写出错误数据。

### Fixpipe不再支持dualDst功能

**说明**：9201原生1:1模式不支持L0C到UB的dualDst功能，MIX算子需按核配比1:1重写。使用Fixpipe将Cube计算结果分发给两个AIV的代码，需要按单个AIV重新设计。该变更不表示L0C到UB通路整体删除。受影响的mix(1,2)算子也可按[mix(1,2)算子兼容模式迁移指导](./aic_aiv_ratio_migration.md)运行，但会损失性能。

**兼容方案**：迁移时按以下顺序进行：

1. 按一个AIV重新确定目的UB布局、输出分块和偏移，使用目标架构支持的单目搬运配置。
2. 将原来两个AIV要分别搬运的数据安排到同一个AIV中，必要时减小每次搬运的块，分批处理。
3. 重新计算目的步长、量化或格式转换参数、双缓冲大小及同步关系，确认每份输出都只处理一次。

**迁移示例**：`l0cLocal`为L0C（CO1）上的LocalTensor，存放Mmad的计算结果；`ubLocal`为UB上的LocalTensor；M、N为单个AI Core负责的输出矩阵行数和列数。示例中`ComputeVector()`和`ComputeCube()`分别为省略的Vector和Cube计算逻辑，除跨核同步外，核内流水依赖（如Mmad与Fixpipe之间的同步）均已省略。

迁移前（3510）：核配比1:2，AIC通过dualDst将L0C结果按M拆分，同时写入AIV0/AIV1各自的UB，两个AIV分别处理输出的一部分。

```cpp
constexpr uint16_t FIXPIPE_DONE_ID = 0x1;  // AIC与AIV约定的同步标记ID
// 目的地址为UB，显式构造isToUB = true的配置
constexpr AscendC::FixpipeConfig CFG_ROW_MAJOR_UB = {AscendC::CO2Layout::ROW_MAJOR, true};

if ASCEND_IS_AIC {
    ComputeCube();  // ... 数据搬运、计算等操作

    // Fixpipe参数：nSize = N，mSize = M，srcStride为M对16向上取整，dstStride = N（ND布局每行元素个数）
    AscendC::FixpipeParamsArch3510<AscendC::CO2Layout::ROW_MAJOR>
        fixpipeParams(N, M, (M + 15) / 16, N);
    fixpipeParams.quantPre = AscendC::QuantMode_t::F322F16;
    fixpipeParams.dualDstCtl = 0b01;  // 2'b01：按M维度拆分（2'b10为按N维度拆分）
    // dualDst：M*N按M拆分为两个M/2*N的矩阵，分别写入AIV0/AIV1各自的UB（ubLocal）
    AscendC::Fixpipe<half, float, CFG_ROW_MAJOR_UB>(ubLocal, l0cLocal, fixpipeParams);

    // 模式2：通知两个AIV各自UB中的半块已就绪
    AscendC::CrossCoreSetFlag<2, PIPE_FIX>(FIXPIPE_DONE_ID);
}

if ASCEND_IS_AIV {
    // 等待本AIV的UB半块就绪
    AscendC::CrossCoreWaitFlag<2, PIPE_V>(FIXPIPE_DONE_ID);
    ComputeVector(ubLocal);  // ... 数据搬运、计算等操作
}
```

迁移后（9201）：核配比1:1，AIC以单目标模式的方式将L0C结果整块写入唯一AIV的UB，示例假设UB可容纳整块输出。

```cpp
constexpr uint16_t FIXPIPE_DONE_ID = 0x1;  // AIC与AIV约定的同步标记ID
// 目的地址为UB，显式构造isToUB = true的配置
constexpr AscendC::FixpipeConfig CFG_ROW_MAJOR_UB = {AscendC::CO2Layout::ROW_MAJOR, true};

if ASCEND_IS_AIC {
    ComputeCube();  // ... 数据搬运、计算等操作

    // Fixpipe参数：nSize = N，mSize = M，srcStride为M对16向上取整，dstStride = N（ND布局每行元素个数）
    AscendC::FixpipeParamsArch3510<AscendC::CO2Layout::ROW_MAJOR> fixpipeParams(N, M, (M + 15) / 16 * 16, N);
    fixpipeParams.quantPre = AscendC::QuantMode_t::F322F16;
    // 单目的搬运：不再设置dualDstCtl（保持默认值0），M*N整块写入唯一AIV的UB（ubLocal）
    AscendC::Fixpipe<half, float, CFG_ROW_MAJOR_UB>(ubLocal, l0cLocal, fixpipeParams);

    // 通知唯一AIV：其UB中的数据已就绪
    AscendC::CrossCoreSetFlag<4, PIPE_FIX>(FIXPIPE_DONE_ID);
}

if ASCEND_IS_AIV {
    // 等待本AIV的UB数据就绪
    AscendC::CrossCoreWaitFlag<4, PIPE_V>(FIXPIPE_DONE_ID);
    ComputeVector(ubLocal);  // ... 数据搬运、计算等操作
}
```

仅把dualDst配置关闭而保留原来一半的数据量，会导致输出遗漏；直接把单次数据量翻倍而不重算UB预算，也可能越界。

## 同步控制

### CrossCoreSetFlag/CrossCoreWaitFlag变化

**说明**：CrossCoreSetFlag、CrossCoreWaitFlag接口涉及mode=1/2/4和两个AIV的同步逻辑需要重新检查。9201的一个AI Core内只有一个AIV，不存在原AIV0与AIV1之间的参与关系。不能理解为这些同步接口全部失效。

在Ascend 960DT（9201）上，模式2已废弃。模式2面向一个AI Core内AIC与**全部AIV**的同步，而9201的AIC:AIV核配比已调整为1:1，因此迁移原有AIC与AIV同步逻辑时应使用模式4（AIC与单个AIV同步）替代模式2。模式4两端的`modeId`必须都设置为`4`，并按9201规则使用相同的`flagId`。

**兼容方案**：

1. 列出每个同步点的生产者、消费者、数据区间和保护的缓冲区。
2. 将AIV0/AIV1合并为单个AIV，删除已不存在的等待；保留AIC与AIV之间仍然需要的数据依赖。
3. 重新计算每轮的通知和等待次数，保证同一缓冲区每次复用前都有对应的完成通知。
4. 核对同步模式、ID范围及映射。不要沿用3510中为AIV1保留的ID偏移，例如直接使用`syncId + 16`。
5. 覆盖尾块、空任务、提前返回和缓冲区绕回路径，确保这些路径也满足成对同步。

**迁移示例**：见[数据搬运](#数据搬运)中的迁移示例。

## 系统变量访问

### Block相关接口变化

**说明**：核配比调整为1:1后，启动`numBlocks`个AI Core的MIX算子，`GetBlockIdx`的取值范围变化如下表所示。

**表2** MIX场景核索引范围

| 架构 | 核配比 | AIC上的GetBlockIdx | AIV上的GetBlockIdx | 每个AI Core的AIV数量 |
|------|-----|-------------------|-------------------|-------------------------|
| 3510 | 1:2 | [0, numBlocks) | [0, 2 × numBlocks) | 2 |
| 9201 | 1:1 | [0, numBlocks) | [0, numBlocks) | 1 |

因此，原先通过`GetBlockIdx() / 2`计算AI Core索引，或者通过`GetSubBlockIdx() == 1`执行第二份任务的代码，需要修改。该核索引范围对比针对上述MIX执行配置，不能推广到所有独立AIC/AIV内核。

**兼容方案**：使用[GetSubBlockNum](../../../../api/SIMD-API/basic_api/tool_interface/system_resources_and_variables/GetSubBlockNum_ISASI.md)和[GetSubBlockIdx](../../../../api/SIMD-API/basic_api/tool_interface/system_resources_and_variables/GetSubBlockIdx_ISASI.md)获取当前执行配置的信息，按实际参与的AIV数量切分任务。核数量查询只能解决索引换算，不能自动重写数据流、搬运和同步。

**迁移示例**：以下片段仅在MIX算子的AIV侧执行，`tileElements`表示一个AI Core负责的元素总数。

迁移前（3510）：

```cpp
int64_t logicalCoreIdx = AscendC::GetBlockIdx() / 2;
int64_t subBlockIdx = AscendC::GetSubBlockIdx();
int64_t begin = subBlockIdx * (tileElements / 2);
```

迁移后（9201）：

```cpp
int64_t subBlockNum = AscendC::GetSubBlockNum();
int64_t subBlockIdx = AscendC::GetSubBlockIdx();
int64_t logicalCoreIdx = AscendC::GetBlockIdx() / subBlockNum;
int64_t begin = tileElements * subBlockIdx / subBlockNum;
int64_t end = tileElements * (subBlockIdx + 1) / subBlockNum;
```

示例使用区间`[begin, end)`切分元素，可完整覆盖尾部元素。实际搬运还需满足对齐要求。若原AIV0负责反量化、AIV1负责输出等不同职责，应在9201的单个AIV内重新编排这两项工作，不能仅替换除数。

### UB容量与Tiling变化

**说明**：9201架构上的UB物理容量由256KB变为384KB。[GetUBSizeInBytes](../../../../api/SIMD-API/basic_api/tool_interface/system_resources_and_variables/GetUBSizeInBytes.md)与[GetRuntimeUBSize](../../../../api/SIMD-API/basic_api/tool_interface/system_resources_and_variables/GetRuntimeUBSize.md)接口保留，但查询口径不同：前者提供架构容量信息，后者用于获取运行时UB空间。算子预算还需考虑执行模式、运行时及栈保留、临时空间和缓冲区数量。

> [!NOTE]说明
> 3510文档中的非混合场景248KB、SIMD与SIMT混合场景上限216KB描述的是3510的运行时可用空间，不能直接作为9201的返回值。也不能直接以384KB作为9201算子全部可分配的空间。应按运行时的查询结果和分配约束确定预算，避免重复扣除已由接口预留的空间。

**兼容方案**：

1. Host侧通过目标产品的平台能力查询获取资源，重新计算Tiling。Device侧使用运行时容量的场景，保证实际访问不超过Host侧已规划和分配的缓冲区。
2. 对输入、输出、中间结果、流水多级缓冲及软仿临时空间统一计入预算，容量增加后不要直接按比例放大tile。
3. 根据实际tile长度计算循环次数和尾块，移除固定迭代次数及按旧UB大小推导的边界。

**迁移示例**：`tileLength`为已完成UB预算与对齐检查的Tiling结果，`totalLength`为当前任务的元素总数。循环按剩余数据长度处理，避免固定次数和向下取整漏掉尾块。

```cpp
// 前提：tileLength > 0，所有局部缓冲区均可容纳tileLength个元素。
uint64_t offset = 0;
while (offset < totalLength) {
    uint64_t remaining = totalLength - offset;
    uint64_t currentLength = remaining < tileLength ? remaining : tileLength;
    // 按currentLength配置搬运、计算mask及有效输出，处理对齐和尾块。
    offset += currentLength;
}
```

应至少覆盖空输入、单tile、整tile、多tile及尾块，以及SIMD与SIMT混合配置。容量变大不代表所有循环次数都应增加或减少，应根据具体循环处理的维度重新推导。
