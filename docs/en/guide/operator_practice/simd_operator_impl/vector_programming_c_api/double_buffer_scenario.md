# DoubleBuffer Scenarios

<!-- md-trans-meta sourceCommit=21fb54d4cc5173ff743e58a5b090d754a3f8fd15 translatedAt=2026-12-07T04:06:43.795Z pushedAt=2026-12-28T11:32:46.821Z nl=2 -->

Because operators may move data in and out multiple times, the [DoubleBuffer](../../../technical_appendix/concepts_and_terms/performance_optimization/double_buffer.md) mechanism is introduced to make full use of hardware resources and implement multi-pipeline parallelism. [DoubleBuffer](../../../technical_appendix/concepts_and_terms/performance_optimization/double_buffer.md) divides the input data into two blocks of equal size and makes full use of the hardware resources of the AI Core to implement parallel execution of data copy-in, computation, and data copy-out. The following uses the "uneven split across cores, uneven split within a core" sample to describe how DoubleBuffer is implemented in an operator.

**Figure 1**  DoubleBuffer data tiling diagram    

![](../../../figures/dbuf_split.png "DoubleBuffer data tiling diagram")

## Tiling Implementation

After DoubleBuffer is enabled, each data block is split into two blocks of equal size. Therefore, to enable DoubleBuffer, the total data volume must be evenly divisible. To simplify processing, the available Unified Buffer (UB) space is divided into *n* dataBlocks at a granularity of 32 bytes. If *n* is not an even number, it is decremented by 1. In this way, a single set of code is compatible with both enabling and disabling DoubleBuffer. The corresponding steps are as follows:

1. Check whether the total data length **totalLength** is 32-byte aligned. If not, compute **totalLengthAligned**, which is **totalLength** rounded up to 32-byte alignment.

    ```cpp
    constexpr uint32_t BLOCK_SIZE = 32;
    // For convenience, define the variable alignNum as the alignment number according to the data type
    uint32_t alignNum = BLOCK_SIZE / dataTypeSize;
    // totalLength is the total data amount
    uint32_t totalLengthAligned = (totalLength % alignNum == 0)?
            totalLength : ((totalLength + alignNum - 1) / alignNum) * alignNum;
    ```

2. Based on **totalLengthAligned**, compute **blockLength**, the data length computed by each core. For the core splitting policy, see [tail core split](multi_core_tiling/tail_core_split.md).
3. Compute the remaining tiling parameters.

    Split the currently available UB space at a granularity of 32 bytes to compute the number of data blocks **UB\_BLOCK\_NUM**. Based on whether DoubleBuffer is enabled, compute the maximum number of data blocks currently available, denoted as **MAX\_AVAILABLE\_UB\_BLOCK\_NUM**. Finally, split **blockLength** at a granularity of **MAX\_AVAILABLE\_UB\_BLOCK\_NUM**. For ease of demonstration, the following code directly provides **UB\_BLOCK\_NUM** as the number of blocks (32 bytes) contained in the currently available UB space.

    ```cpp
    constexpr uint32_t BUFFER_NUM = 2;
    constexpr uint32_t UB_BLOCK_NUM = 21;  // Maximum number of blocks that UB can use
    constexpr uint32_t MAX_AVAILABLE_UB_BLOCK_NUM = UB_BLOCK_NUM / BUFFER_NUM * BUFFER_NUM;
    
    tileNum = blockLength / (alignNum * MAX_AVAILABLE_UB_BLOCK_NUM);
    if (tileNum == 0) {
        // The length to be calculated by a single core is less than the available UB space, so it is processed as having only a tail block
        tileLength = 0;
        lastTileLength = (blockLength + alignNum - 1) / alignNum * alignNum;
    } else if ((blockLength / alignNum) % MAX_AVAILABLE_UB_BLOCK_NUM == 0) {
        // The calculation amount of a single core can be evenly divided by the current available UB space, so there is only a main block and no tail block
        tileLength = MAX_AVAILABLE_UB_BLOCK_NUM * alignNum;
        lastTileLength = 0;
    } else {
        // There are both a main block and a tail block
        tileLength = MAX_AVAILABLE_UB_BLOCK_NUM * alignNum;
        lastTileLength = blockLength - tileNum * tileLength;
    }
    ```

## Operator Class Implementation

