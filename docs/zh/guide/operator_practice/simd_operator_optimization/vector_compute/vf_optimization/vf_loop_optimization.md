# VF循环优化

## 优化原理

Ascend 950PR&950DT系列产品对应的架构中，Vector Function（VF）是实现高性能向量计算的核心载体。VF函数中可以包含最多四层嵌套循环，每层循环中还可以包含多个串行循环，同时支持非循环的向量操作和标量操作。VF对控制结构的支持有限，仅支持for循环和条件判断，不支持switch、do-while和while-do等其他控制结构。VF循环通过尽可能优化为硬件级向量循环（Hardware Loop），从而实现性能优化。

当VF函数中的循环满足[Hardware Loop编码规范](#hardware_loop_rules)时，会被编译器优化为Hardware Loop，提升整体执行性能；否则循环逻辑会由迭代变量和条件判断语句构成Software Loop，无法开启VF循环优化。

在遵循Hardware Loop编码规范、确保循环可被优化为Hardware Loop的基础上，可以通过成员变量访问、指令分布优化和地址管理优化等方面进一步提升性能。

### Hardware Loop编码规范<a id="hardware_loop_rules"></a>

为了能让编译器识别并生成Hardware Loop，对应的Loop代码必须符合硬件设计的要求。具体规范如下：

- 迭代变量类型

    VF内所有Hardware Loop的迭代变量必须是uint16\_t类型，非uint16_t类型不会有功能错误，但性能会变差。

- 起始值与步长

    循环起始值从0开始。

    每次迭代的步长必须递增1。

- 循环嵌套层数

    VF内最多支持四层级的嵌套循环，否则最外层会被编译为Software Loop。

- 循环内不允许C++标准跳转控制流，比如if/else、三元运算符?:、switch、break、goto、continue等条件判断跳转。

    VF内if/else在Loop内会阻碍Hardware Loop的生成，编译器虽然会尽可能做if/else消除优化，但是不做完全性保证。如果循环内某些跳转指令无法被优化，此循环将会被编译为Aux Scalar构成的Software Loop，无功能性错误。

    if控制流可使用if constexpr或者for(1)替换。if constexpr在编译时已经完成，无运行时开销，但是需要传入的参数是编译时常量，不能依赖运行时变量；for(1)可以触发编译器的循环优化，在当前硬件条件下，Vector侧执行Loop的性能是远远优于条件分支跳转的。

    [尾块处理示例](#hardware_loop_capi_tail_process)展示了尾块处理场景，当尾块大小不为0时，hasTail为1，通过for(1)来代替if(hasTail)的判断，提高了Loop的性能。

- 一旦执行，循环计数/边界不允许被更改。
- 若要利用外层循环的计数作为循环边界，将外层循环计数器移动到另一个寄存器中，然后将其设置为循环边界。

- 避免不可终止的控制流

    如果存在程序无法结束的控制流（如无限循环、无终止条件的递归等），编译器会认为该行为未定义，编译期间尽可能识别，抛出编译错误。

硬件循环与软件循环的代码对照见[Basic API的Hardware Loop编码规范](#basic_hardware_loop_rules)。

### 循环内成员变量访问优化

在一个VF内，不推荐直接访问结构体或类对象的成员变量。直接访问结构体或类对象的成员变量相当于从栈上把内容搬运到Tensor寄存器中，之后通过地址访问Tensor上的内容，该操作将导致VF融合失效，建议在进入VF之前把所需成员复制到局部变量，再作为参数传入。

### 循环内指令分布优化

减少Loop循环内非索引相关语句。for循环中存在与索引无关的语句可以提出for循环外来减少指令数。

### 循环内地址管理优化

在VF循环中，当使用搬运指令时，需要计算搬入和搬出的地址偏移量，由此会引入较多的标量计算开销。在Ascend 950PR&950DT系列产品中，通过引入地址寄存器，可有效优化地址偏移量的计算。当满足如下的地址寄存器生成模式时，编译器有机会生成地址寄存器，从而消除相关的Scalar计算消耗，提升整体性能。

其中，地址寄存器最多支持4层循环寻址，如下图所示。

<img src="../../../../figures/addressing.png" alt="" width="920px" height="415px">

编译器通过识别对齐加载和存储指令进行模式匹配，当代码结构满足特定优化模式时，编译器将有机会进行高效优化，从而获得最佳的性能收益。相反，若直接使用地址寄存器存储偏移量或其它底层接口，可能会限制编译器的全局优化能力。

特别地，当四层循环构成连续访问场景时，地址管理可被简化为一维模式，从而实现更高效的搬运优化，进一步提升数据访问的局部性和执行效率。

## 不同API下的实现

<!-- npu="950" id50 -->

> [!NOTE] 说明
> C API实现部分仅适用于Ascend 950PR&950DT系列产品。

### C API

以下六个用例通过正反例对比，介绍VF循环的优化方法，涵盖嵌套循环的起始值与步长、结构体成员访问、循环不变量外提、尾块处理和地址管理。每个用例先用【Bad】标出可能影响性能的写法，再用【Good】给出推荐写法。

#### 用例1：四层嵌套循环的起始值与步长

```cpp
// 本例中bound取2。
// 对比时，反例的runtime_start取0，runtime_step取1。

// 【Bad】外层循环的起始值和步长由运行时参数指定，编译器可能无法确定其取值。
__simd_vf__ inline void nested_loop_runtime_c(
    __ubuf__ float* src, __ubuf__ float* dst, uint16_t bound, uint16_t runtime_start, uint16_t runtime_step)
{
    auto mask = asc_create_mask_b32(PAT_ALL);
    for (uint16_t i = runtime_start; i < bound; i += runtime_step) {
        for (uint16_t j = 0; j < bound; ++j) {
            for (uint16_t k = 0; k < bound; ++k) {
                for (uint16_t m = 0; m < bound; ++m) {
                    uint32_t offset = (((uint32_t(i) * bound + j) * bound + k) * bound + m) * 64;
                    vector_float value;
                    asc_loadalign(value, src + offset);
                    asc_storealign(dst + offset, value, mask);
                }
            }
        }
    }
}

// 【Good】外层循环从0开始，每次递增1，符合Hardware Loop编码规范。
__simd_vf__ inline void nested_loop_c(
    __ubuf__ float* src, __ubuf__ float* dst, uint16_t bound,
    uint32_t stride_m, uint32_t stride_k, uint32_t stride_j, uint32_t stride_i)
{
    auto mask = asc_create_mask_b32(PAT_ALL);
    for (uint16_t i = 0; i < bound; ++i) {
        for (uint16_t j = 0; j < bound; ++j) {
            for (uint16_t k = 0; k < bound; ++k) {
                for (uint16_t m = 0; m < bound; ++m) {
                    const addr_reg address = asc_update_addr_reg_b32(stride_m, stride_k, stride_j, stride_i);
                    vector_float value;
                    asc_loadalign(value, src, address);
                    asc_storealign(dst, value, address, mask);
                }
            }
        }
    }
}

__aicore__ inline void call_nested_loop_c(__ubuf__ float* src, __ubuf__ float* dst, uint16_t bound)
{
    const uint32_t stride_m = asc_get_vf_len() / sizeof(float);
    const uint32_t stride_k = uint32_t(bound) * stride_m;
    const uint32_t stride_j = uint32_t(bound) * stride_k;
    const uint32_t stride_i = uint32_t(bound) * stride_j;
    asc_vf_call<nested_loop_c>(src, dst, bound, stride_m, stride_k, stride_j, stride_i);
}
```

#### 用例2：在进入VF前提取结构体成员

```cpp
// 源UB覆盖src_m行的完整VL，目的UB至少src_m×8个float。
struct last_axis_shape_c {
    uint16_t k;
};
struct soft_max_tiling_c {
    uint16_t src_m;
    uint16_t src_k;
};

// 【Bad】将结构体传入VF，循环中反复读取成员，可能影响VF融合。
__simd_vf__ inline void reduce_rows_object_c(
    __ubuf__ float* src, __ubuf__ float* dst, last_axis_shape_c shape, soft_max_tiling_c tiling)
{
    for (uint16_t i = 0; i < tiling.src_m; ++i) {
        uint32_t remaining = shape.k;
        auto mask = asc_update_mask_b32(remaining);
        vector_float value, result;
        const addr_reg src_address = asc_update_addr_reg_b32(tiling.src_k);
        const addr_reg dst_address = asc_update_addr_reg_b32(8);
        asc_loadalign(value, src, src_address);
        asc_reduce_max(result, value, mask);
        asc_storealign(dst, result, dst_address, asc_create_mask_b32(PAT_VL1));
    }
}

__aicore__ inline void call_reduce_rows_object_c(
    __ubuf__ float* src, __ubuf__ float* dst, last_axis_shape_c shape, soft_max_tiling_c tiling)
{
    asc_vf_call<reduce_rows_object_c>(src, dst, shape, tiling);
}

// 【Good】在调用VF前提取成员值，将行数、行步长和归约宽度作为标量传入VF。
__simd_vf__ inline void reduce_rows_scalar_c(
    __ubuf__ float* src, __ubuf__ float* dst, uint16_t rows, uint16_t src_stride, uint16_t dst_stride, uint16_t count)
{
    // 每行使用相同有效宽度，余量不跨行消费，两个固定掩码在循环外生成。
    uint32_t remaining = count;
    const auto mask = asc_update_mask_b32(remaining);
    const auto store_mask = asc_create_mask_b32(PAT_VL1);
    for (uint16_t i = 0; i < rows; ++i) {
        const addr_reg src_addr = asc_update_addr_reg_b32(src_stride);
        const addr_reg dst_addr = asc_update_addr_reg_b32(dst_stride);
        vector_float value, result;
        asc_loadalign(value, src, src_addr);
        asc_reduce_max(result, value, mask);
        asc_storealign(dst, result, dst_addr, store_mask);
    }
}

__aicore__ inline void call_reduce_rows_scalar_c(
    __ubuf__ float* src, __ubuf__ float* dst, last_axis_shape_c shape, soft_max_tiling_c tiling)
{
    uint16_t rows = tiling.src_m;
    uint16_t src_stride = tiling.src_k;
    constexpr uint16_t dst_stride = 8;
    uint16_t count = shape.k;
    asc_vf_call<reduce_rows_scalar_c>(src, dst, rows, src_stride, dst_stride, count);
}
```

#### 用例3：将循环不变量外提

```cpp
// 【Bad】每写入一行，都要重复广播相同的值。
__simd_vf__ inline void fill_rows_inside_loop_c(__ubuf__ float* dst, float value, uint16_t rows, uint32_t stride)
{
    vector_float v;
    auto mask = asc_create_mask_b32(PAT_ALL);
    for (uint16_t i = 0; i < rows; ++i) {
        asc_duplicate_scalar(v, value);
        const addr_reg address = asc_update_addr_reg_b32(stride);
        asc_storealign(dst, v, address, mask);
    }
}

// 【Good】在循环前广播一次，各行复用同一个向量。
__simd_vf__ inline void fill_rows_c(__ubuf__ float* dst, float value, uint16_t rows, uint32_t stride)
{
    vector_float v;
    auto mask = asc_create_mask_b32(PAT_ALL);
    asc_duplicate_scalar(v, value);
    for (uint16_t i = 0; i < rows; ++i) {
        const addr_reg address = asc_update_addr_reg_b32(stride);
        asc_storealign(dst, v, address, mask);
    }
}
```

#### 用例4：处理尾块时避免运行时分支<a id="hardware_loop_capi_tail_process"></a>

```cpp

// 【Bad】使用运行时if判断是否处理尾块，引入条件分支。
__simd_vf__ inline void copy_known_tail_if_c(
    __ubuf__ float* src, __ubuf__ float* dst, uint32_t tail, uint16_t has_tail)
{
    vector_float v;
    if (has_tail) {
        uint32_t remaining = tail;
        auto mask = asc_update_mask_b32(remaining);
        asc_loadalign(v, src);
        asc_storealign(dst, v, mask);
    }
}

// 【Good】用has_tail控制循环次数，无尾块时执行0次，有尾块时执行1次。
__simd_vf__ inline void copy_known_tail_loop_c(
    __ubuf__ float* src, __ubuf__ float* dst, uint32_t tail, uint16_t has_tail)
{
    vector_float v;
    for (uint16_t i = 0; i < has_tail; ++i) {
        uint32_t remaining = tail;
        auto mask = asc_update_mask_b32(remaining);
        asc_loadalign(v, src);
        asc_storealign(dst, v, mask);
    }
}

// 对比运行时分支与独立尾块循环，两种写法使用相同输入。
template <bool use_loop>
__aicore__ inline void call_known_tail_c(__ubuf__ float* src, __ubuf__ float* dst, uint32_t tail)
{
    const uint16_t has_tail = (tail != 0);
    if constexpr (use_loop) {
        asc_vf_call<copy_known_tail_loop_c>(src, dst, tail, has_tail);
    } else {
        asc_vf_call<copy_known_tail_if_c>(src, dst, tail, has_tail);
    }
}
```

#### 用例5：按固定步长访问各行

```cpp
// stride以float元素为单位。

// 【Bad】在这种固定步长的访问场景下，显式管理地址寄存器可能限制编译器的全局优化。
__simd_vf__ inline void address_loop_manual_c(__ubuf__ float* src, __ubuf__ float* dst, uint16_t rows, uint32_t stride)
{
    vector_float v;
    auto mask = asc_create_mask_b32(PAT_ALL);
    addr_reg offset;
    for (uint16_t i = 0; i < rows; ++i) {
        // 每轮传入相同的行步长stride，单位为float元素。
        // 迭代寻址根据循环计数计算偏移，第i轮搬入和搬出的实际偏移均为i * stride。
        offset = asc_update_addr_reg_b32(stride);
        asc_loadalign(v, src, offset);
        asc_storealign(dst, v, offset, mask);
    }
}

// 【Good】直接用i * stride表示加载和存储的行偏移量，便于编译器识别寻址模式。
__simd_vf__ inline void address_loop_c(__ubuf__ float* src, __ubuf__ float* dst, uint16_t rows, uint32_t stride)
{
    vector_float v;
    auto mask = asc_create_mask_b32(PAT_ALL);
    for (uint16_t i = 0; i < rows; ++i) {
        asc_loadalign(v, src + i * stride);
        asc_storealign(dst + i * stride, v, mask);
    }
}
```

#### 用例6：根据总元素数处理整块和尾块

```cpp
// 尾块仅写回有效元素。

// 【Bad】在同一个循环中，每轮根据offset判断当前块是整块还是尾块。
// 循环内的运行时分支可能阻碍编译器生成Hardware Loop。
__simd_vf__ inline void copy_by_offset_c(
    __ubuf__ float* src, __ubuf__ float* dst, uint32_t src_k, uint32_t float_rep_size, uint16_t block_count)
{
    vector_float v;
    vector_bool full_mask = asc_create_mask_b32(PAT_ALL);
    for (uint16_t i = 0; i < block_count; ++i) {
        const uint32_t offset = i * float_rep_size;
        uint32_t remaining = src_k - offset;
        asc_loadalign(v, src + offset);
        if (remaining >= float_rep_size) {
            asc_storealign(dst + offset, v, full_mask);
        } else {
            vector_bool tail_mask = asc_update_mask_b32(remaining);
            asc_storealign(dst + offset, v, tail_mask);
        }
    }
}

// 【Bad】整块复制完成后，使用运行时if判断是否需要复制尾块。
__simd_vf__ inline void copy_tail_if_c(
    __ubuf__ float* src, __ubuf__ float* dst, uint32_t float_rep_size, uint16_t full_blocks,
    uint32_t tail_k, uint32_t tail_offset, uint16_t has_tail)
{
    vector_float v;
    vector_bool full_mask = asc_create_mask_b32(PAT_ALL);
    for (uint16_t i = 0; i < full_blocks; ++i) {
        const addr_reg address = asc_update_addr_reg_b32(float_rep_size);
        asc_loadalign(v, src, address);
        asc_storealign(dst, v, address, full_mask);
    }
    if (has_tail) {
        uint32_t remaining = tail_k;
        vector_bool mask = asc_update_mask_b32(remaining);
        asc_loadalign(v, src + tail_offset);
        asc_storealign(dst + tail_offset, v, mask);
    }
}

// 【Good】整块单独循环处理，用has_tail控制尾块循环次数。src_k能被64整除时执行0次，否则执行1次。
__simd_vf__ inline void copy_tail_loop_c(
    __ubuf__ float* src, __ubuf__ float* dst, uint32_t float_rep_size, uint16_t full_blocks,
    uint32_t tail_k, uint32_t tail_offset, uint16_t has_tail)
{
    vector_float v;
    vector_bool full_mask = asc_create_mask_b32(PAT_ALL);
    for (uint16_t i = 0; i < full_blocks; ++i) {
        const addr_reg address = asc_update_addr_reg_b32(float_rep_size);
        asc_loadalign(v, src, address);
        asc_storealign(dst, v, address, full_mask);
    }
    for (uint16_t i = 0; i < has_tail; ++i) {
        uint32_t remaining = tail_k;
        vector_bool mask = asc_update_mask_b32(remaining);
        asc_loadalign(v, src + tail_offset);
        asc_storealign(dst + tail_offset, v, mask);
    }
}

// 计算三种对照写法共用的整块和尾块参数。
template <int mode>
__aicore__ inline void call_copy_tail_c(__ubuf__ float* src, __ubuf__ float* dst, uint32_t src_k)
{
    const uint32_t float_rep_size = asc_get_vf_len() / sizeof(float);
    const uint32_t full_blocks = src_k / float_rep_size;
    const uint32_t tail_k = src_k % float_rep_size;
    const uint32_t tail_offset = src_k - tail_k;
    const uint16_t has_tail = (tail_k != 0);
    const uint32_t block_count = full_blocks + has_tail;
    if constexpr (mode == 0) {
        asc_vf_call<copy_by_offset_c>(src, dst, src_k, float_rep_size, static_cast<uint16_t>(block_count));
    } else if constexpr (mode == 1) {
        asc_vf_call<copy_tail_if_c>(src, dst, float_rep_size, static_cast<uint16_t>(full_blocks),
            tail_k, tail_offset, has_tail);
    } else {
        asc_vf_call<copy_tail_loop_c>(src, dst, float_rep_size, static_cast<uint16_t>(full_blocks),
            tail_k, tail_offset, has_tail);
    }
}
```

<!-- end id50 -->

### Basic API

#### Hardware Loop编码规范<a id="basic_hardware_loop_rules"></a>

```cpp
// 【反例】使用if语句
uint16_t tailK = srcK % floatRepSize;
uint16_t hasTail = 0;
// 通过!!tailK ，对是否产生尾块进行判断，如果srcK % floatRepSize余数为0，则hasTail对应bool值为0（false）,否则为1（true）
hasTail = !!tailK;
if (hasTail) {
    // 尾块处理内容
}
```

```cpp
// 【正例】使用for(1)来替代if判断语句
uint16_t tailK = srcK % floatRepSize;
uint16_t hasTail = 0;
hasTail = !!tailK;
for (uint16_t i = 0; i < hasTail; i++) {
    // 尾块处理内容
}
```

```cpp
// 【正例】被编译器优化为Hardware Loop
//  嵌套循环
for (uint16_t i = 0; i < LoopBound; i++) {
    for (uint16_t j = 0; j < LoopBound; j++) {
        for (uint16_t k = 0; k < LoopBound; k++) {
            for (uint16_t m = 0; m < LoopBound; m++) {
                // ...
            }
        }
    }
}
```

```cpp
// 【反例】无法被编译器优化，构成Software Loop
for (uint16_t i = 0; i < LoopBound; i++) { // Software Loop，循环内包含了if判断
    if (cond) {
        ...
    }
}

for (uint16_t i = 2; i < LoopBound * 3; i += 2) { // Software Loop，循环起始值不为0，循环步长不为1
    ...
}
```

#### 循环内成员变量访问优化

```cpp
// 【反例】直接读取结构体或类对象的成员变量
__aicore__ inline void SoftMaxGenericNDImpVF(
    const AscendC::LocalTensor<float>& dstTensor, const AscendC::LocalTensor<float>& sumTensor,
    const AscendC::LocalTensor<float>& maxTensor, const AscendC::LocalTensor<float>& srcTensor,
    const AscendC::LocalTensor<float>& workTensor, const LastAxisShapeND originalSrcShape, const SoftMaxTiling tiling)
{
    for (uint16_t i = 0; i < (uint16_t)tiling.srcM; i++) {
        AscendC::ReduceMax(
            maxTensor[i * FLOAT_NUM_PER_BLK], srcTensor[i * tiling.srcK], workTensor, (uint16_t)originalSrcShape.k);
    }
}
```

```cpp
// 【正例】通过局部变量传递VF内访问的结构体或类对象成员变量
__aicore__ inline void SoftMaxGenericNDImpVF(
    const AscendC::LocalTensor<float>& dstTensor, const AscendC::LocalTensor<float>& sumTensor,
    const AscendC::LocalTensor<float>& maxTensor, const AscendC::LocalTensor<float>& srcTensor,
    const AscendC::LocalTensor<float>& workTensor, const LastAxisShapeND originalSrcShape, const SoftMaxTiling tiling)
{
    uint16_t srcK = tiling.srcK;
    uint16_t srcM = tiling.srcM;
    uint16_t reduceK = FLOAT_NUM_PER_BLK;
    uint16_t originK = (uint16_t)originalSrcShape.k;
    for (uint16_t i = 0; i < srcM; i++) {
        AscendC::ReduceMax(maxTensor[i * reduceK], srcTensor[i * srcK], workTensor, originK);
    }
}
```

#### 循环内指令分布优化

```cpp
// 【反例】Duplicate语句放在for循环中，每次循环都会执行一次
template <typename T>
__simd_vf__ inline void DuplicateVF(__ubuf__ T* dstAddr, T scalarValue, uint32_t oneRepeatSize, uint16_t repeatTimes)
{
    AscendC::Reg::RegTensor<T> dstReg;
    AscendC::Reg::MaskReg mask = AscendC::Reg::CreateMask<T>();
    for (uint16_t i = 0; i < repeatTimes; i++) {
        AscendC::Reg::Duplicate(dstReg, scalarValue);
        AscendC::Reg::StoreAlign(dstAddr + i * oneRepeatSize, dstReg, mask);
    }
}
```

```cpp
// 【正例】Duplicate放在for循环外，仅执行一次，有效减少指令数
template <typename T>
__simd_vf__ inline void DuplicateVF(__ubuf__ T* dstAddr, T scalarValue, uint32_t oneRepeatSize, uint16_t repeatTimes)
{
    AscendC::Reg::RegTensor<T> dstReg;
    AscendC::Reg::MaskReg mask = AscendC::Reg::CreateMask<T>();
    AscendC::Reg::Duplicate(dstReg, scalarValue);
    for (uint16_t i = 0; i < repeatTimes; i++) {
        AscendC::Reg::StoreAlign(dstAddr + i * oneRepeatSize, dstReg, mask);
    }
}
```

#### 循环内地址管理优化

```cpp
for (uint16_t i = 0; i < extent1; i++) {
    for (uint16_t j = 0; j < extent2; j++) {
        for (uint16_t k = 0; k < extent3; k++) {
            for (uint16_t m = 0; m < extent4; m++) {
                AscendC::Reg::LoadAlign(srcReg, srcAddr + i * const1 + j * const2 + k * const3 + m * const4);
            }
        }
    }
}
```

```cpp
AscendC::Reg::AddrReg aReg;
for (uint16_t i = 0; i < extent1; i++) {
    for (uint16_t j = 0; j < extent2; j++) {
        for (uint16_t k = 0; k < extent3; k++) {
            for (uint16_t m = 0; m < extent4; m++) {
                aReg = AscendC::Reg::CreateAddrReg<T>(i, const1, j, const2, k, const3, m, const4);
                AscendC::Reg::LoadAlign(srcReg, srcAddr, aReg);
            }
        }
    }
}
```

```cpp
// 开启向量地址生成指令优化
__simd_vf__ inline void ComputeModeVF(
    __ubuf__ T* dstAddr, __ubuf__ T* srcAddr, uint32_t oneRepeatSize, uint16_t repeatTimes)
{
    AscendC::Reg::RegTensor<T> dstReg;
    AscendC::Reg::MaskReg mask = AscendC::Reg::CreateMask<T>();
    for (uint16_t i = 0; i < repeatTimes; ++i) {
        AscendC::Reg::LoadAlign(dstReg, srcAddr + i * oneRepeatSize);
        AscendC::Reg::StoreAlign(dstAddr + i * oneRepeatSize, dstReg, mask);
    }
}
```
