# C API迁移指导

本节针对[NPU架构版本9201](../../../programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)的芯片变更对C API兼容性产生的影响进行说明，并提供3510架构到9201架构的C API兼容性适配方案。

**表1**  C API兼容性问题索引

| 功能分类 | 兼容性问题 | 涉及接口 | 迁移指导 |
|---------|-----------|---------|---------|
| 矢量计算 | 移位类仅支持unsigned类型 | asc_shiftleft、asc_shiftleft_scalar、asc_shiftright、asc_shiftright_scalar | [移位类仅支持unsigned类型](#移位类仅支持unsigned类型) |
| 矢量计算 | asc_exp接口在计算half数据类型的输入时存在1 ULP精度差异（float无影响） | asc_exp | [高精度场景开启Exp高精度模式](#exp指令实现变化) |
| 矢量计算 | asc_trunc、asc_ceil、asc_floor、asc_rint、asc_round等取整接口按IEEE 754标准应返回-0时，结果由+0变为-0 | asc_trunc、asc_ceil、asc_floor、asc_rint、asc_round | [依赖+0时在结果后追加asc_add_scalar(+0)](#asc_trunc等取整接口截断到负零时的结果变化) |
| 数据搬运 | 核配比从1:2变更为1:1，原由AIV0/AIV1分别完成的UB<->L1通路搬运需改由单个AIV完成 | asc_copy_ub2l1、asc_copy_l12ub | [按1:1重写算子逻辑并重建流水依赖](#ub与l1通路需考虑适配核配比) |
| 数据搬运 | 核配比从1:2变更为1:1，L0C->UB通路不支持双目标模式功能，MIX算子需重写 | asc_copy_l0c2ub | [按1:1重写算子逻辑](#l0c-ub通路不支持双目标模式功能) |
| 同步控制 | 核配比从1:2变更为1:1，核间同步场景无两个AIV同步语义 | asc_sync_subblock_arrive/asc_sync_subblock_wait、asc_sync_block_arrive/asc_sync_block_wait、asc_sync_intra_arrive/asc_sync_intra_wait | [按1:1重写同步逻辑](#核间同步能力变化) |
| 系统变量访问 | 核配比从1:2变更为1:1，需按实际参与的AIV数量切分任务 | asc_get_sub_block_id、asc_get_sub_block_num | [按实际AIV数量切分任务](#block相关接口变化) |
| 系统变量访问 | UB物理容量由256KB变为384KB，需重新规划分批搬运和尾块处理 | asc_copy_gm2ub、asc_copy_ub2l1、asc_update_mask_b8、asc_update_mask_b16等 | [按新UB容量重新计算Tiling与缓冲区预算](#ub容量与tiling变化) |

## 矢量计算

### 移位类仅支持unsigned类型

**说明**：移位量仅支持unsigned类型，具体变化：

- asc_shiftleft/asc_shiftright接口：移位量类型从(b8, s8)/(b16, s16)/(b32, s32)变为(b8, u8)/(b16, u16)/(b32, u32)。
- asc_shiftleft_scalar/asc_shiftright_scalar接口：移位量类型从(b8, s16)/(b16, s16)/(b32, s16)变为(b8, u8)/(b16, u16)/(b32, u32)。
- 针对b8类型的源数据，单次最大移位量被缩小至255。

**迁移方案**：检查传入的移位量是否为负值。若为负值，则改用反方向的移位接口，传入移位量的绝对值，并确认其不超出目标无符号类型的取值范围。

迁移前（3510）：

```c
__simd_vf__ inline void shiftleft_scalar_vf(
    __ubuf__ int8_t* output, __ubuf__ int8_t* input, int16_t scalar_value， 
    uint32_t one_repeat_size, uint16_t repeat_time)
{
    vector_int8_t src;
    // 保留剩余有效元素数，供更新掩码处理尾块。
    uint32_t remaining_length = TOTAL_LENGTH;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        vector_bool mask = asc_update_mask_b8(remaining_length);
        asc_loadalign(src, input + offset);
        vector_int8_t dst = asc_shiftleft_scalar(src, scalar_value, mask);
        asc_storealign(output + offset, dst, mask);
    }
}
```

迁移后（9201）：移位量类型改为u8。

```c
__simd_vf__ inline void shiftleft_scalar_vf(__ubuf__ int8_t* output, __ubuf__ int8_t* input, uint8_t scalar_value, uint32_t one_repeat_size, uint16_t repeat_time)
{
    vector_int8_t src;
    // 保留剩余有效元素数，供更新掩码处理尾块。
    uint32_t remaining_length = TOTAL_LENGTH;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        vector_bool mask = asc_update_mask_b8(remaining_length);
        asc_loadalign(src, input + offset);
        vector_int8_t dst = asc_shiftleft_scalar(src, scalar_value, mask);
        asc_storealign(output + offset, dst, mask);
    }
}
```

### EXP指令实现变化

**说明**：9201架构上修改了EXP指令在half数据类型上的实现方案，导致9201架构上Exp接口计算half数据类型的结果出现1 ULP误差的点位较3510增多（3510架构上部分点位同样存在1 ULP误差，float无影响）。

**迁移方案**：高精度场景调用asc_exp接口时额外传入ASC_EXP_PRECISION_HIGH高精度开关参数。

迁移前（3510）：

```c
__simd_vf__ inline void exp_vf(
    __ubuf__ half* dst, __ubuf__ half* src, uint32_t one_repeat_size, uint16_t repeat_time)
{
    vector_half dst_reg;
    vector_half src_reg;
    uint32_t remaining_length = TOTAL_LENGTH;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        vector_bool mask = asc_update_mask_b16(remaining_length);
        asc_loadalign(src_reg, src + offset);
        asc_exp(dst_reg, src_reg, mask);
        asc_storealign(dst + offset, dst_reg, mask);
    }
}
```

迁移后（9201）：高精度场景将half转换成float进行计算。

```c
__simd_vf__ inline void exp_vf(__ubuf__ half* dst, __ubuf__ half* src, uint32_t one_repeat_size, uint16_t repeat_time)
{
    vector_half dst_reg;
    vector_half src_reg;
    uint32_t remaining_length = TOTAL_LENGTH;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        vector_bool mask = asc_update_mask_b16(remaining_length);
        asc_loadalign(src_reg, src + offset);
        //asc_exp接口vector_half类型重载新增ASC_EXP_PRECISION_NORMAL/ASC_EXP_PRECISION_HIGH模式选项参数
        asc_exp(dst_reg, src_reg, mask, ASC_EXP_PRECISION_HIGH);
        asc_storealign(dst + offset, dst_reg, mask);
    }
}
```

### asc_trunc等取整接口截断到负零时的结果变化

**说明**：9201架构上取整类指令（asc_trunc、asc_ceil、asc_floor、asc_rint、asc_round等）的硬件实现遵循IEEE 754标准。当输入按IEEE 754标准取整结果应为-0时（如asc_ceil、asc_trunc处理位于(-1, 0)区间的数据，输入如-0.5），3510架构上返回+0，9201架构上返回-0。本节以asc_trunc为例说明，其余取整接口的适配方式相同。

**迁移方案**：若算子依赖+0结果，在取整接口之后调用asc_add_scalar对结果加+0，该操作可将-0归一化为+0。追加的加法会引入一次额外的矢量计算，性能敏感场景应评估其对流水的影响。

迁移前（3510）：

```c
__simd_vf__ inline void trunc_vf(__ubuf__ bfloat16_t* dst, __ubuf__ bfloat16_t* src, uint32_t one_repeat_size, uint16_t repeat_time)
{
    vector_bfloat16_t dst_reg;
    vector_bfloat16_t src_reg;
    uint32_t remaining_length = TOTAL_LENGTH;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        vector_bool mask = asc_update_mask_b16(remaining_length);
        asc_loadalign(src_reg, src + offset);
        // 输入位于(-1, 0)区间时，结果为+0
        asc_trunc(dst_reg, src_reg, mask);
        asc_storealign(dst + offset, dst_reg, mask);
    }
}
```

迁移后（9201）：如需保持+0结果，在asc_trunc后追加一次加+0（其他取整接口同理）。

```c
__simd_vf__ inline void trunc_vf(__ubuf__ bfloat16_t* dst, __ubuf__ bfloat16_t* src, uint32_t one_repeat_size, uint16_t repeat_time)
{
    vector_bfloat16_t dst_reg;
    vector_bfloat16_t src_reg;
    uint32_t remaining_length = TOTAL_LENGTH;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        vector_bool mask = asc_update_mask_b16(remaining_length);
        asc_loadalign(src_reg, src + offset);
        // 输入位于(-1, 0)区间时，结果为-0
        asc_trunc(dst_reg, src_reg, mask);
        asc_add_scalar(dst_reg, dst_reg, static_cast<bfloat16_t>(0), mask);  // -0 + (+0) = +0
        asc_storealign(dst + offset, dst_reg, mask);
    }
}
```

## 数据搬运

### UB与L1通路需考虑适配核配比

**说明**：核配比从1:2变更为1:1后，原先由AIV0、AIV1分别完成的UB到L1或L1到UB搬运，需改由单个AIV完成。实际影响应结合具体通路和调用参数判断，不能将所有相关数据搬运调用均归类为功能不兼容。

**迁移方案**：迁移时逐项核对以下内容：

- 排查代码中以`sub_block_idx * half_tile_size`计算输入源和目的偏移的调用点，将其改为按单个AIV处理整块的寻址方式；同时重新规划原本由两个AIV分别写入的L1地址区间，使单个AIV覆盖全部写入范围。
- 确认每次搬运的块数、块大小、源/目的步长和尾块是否对齐。
- 确认单个AIV的UB能否容纳原先分别分配在两个UB中的空间；不能容纳时，采用分块搬运和缓冲区复用的方式。
- 确认L1/UB中读取数据和覆盖旧数据的时机，搬运发起不等于数据已可见。

当单个AIV分批处理原本由两个AIV搬运的数据时，应保证各批次的目的区间不重叠，并按[核间同步迁移](#核间同步能力变化)重建流水依赖。

迁移示例：以UB到L1方向为例，L1到UB方向同理。ub_addr为AIV侧UB上的地址（AIV0/AIV1各自私有，代码中同名）；l1_addr为一个L1的地址，对应同一AI Core内AIC与AIV共享的L1空间，两个分支按相同地址引用；tile_length为单个AI Core负责的元素总数；max_ub_tile_length为按新UB容量与缓冲区数量重新计算的单批最大元素数。示例中compute()为省略的计算逻辑。

迁移前（3510）：核配比1:2，AIV0/AIV1按sub_block_idx * half_tile_length计算源和目的偏移，各搬半块，L1写入区间由两段拼接。

```c
constexpr uint32_t half_tile_length = tile_length / 2;
constexpr uint16_t SYNC_ID = 0x1;  // AIC与AIV约定的同步标记ID

if ASCEND_IS_AIV {
    int64_t sub_block_idx = asc_get_sub_block_id();  // AIV0返回0，AIV1返回1
    // 源/目的偏移 = sub_block_idx * half_tile_length
    uint32_t offset = sub_block_idx * half_tile_length;

    // UB -> L1：AIV0写前半段，AIV1写后半段
    asc_copy_ub2l1(l1_addr + offset, ub_addr, half_tile_length);
    // 本AI Core内全部AIV都arrive后，AIC的wait才通过
    asc_sync_block_arrive(PIPE_MTE3, SYNC_ID);
}

if ASCEND_IS_AIC {
    // 等AIV0/AIV1都完成后，再进行后续计算
    asc_sync_block_wait(PIPE_M, SYNC_ID);
    compute();   // ... 数据搬运、计算等操作
}
```

迁移后（9201）：核配比1:1，唯一AIV按整块寻址，覆盖原先两段L1写入区间；UB容纳整块时一次搬完，容纳不下时分批搬运并复用UB缓冲。

```c
constexpr uint16_t SYNC_ID = 0x1;

if ASCEND_IS_AIV {
    uint32_t offset = 0;
    // max_ub_tile_length >= tile_length时，循环仅执行一次
    while (offset < tile_length) {
        uint32_t remaining = tile_length - offset;
        uint32_t cur_length = remaining < max_ub_tile_length ? remaining : max_ub_tile_length;

        // UB -> L1：整块寻址，各批次目的区间不重叠
        asc_copy_ub2l1(l1_addr+offset, ub_addr, cur_length);
        offset += cur_length;
    }
    // 全部批次搬运完成后通知一次
    asc_sync_block_arrive(PIPE_MTE3, SYNC_ID);
}

if ASCEND_IS_AIC {
    // 等待唯一AIV完成全部搬运后，再读取L1
    asc_sync_block_wait(PIPE_M, SYNC_ID);
    compute();  // ... 数据搬运、计算等操作
}
```

仅保留原AIV0分支的半块搬运，会导致另一半数据未被写入；分批搬运时目的区间重叠或未等数据可见就复用缓冲，会写出错误数据。

### L0C->UB通路不支持双目标模式功能

**说明**：9201原生1:1模式下不支持L0C到UB的双目标模式功能，MIX算子需按核配比1:1重写。使用asc_copy_l0c2ub将Cube计算结果分发给两个AIV的代码，需要按单个AIV重新设计。该变更不表示L0C到UB通路整体删除。

**迁移方案**：迁移时按以下顺序进行：

1. 按一个AIV重新确定目的UB布局、输出分块和偏移，使用目标架构支持的单目搬运配置。
2. 将原来两个AIV要分别搬运的数据安排到同一个AIV中，必要时减小每次搬运的块，分批处理。
3. 重新计算目的步长、量化或格式转换参数、双缓冲大小及同步关系，确认每份输出都只处理一次。
 
**迁移示例**：l0c_addr为一个L0C地址，存放Mmad的float计算结果；ub_addr为一个UB上的地址，AIC与AIV分支按相同地址引用；M、N为单个AI Core负责的输出矩阵行数和列数。示例中compute_vector()和compute_cube()分别为省略的Vector和Cube计算逻辑，除跨核同步外，核内流水依赖（如Mmad计算与结果搬出之间的同步）均已省略。

迁移前（3510）：核配比1:2，AIC通过双目标模式将L0C结果按M维度拆分，同时写入AIV0/AIV1各自的UB，两个AIV分别处理输出的一部分。

```c
constexpr uint16_t FIXPIPE_DONE_ID = 0x1;  // AIC -> AIV：本批结果已写入UB

if ASCEND_IS_AIC {
    compute_cube();   // ... 数据搬运、计算等操作

    // 搬运参数：n_size = N，m_size = M，src_stride为M对16向上取整，dst_stride = N
    // (ND布局每行元素个数）,asc_dual_dst_mode::DUAL_DST_SPLIT_M 按M维度拆分
    asc_copy_l0c2ub(ub_addr, l0c_addr, n_size, m_size, dst_stride, 
        src_stride, 0, asc_dual_dst_mode::DUAL_DST_SPLIT_M, 
        asc_unit_flag_mode::DISABLE, asc_quant_mode::NoQuant, 
        asc_relu_pre_mode::NONE, false, false, false, false);

    // 通知两个AIV各自UB中的半块已就绪
    asc_sync_block_arrive(PIPE_FIX, FIXPIPE_DONE_ID);
}

if ASCEND_IS_AIV {
    // 等待本AIV的UB半块就绪
    asc_sync_block_wait(PIPE_V, FIXPIPE_DONE_ID);
    compute_vector(ub_addr);  // ... 数据搬运、计算等操作
}
```

迁移后（9201）：核配比1:1，AIC以单目标模式的方式将L0C结果整块写入唯一AIV的UB，示例假设UB可容纳整块输出。

```c
constexpr uint16_t FIXPIPE_DONE_ID = 0x1;   // AIC与AIV约定的同步标记ID

if ASCEND_IS_AIC {

    compute_cube();  // ... 数据搬运、计算等操作

    // 搬运参数：n_size = N，m_size = M，src_stride为M对16向上取整，
    // dst_stride = N（ND布局每行元素个数）
    asc_copy_l0c2ub(ub_addr, l0c_addr, n_size, m_size, dst_stride, src_stride, asc_unit_flag_mode::DISABLE, asc_quant_mode::NoQuant, asc_relu_pre_mode::NONE, false, false, false, false);

    // 通知唯一AIV：本批已写入其UB
    asc_sync_block_arrive(PIPE_FIX, FIXPIPE_DONE_ID);
}

if ASCEND_IS_AIV {
    // 等待本AIV的UB数据就绪
    asc_sync_block_wait(PIPE_V, FIXPIPE_DONE_ID);
    compute_vector(ub_addr);   // ... 数据搬运、计算等操作
}
```

仅保留原来一半的数据量，会导致输出遗漏；直接把单次数据量翻倍而不重算UB预算，也可能越界。

## 同步控制

### 核间同步能力变化

**说明**：asc_sync_subblock_arrive/asc_sync_subblock_wait、asc_sync_block_arrive/asc_sync_block_wait、asc_sync_intra_arrive/asc_sync_intra_wait接口涉及两个AIV的同步逻辑需要重新检查。9201的一个AI Core内只有一个AIV，不存在原AIV0与AIV1之间的参与关系。

**兼容方案**：

1. 列出每个同步点的生产者、消费者、数据区间和保护的缓冲区。
2. 将AIV0/AIV1合并为单个AIV，删除已不存在的等待；保留AIC与AIV之间仍然需要的数据依赖。
3. 重新计算每轮的通知和等待次数，保证同一缓冲区每次复用前都有对应的完成通知。
4. 核对同步模式、ID范围及映射。不要沿用3510中为AIV1保留的ID偏移，例如直接使用`syncId + 16`。
5. 覆盖尾块、空任务、提前返回和缓冲区绕回路径，确保这些路径也满足成对同步。

**迁移示例**：见[数据搬运](#数据搬运)中的迁移示例。

## 系统变量访问

### Block相关接口变化

9201上CV核配比从1:2变更为1:1，因此，原先通过`asc_get_sub_block_id() == 1`执行第二份任务的代码，需要修改。

**兼容方案**：使用[asc_get_sub_block_num](../../../../api/SIMD-API/c_api/utils/sys_var/asc_get_sub_block_num.md)和[asc_get_sub_block_id](../../../../api/SIMD-API/c_api/utils/sys_var/asc_get_sub_block_id.md)获取当前执行配置的信息，按实际参与的AIV数量切分任务。

**迁移示例**：以下片段仅在MIX算子的AIV侧执行，`tile_elements`表示一个AI Core负责的元素总数。

迁移前（3510）：

```cpp
int64_t sub_block_idx = asc_get_sub_block_id();
int64_t begin = sub_block_idx * (tile_elements / 2);
```

迁移后（9201）：

```cpp
int64_t sub_block_num = asc_get_sub_block_num();
int64_t sub_block_idx = asc_get_sub_block_id();
int64_t begin = tile_elements * sub_block_idx / sub_block_num;
int64_t end = tile_elements * (sub_block_idx + 1) / sub_block_num;
```

示例使用区间[begin, end)切分元素，可完整覆盖尾部元素。实际搬运还需满足对齐要求。若原AIV0负责反量化、AIV1负责输出等不同职责，应在9201的单个AIV内重新编排这两项工作，不能仅替换除数。

### UB容量与Tiling变化

**说明**：9201架构上的UB物理容量由256KB变为384KB。算子预算还需考虑执行模式、运行时及栈保留、临时空间和缓冲区数量。

> [!NOTE]说明
> 3510文档中的非混合场景248KB、SIMD与SIMT混合场景上限216KB描述的是3510的运行时可用空间，不能直接作为9201的返回值。也不能直接以384KB作为9201算子全部可分配的空间。应按运行时的查询结果和分配约束确定预算，避免重复扣除已由接口预留的空间。

**兼容方案**：

1. Host侧通过目标产品的平台能力查询获取资源，重新计算Tiling。Device侧使用运行时容量的场景，保证实际访问不超过Host侧已规划和分配的缓冲区。
2. 对输入、输出、中间结果、流水多级缓冲及软仿临时空间统一计入预算，容量增加后不要直接按比例放大tile。
3. 根据实际tile长度计算循环次数和尾块，移除固定迭代次数及按旧UB大小推导的边界。

**迁移示例**：`tile_length`为已完成UB预算与对齐检查的Tiling结果，`total_length`为当前任务的元素总数。循环按剩余数据长度处理，避免固定次数和向下取整漏掉尾块。

```cpp
// 前提：tile_length > 0，所有局部缓冲区均可容纳tile_length个元素。
uint64_t offset = 0;
while (offset < total_length) {
    uint64_t remaining = total_length - offset;
    uint64_t current_length = remaining < tile_length ? remaining : tile_length;
    // 按current_length配置搬运、计算mask及有效输出，处理对齐和尾块。
    offset += current_length;
}
```

应至少覆盖空输入、单tile、整tile、多tile及尾块，以及SIMD与SIMT混合配置。容量变大不代表所有循环次数都应增加或减少，应根据具体循环处理的维度重新推导。