When DoubleBuffer is not enabled, only the start address of the last block on each core needs to be processed. When DoubleBuffer is enabled, the length of the data block to be processed becomes half of the original, so the start addresses of the data blocks in the two buffer groups need to be calculated respectively.

When DoubleBuffer is enabled, two sets of explicit UB buffer areas are reserved for each group of input and output respectively, that is, BUFFER\_NUM=2.

```cpp
// In this example, dataType=half and UB_BLOCK_NUM=21, so 20 DataBlocks are available.
// The total length of the main block is 320 half, which is split into two blocks of 160 half each; the tail block does not exceed 320 half at maximum.
// To be compatible with the unsplit tail block, each slot is reserved according to MAX_TILE_LENGTH.
static constexpr uint32_t BUFFER_NUM = 2;
static constexpr uint32_t MAX_TILE_LENGTH = 384;
__ubuf__ dataType xLocal[BUFFER_NUM * MAX_TILE_LENGTH];
__ubuf__ dataType yLocal[BUFFER_NUM * MAX_TILE_LENGTH];
__ubuf__ dataType zLocal[BUFFER_NUM * MAX_TILE_LENGTH];
```

At the same time, when calculating the length of each data block in the core, consider the DoubleBuffer scenario and bring the number of buffers, that is, **BUFFER\_NUM=2**, into the compute.

```cpp
this->tileLength = tiling.tileLength / BUFFER_NUM;
```

Since it cannot be guaranteed that the tail block meets the DoubleBuffer condition, the tail block is not split.

```cpp
this->lastTileLength = tiling.lastTileLength;
```

The implementation code of the **Init** function is as follows:

```cpp
__aicore__ inline void Init(__gm__ uint8_t* x, __gm__ uint8_t* y, __gm__ uint8_t* z, AddCustomTilingData tiling,
    __ubuf__ dataType* xBuffer, __ubuf__ dataType* yBuffer, __ubuf__ dataType* zBuffer)
{
    xLocal = xBuffer;
    yLocal = yBuffer;
    zLocal = zBuffer;
    if (tiling.isEvenCore) {
        this->blockLength = tiling.blockLength;
        this->tileNum = tiling.tileNum;
        this->tileLength = tiling.tileLength / BUFFER_NUM;
        this->lastTileLength = tiling.lastTileLength;

        xGm = (__gm__ dataType *)x + this->blockLength * block_idx;
        yGm = (__gm__ dataType *)y + this->blockLength * block_idx;
        zGm = (__gm__ dataType *)z + this->blockLength * block_idx;
    } else {
        if (block_idx < tiling.formerNum) {
            this->tileNum = tiling.formerTileNum;
            this->tileLength = tiling.formerTileLength / BUFFER_NUM;
            this->lastTileLength = tiling.formerLastTileLength;

            xGm = (__gm__ dataType *)x + tiling.formerLength * block_idx;
            yGm = (__gm__ dataType *)y + tiling.formerLength * block_idx;
            zGm = (__gm__ dataType *)z + tiling.formerLength * block_idx;
        } else {
            this->tileNum = tiling.tailTileNum;
            this->tileLength = tiling.tailTileLength / BUFFER_NUM;
            this->lastTileLength = tiling.tailLastTileLength;

            xGm = (__gm__ dataType *)x + tiling.formerLength * tiling.formerNum +
                tiling.tailLength * (block_idx - tiling.formerNum);
            yGm = (__gm__ dataType *)y + tiling.formerLength * tiling.formerNum +
                tiling.tailLength * (block_idx - tiling.formerNum);
            zGm = (__gm__ dataType *)z + tiling.formerLength * tiling.formerNum +
                tiling.tailLength * (block_idx - tiling.formerNum);
        }
    }

}
```

After DoubleBuffer is enabled, the number of main blocks after splitting doubles. In the **Process** function, **BUFFER\_NUM** needs to be brought into the compute of the loop count. The tail block is computed independently without enabling DoubleBuffer. The subsequent processing of the main block and tail block in the CopyIn, Compute, and CopyOut stages is the same as that in the [tail block even split](multi_core_tiling/tail_block_even_split.md).

```cpp
__aicore__ inline void Process()
{
    uint32_t loops = this->tileNum * BUFFER_NUM;
    for (uint32_t i = 0; i < loops; ++i) {
        uint32_t slot = i & 1;
        event_t event = slot == 0 ? EVENT_ID0 : EVENT_ID1;
        uint32_t localOffset = slot * MAX_TILE_LENGTH;
        uint32_t start = i * this->tileLength;
        uint32_t count = this->tileLength;
        if (i >= 2) {
            asc_sync_wait(PIPE_V, PIPE_MTE2, event);
        }
        asc_copy_gm2ub_align(xLocal + localOffset, xGm + start, count * sizeof(dataType));
        asc_copy_gm2ub_align(yLocal + localOffset, yGm + start, count * sizeof(dataType));
        asc_sync_notify(PIPE_MTE2, PIPE_V, event);
        asc_sync_wait(PIPE_MTE2, PIPE_V, event);
        if (i >= 2) {
            asc_sync_wait(PIPE_MTE3, PIPE_V, event);
        }
        asc_vf_call<AddVF<dataType>>(zLocal + localOffset, xLocal + localOffset, yLocal + localOffset, count);
        if (i + 2 < loops) {
            asc_sync_notify(PIPE_V, PIPE_MTE2, event);
        }
        asc_sync_notify(PIPE_V, PIPE_MTE3, event);
        asc_sync_wait(PIPE_V, PIPE_MTE3, event);
        asc_copy_ub2gm_align(zGm + start, zLocal + localOffset, count * sizeof(dataType));
        if (i + 2 < loops) {
            asc_sync_notify(PIPE_MTE3, PIPE_V, event);
        }
    }
    asc_sync();
    // The tail block performs calculation without DoubleBuffer operations.
    if (this->lastTileLength > 0U) {
        uint32_t start = loops * this->tileLength;
        uint32_t count = this->lastTileLength;
        asc_copy_gm2ub_align(xLocal, xGm + start, count * sizeof(dataType));
        asc_copy_gm2ub_align(yLocal, yGm + start, count * sizeof(dataType));
        asc_sync_notify(PIPE_MTE2, PIPE_V, EVENT_ID0);
        asc_sync_wait(PIPE_MTE2, PIPE_V, EVENT_ID0);
        asc_vf_call<AddVF<dataType>>(zLocal, xLocal, yLocal, count);
        asc_sync_notify(PIPE_V, PIPE_MTE3, EVENT_ID0);
        asc_sync_wait(PIPE_V, PIPE_MTE3, EVENT_ID0);
        asc_copy_ub2gm_align(zGm + start, zLocal, count * sizeof(dataType));
        asc_sync();
    }
}
```

The code snippet applies to NPU architecture version 3510. It includes the header file `"c_api/asc_simd.h"` and calls `asc_init()` at the beginning of the kernel function. Init and Process belong to the same operator class. xGm, yGm, and zGm are GM pointers, and tileNum, tileLength, and lastTileLength are member variables. The UB arrays are declared in the caller's kernel function, passed in through the xBuffer, yBuffer, and zBuffer parameters added by Init, and saved as UB pointer members. Each slot reserves 384 half through upward alignment reservation. The three groups of double buffers for input and output total 4608 bytes, and the Host-side UB budget must include all arrays. Events are notified and waited on only when there is a subsequent task in the same slot. After the main block is completed, the pipeline is drained, and then the tail block is processed independently. The actual performance gain needs to be measured separately.

## Reg Vector Function Implementation

The preceding calculation calls the following vector function through asc_vf_call. In the actual source file, this definition is placed before the call position. The input UB arrays must be reserved through upward alignment according to the complete VL (256 bytes), while the transfer still processes only the actual data length.

```cpp
#include "c_api/asc_simd.h"

template <typename T>
__simd_vf__ inline void AddVF(__ubuf__ T* dst, __ubuf__ T* x, __ubuf__ T* y, uint32_t count)
{
    uint32_t remain = count;
    for (uint32_t i = 0; i < count; i += 256 / sizeof(T)) {
        vector_bool mask;
        if constexpr (sizeof(T) == 2) {
            mask = asc_update_mask_b16(remain);
        } else {
            mask = asc_update_mask_b32(remain);
        }
        auto a = asc_loadalign(x + i);
        auto b = asc_loadalign(y + i);
        auto result = asc_add(a, b, mask);
        asc_storealign(dst + i, result, mask);
    }
}
```
